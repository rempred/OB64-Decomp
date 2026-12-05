'use strict';

const fs = require('fs');
const path = require('path');
const { isMainThread, parentPort, workerData } = require('worker_threads');

if (isMainThread) {
  module.exports = { WORKER_SCRIPT: __filename };
} else {
  const { withCanonicalRoot, confinedArtifactContents } = require('./current_workflow');
  const { sha256Buffer } = require('./phase7_conventional');
  const {
    attachCompilationInput,
    createVerifiedInputPass,
    verifyRecordedInputsFresh,
  } = require('./source_policy');
  const textContract = require('./text_contract');
  const phase8Lib = require('./phase8_matching_c');

  function runWorker(data) {
    const output = path.resolve(data.output);
    const mode = data.mode;
    if (mode === 'compile-records') {
      const results = withCanonicalRoot(output, () => data.targets.map((target) => ({
        symbol: target.symbol,
        ...textContract.recordsForTarget(target, output),
      })));
      return { results };
    }

    const baserom = Buffer.from(data.baserom.buffer, data.baserom.byteOffset, data.baserom.byteLength);
    if (sha256Buffer(baserom) !== data.expectedRomSha256) {
      phase8Lib.fail('proof worker canonical baserom identity drift');
    }
    const items = data.items.map((item) => {
      const classification = { ...item.classification };
      attachCompilationInput(
        classification,
        Buffer.from(item.compilationInputBytes.buffer, item.compilationInputBytes.byteOffset, item.compilationInputBytes.byteLength),
      );
      return { ...item, classification };
    });

    return withCanonicalRoot(output, () => {
      const linkContext = textContract.linkContext(output, baserom);
      if (linkContext.elfSha256 !== data.expectedElfSha256 || linkContext.mapSha256 !== data.expectedMapSha256) {
        phase8Lib.fail('proof worker ELF/map identity drift');
      }
      const verifiedPass = createVerifiedInputPass();
      const results = [];
      try {
        if (mode === 'write-proofs') {
          for (const item of items) {
            const derived = phase8Lib.deriveSourceObjectProof(
              data.phase8Meta,
              item.target,
              output,
              item.classification,
              linkContext.elf,
              baserom,
              linkContext,
              { verifiedPass },
            );
            textContract.validateRecords(
              derived.proof,
              { textContract: item.compiled.textContract, objectEvidence: item.compiled.objectEvidence },
              'compile/proof equality',
            );
            const proofRelative = 'generated/c/' + item.target.symbol + '.source-object-proof.json';
            const proofFile = phase8Lib.resolveRelative(output, proofRelative, 'source-to-object proof');
            fs.writeFileSync(proofFile, derived.proofBytes);
            results.push({
              symbol: item.target.symbol,
              record: { path: proofRelative, bytes: derived.proofBytes.length, sha256: sha256Buffer(derived.proofBytes) },
              representation: {
                textContract: derived.proof.textContract,
                objectEvidence: derived.proof.objectEvidence,
                linkEvidence: derived.proof.linkEvidence,
              },
            });
          }
        } else if (mode === 'verify-proofs') {
          const layoutArtifact = confinedArtifactContents(output, 'layout.json', 'Phase 8 layout');
          if (layoutArtifact.sha256 !== data.expectedLayoutSha256) phase8Lib.fail('proof worker layout identity drift');
          const manifestArtifact = confinedArtifactContents(output, 'objects/manifest.json', 'Phase 8 object manifest');
          if (manifestArtifact.sha256 !== data.expectedManifestSha256) phase8Lib.fail('proof worker manifest identity drift');
          const layout = JSON.parse(layoutArtifact.contents.toString('utf8'));
          const manifest = JSON.parse(manifestArtifact.contents.toString('utf8'));
          const layoutTargetBySymbol = new Map();
          for (const record of layout.phase8MatchingCTargets || []) {
            if (!layoutTargetBySymbol.has(record.symbol)) layoutTargetBySymbol.set(record.symbol, record);
          }
          const memberBySymbol = new Map();
          for (const record of manifest.linkedObjects || []) {
            if (record.ownerKind === 'matching-c-target' && !memberBySymbol.has(record.targetSymbol)) {
              memberBySymbol.set(record.targetSymbol, record);
            }
          }
          for (const item of items) {
            const target = item.target;
            const classification = item.classification;
            const derived = phase8Lib.deriveSourceObjectProof(
              data.phase8Meta,
              target,
              output,
              classification,
              linkContext.elf,
              baserom,
              linkContext,
              { verifiedPass },
            );
            const representation = {
              textContract: derived.proof.textContract,
              objectEvidence: derived.proof.objectEvidence,
              linkEvidence: derived.proof.linkEvidence,
            };
            textContract.validateRecords(layoutTargetBySymbol.get(target.symbol), representation, 'layout');
            textContract.validateRecords(
              memberBySymbol.get(target.symbol),
              { textContract: representation.textContract, objectEvidence: representation.objectEvidence },
              'manifest',
            );
            const representationDigest = {
              representationSha256: textContract.representationDigest(representation),
              objectRepresentationSha256: textContract.representationDigest(representation, false),
            };
            const proofRelative = 'generated/c/' + target.symbol + '.source-object-proof.json';
            const proofFile = phase8Lib.resolveRelative(output, proofRelative, 'source-to-object proof');
            if (!fs.existsSync(proofFile)) phase8Lib.fail('source-to-object proof is missing: ' + target.symbol);
            const descriptor = { path: proofRelative, bytes: derived.proofBytes.length, sha256: sha256Buffer(derived.proofBytes) };
            textContract.withSourceObjectProof(output, target, { ...derived.proof.target, proof: descriptor }, (proof, bytes) => {
              phase8Lib.validateSourceObjectProofBytes(bytes, derived.proofBytes);
              textContract.validateRecords(proof, representation, 'derived proof');
            });
            results.push({
              symbol: target.symbol,
              representation: representationDigest,
              record: {
                symbol: target.symbol,
                sourceClass: classification.class,
                sourcePolicyDigest: classification.digest,
                compilationInput: classification.compilationInput,
                dependencies: classification.dependencies,
                compilerAssemblyRewritten: false,
                auxiliarySections: derived.proof.finalObject.auxiliarySections.length,
                loadRelevantRelocations: derived.proof.finalObject.loadRelevantRelocationsNormalized.length
                  + derived.proof.finalObject.auxiliarySections.reduce((sum, auxiliary) => (
                    sum + auxiliary.loadRelevantRelocationsNormalized.length
                  ), 0),
                relocationContractSource: target.relocationContractSource,
                ancillaryRelocations: derived.proof.finalObject.ancillaryDiscardedRelocations.length,
                retiredPdrRelocations: target.legacyAncillaryRelocations.length,
                proof: descriptor,
              },
            });
          }
        } else {
          phase8Lib.fail('unknown proof worker mode: ' + mode);
        }
        verifyRecordedInputsFresh(verifiedPass);
      } finally {
        textContract.finishLinkContext(linkContext);
      }
      return { results };
    });
  }

  try {
    parentPort.postMessage({ ok: true, ...runWorker(workerData) });
  } catch (error) {
    parentPort.postMessage({ ok: false, error: error && error.message ? error.message : String(error) });
  }
}
