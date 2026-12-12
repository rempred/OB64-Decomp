#!/usr/bin/env node
'use strict';

const fs = require('fs');
const textContract = require('./lib/text_contract');
const path = require('path');
const {
  CONFIG_PATH,
  LINKAGE_CONFIG_PATH,
  MULTI_OWNER_CONFIG_PATH,
  ROOT,
  assertBuildLocations,
  compileTargetsParallel,
  copyPhase7ObjectsAsync,
  fail,
  linkPhase8,
  loadPhase8Model,
  pathIndependentRuntime,
  sha256File,
  verifyCompiler,
  verifyCompilerProfiles,
  verifyPhase7Input,
  compareLinkedTargetBytes,
  loadCanonicalBaserom,
  verifyRuntimeTools,
  writeSourceObjectProofsAsync,
  writeLayout,
  writeObjectManifest,
} = require('./lib/phase8_matching_c');
const {
  POLICY_CONFIG_PATH,
  classifyTargetSourcesAsync,
  readPreparedClassificationBundle,
} = require('./lib/source_policy');
const { parseElfFile, sha256Buffer } = require('./lib/phase7_conventional');
const { withVerificationProfile, measure, measureAsync } = require('./lib/verification_profile');

function usage() {
  console.log('Usage: node tools/build_phase8_matching_c.js --output <empty-external-dir> --phase7-output <verified-phase7-dir> --compiler <accepted-cc1.exe> --splat-python <python.exe> --splat-split <split.py> --asm-differ <checkout> [--powershell-runtime-root <pinned-windows-runtime>] [--prepared-classification <json>] [--prepared-classification-sha256 <sha256>]');
}

function value(flag) {
  const index = process.argv.indexOf(flag);
  if (index < 0 || !process.argv[index + 1]) fail(`missing ${flag}`);
  return path.resolve(process.argv[index + 1]);
}

function rawValue(flag) {
  const index = process.argv.indexOf(flag);
  if (index < 0 || !process.argv[index + 1]) fail(`missing ${flag}`);
  return process.argv[index + 1];
}

function parseArgs() {
  if (process.argv.includes('--help') || process.argv.includes('-h')) {
    usage();
    process.exit(0);
  }
  return {
    output: value('--output'),
    phase7Output: value('--phase7-output'),
    compiler: value('--compiler'),
    powershellRuntimeRoot: process.argv.includes('--powershell-runtime-root') ? value('--powershell-runtime-root') : null,
    splatPython: value('--splat-python'),
    splatSplit: value('--splat-split'),
    asmDifferRoot: value('--asm-differ'),
    preparedClassification: process.argv.includes('--prepared-classification') ? value('--prepared-classification') : null,
    preparedClassificationSha256: process.argv.includes('--prepared-classification-sha256') ? rawValue('--prepared-classification-sha256') : null,
  };
}

async function main(profile) {
  const args = parseArgs();
  assertBuildLocations(args.output, args.phase7Output);
  const phase8 = measure(profile, 'build-load-model', () => loadPhase8Model());
  return textContract.withEvidenceProfile(profile, () => require('./lib/compilation_groups').withProducerEvidence(() => require('./lib/translation_units').withTuEvidence(() => construct(phase8, args, profile))));
}
async function construct(phase8, args, profile) {
  const runtime = measure(profile, 'build-runtime', () => verifyRuntimeTools(phase8.model, args));
  const compiler = measure(profile, 'build-compiler-identity', () => verifyCompiler(phase8, args.compiler));
  const compilerProfiles = measure(profile, 'build-compiler-profiles', () => verifyCompilerProfiles(phase8, args.compiler));
  const phase7 = measure(profile, 'build-baseline-authentication', () => verifyPhase7Input(phase8, args.phase7Output));
  const sourcePolicy = args.preparedClassification
    ? measure(profile, 'build-classification', () => readPreparedClassificationBundle(
      args.preparedClassification,
      phase8.targets,
      args.preparedClassificationSha256,
    ))
    : await measureAsync(profile, 'build-classification', () => classifyTargetSourcesAsync(phase8.targets));
  const classificationBySymbol = new Map(sourcePolicy.targets.map((record) => [record.symbol, record]));
  const replacement = await measureAsync(profile, 'build-copy-prune', () => copyPhase7ObjectsAsync(
    phase8,
    phase7,
    args.output,
    runtime.tools['mips-kmc-elf-objcopy.exe'].path,
  ));
  const compiled = await measureAsync(profile, 'build-compile-parallel', () => compileTargetsParallel(
    phase8,
    args.output,
    args.compiler,
    runtime.tools['mips-kmc-elf-as.exe'].path,
    runtime.tools['mips-kmc-elf-objcopy.exe'].path,
    classificationBySymbol,
  ));
  const { withCanonicalRoot } = require('./lib/current_workflow');
  const { objectManifest, linked, baserom, linkedElf, buildLinkContext } = withCanonicalRoot(args.output, () => textContract.withObjectEvidenceMemo(() => {
    const manifest = measure(profile, 'build-object-manifest', () => writeObjectManifest(
      args.output,
      replacement.linkedObjects,
      phase8,
      replacement.replacements,
      compiled,
    ));
    const linkResult = measure(profile, 'build-link-extract', () => linkPhase8(phase8, args.output, manifest, runtime.tools));
    const canonicalRom = loadCanonicalBaserom(phase8);
    const parsedLinkedElf = parseElfFile(linkResult.elfFile);
    const linkCtx = textContract.linkContext(args.output, canonicalRom, parsedLinkedElf);
    return { objectManifest: manifest, linked: linkResult, baserom: canonicalRom, linkedElf: parsedLinkedElf, buildLinkContext: linkCtx };
  }));
  const sourceObjectProofs = await measureAsync(profile, 'build-proofs', () => writeSourceObjectProofsAsync(phase8, {
    output: args.output,
    compiled,
    sourcePolicy,
    linkContext: buildLinkContext,
    linkedElf,
    canonicalBaserom: baserom,
  }));
  withCanonicalRoot(args.output, () => {
    measure(profile, 'build-layout', () => writeLayout(phase8, phase7, args.output, replacement.replacements, {
      linkContext: buildLinkContext,
      compiledBySymbol: compiled,
      constructionProofs: sourceObjectProofs,
    }));
    textContract.finishLinkContext(buildLinkContext);
  });
  const targetReplacements = phase8.targets.map((target) => {
    const compiledTarget = compiled.get(target.symbol);
    const chunkReplacement = replacement.replacements.get(target.chunkIndex);
    const ownerReplacements = target.textOwners.map((owner) => {
      const ownerReplacement = replacement.replacements.get(owner.chunkIndex);
      return {
        rowIndex: owner.rowIndex,
        primaryId: owner.primaryId,
        chunkIndex: owner.chunkIndex,
        sectionName: owner.sectionName,
        logicalOffset: owner.logicalOffset,
        bytes: owner.bytes,
        originalAssemblyFallback: owner.originalAssembly,
        originalAssemblySha256: owner.originalAssemblySha256,
        fallbackObject: ownerReplacement.fallbackRelative,
        fallbackObjectSha256: ownerReplacement.fallbackSha256,
        prunedAssemblyObject: ownerReplacement.linkedChunkRelative,
        prunedAssemblyObjectSha256: ownerReplacement.prunedSha256,
        preservedTargetChunkSections: ownerReplacement.preservedTargetChunkSections,
      };
    });
    const linkedTarget = compareLinkedTargetBytes(target, linkedElf, baserom);
    return {
      symbol: target.symbol,
      ...(target.compilerProfileId ? { compilerProfile: target.compilerProfileId } : {}),
      rowIndex: target.rowIndex,
      primaryId: target.primaryId,
      sectionName: target.sectionName,
      source: target.source,
      sourceSha256: target.sourceSha256,
      originalAssemblyFallback: target.originalAssembly,
      originalAssemblySha256: target.originalAssemblySha256,
      fallbackObject: chunkReplacement.fallbackRelative,
      fallbackObjectSha256: chunkReplacement.fallbackSha256,
      prunedAssemblyObject: chunkReplacement.linkedChunkRelative,
      prunedAssemblyObjectSha256: chunkReplacement.prunedSha256,
      preservedTargetChunkSections: chunkReplacement.preservedTargetChunkSections,
      owners: ownerReplacements,
      cObject: compiledTarget.objectRelative,
      cObjectSha256: compiledTarget.objectSha256,
      sourceObject: compiledTarget.proofObjectRelative,
      sourceObjectSha256: compiledTarget.proofObjectSha256,
      ...(compiledTarget.rawCompilerObjectRelative ? {
        rawCompilerObject: compiledTarget.rawCompilerObjectRelative,
        rawCompilerObjectSha256: compiledTarget.rawCompilerObjectSha256,
      } : {}),
      assemblerObject: compiledTarget.assemblerObjectRelative,
      assemblerObjectSha256: compiledTarget.assemblerObjectSha256,
      compilerAssembly: compiledTarget.compilerAssemblyRelative,
      compilerAssemblySha256: compiledTarget.compilerAssemblySha256,
      linkedAssembly: compiledTarget.linkedAssemblyRelative,
      linkedAssemblySha256: compiledTarget.linkedAssemblySha256,
      compilationInput: compiledTarget.compilationInput,
      sourceClass: compiledTarget.sourceClass,
      sourcePolicyDigest: compiledTarget.sourcePolicyDigest,
      compilerAssemblyRewritten: compiledTarget.compilerAssemblyRewritten,
      sourceObjectProof: {
        path: sourceObjectProofs.get(target.symbol).path,
        bytes: sourceObjectProofs.get(target.symbol).bytes,
        sha256: sourceObjectProofs.get(target.symbol).sha256,
      },

      objectTextSha256: compiledTarget.textSha256,
      objectTextOwners: compiledTarget.textOwners,
      splitContract: compiledTarget.splitContract,
      linkedTextSha256: linkedTarget.linkedTargetSha256,
      compilerTextFunctions: compiledTarget.compilerTextFunctions,
      relocations: compiledTarget.relocations,
      auxiliarySections: compiledTarget.auxiliarySections,
      auxiliaryInteriors: [...replacement.replacements.values()].flatMap((record) => (
        record.auxiliaryInteriors.filter((interior) => interior.symbol === target.symbol)
      )),
      auxiliaryTails: [...replacement.replacements.values()].flatMap((record) => (
        record.auxiliaryTails.filter((tail) => tail.symbol === target.symbol)
      )),
    };
  });

  const dependencyByPath = new Map();
  for (const classification of sourcePolicy.targets) {
    for (const dependency of classification.dependencies) {
      const previous = dependencyByPath.get(dependency.path);
      if (previous && JSON.stringify(previous) !== JSON.stringify(dependency)) {
        fail(`preprocessing dependency identity conflicts: ${dependency.path}`);
      }
      dependencyByPath.set(dependency.path, dependency);
    }
  }
  const report = {
    schemaVersion: 8,
    status: 'constructed',
    generator: 'tools/build_phase8_matching_c.js',
    acceptedInputs: {
      logicalFunctionConfig: phase8.logicalFunctionConfigIdentity,
      compilationGroupConfig: phase8.groupConfigIdentity,
      translationUnitsConfig: phase8.translationUnitsConfigIdentity,
      compilerProfilesConfig: phase8.compilerProfilesConfigIdentity,
      compilerProfileManifests: phase8.compilerProfileManifestIdentities,
      phase7Model: phase8.model.inputFiles,
      phase8Config: { bytes: fs.statSync(CONFIG_PATH).size, sha256: sha256File(CONFIG_PATH) },
      linkageConfig: {
        path: path.relative(ROOT, LINKAGE_CONFIG_PATH).replace(/\\/g, '/'),
        bytes: fs.statSync(LINKAGE_CONFIG_PATH).size,
        sha256: sha256File(LINKAGE_CONFIG_PATH),
      },
      multiOwnerConfig: {
        path: path.relative(ROOT, MULTI_OWNER_CONFIG_PATH).replace(/\\/g, '/'),
        bytes: fs.statSync(MULTI_OWNER_CONFIG_PATH).size,
        sha256: sha256File(MULTI_OWNER_CONFIG_PATH),
      },
      gnuBinutils26: {
        manifestPath: phase8.toolchain.identity.manifestPath,
        manifestSha256: phase8.toolchain.identity.manifestSha256,
        buildProvenancePath: phase8.toolchain.identity.buildProvenancePath,
        buildProvenanceSha256: phase8.toolchain.identity.buildProvenanceSha256,
      },
      sourcePolicy: {
        path: path.relative(ROOT, POLICY_CONFIG_PATH).replace(/\\/g, '/'),
        bytes: fs.statSync(POLICY_CONFIG_PATH).size,
        sha256: sha256File(POLICY_CONFIG_PATH),
      },
      cSources: phase8.targets.map((target) => ({ path: target.source, bytes: fs.statSync(path.join(ROOT, target.source)).size, sha256: target.sourceSha256 })),
      cDependencies: [...dependencyByPath.values()].sort((left, right) => left.path.localeCompare(right.path)),
      originalAssemblies: phase8.targets.flatMap((target) => target.textOwners.map((owner) => ({
        path: owner.originalAssembly,
        sha256: owner.originalAssemblySha256,
      }))),
      phase6CompilerManifest: { path: phase8.config.compiler.manifest, sha256: phase8.config.compiler.manifestSha256 },
    },
    runtime: pathIndependentRuntime(runtime),
    compiler: { ...compiler, usedToBuildTarget: true },
    compilerProfiles,
    sourcePolicy: {
      schemaVersion: sourcePolicy.schemaVersion,
      status: sourcePolicy.status,
      preprocessor: sourcePolicy.preprocessor,
      counts: sourcePolicy.counts,
      bytes: sourcePolicy.bytes,
      targets: sourcePolicy.targets,
    },
    basePhase7: phase7.identity,
    targetReplacements,
    objects: {
      linkedObjects: objectManifest.linkedObjects.length,
      manifest: { path: 'objects/manifest.json', bytes: objectManifest.bytes, sha256: objectManifest.sha256 },
    },
    linker: {
      flags: phase8.model.config.binutils.linkerFlags,
      scriptSha256: sha256File(linked.linkerScript),
      responseSha256: sha256File(linked.responseFile),
      elfReportSha256: sha256File(linked.elfReportFile),
    },
    outputs: Object.fromEntries([
      ['elf', 'phase8.elf'], ['map', 'phase8.map'], ['rom', 'phase8.us_rev0.z64'],
      ['layout', 'layout.json'], ['elfReport', 'phase8.elf-report.json'], ['objectManifest', 'objects/manifest.json'],
    ].map(([name, relative]) => [name, { bytes: fs.statSync(path.join(args.output, relative)).size, sha256: sha256File(path.join(args.output, relative)) }])),
  };
  textContract.publishCompactReport(path.join(args.output, 'build-report.json'), report);
  console.log(`Construction report SHA-256: ${sha256Buffer(Buffer.from(JSON.stringify(report, null, 2) + '\n'))}`);
  console.log(`Phase 8 construction: BUILT / UNVERIFIED (${report.outputs.rom.sha256})`);
  console.log(`Targets: ${phase8.targets.map((target) => target.symbol).join(', ')}`);
  console.log(`ELF: ${linked.elfFile}`);
  console.log(`Map: ${linked.mapFile}`);
  console.log(`ROM: ${linked.romFile}`);
}

if (require.main === module) {
  Promise.resolve(withVerificationProfile(process.argv.includes('--profile'), 'build-phase8', main)).catch((error) => {
    console.error(error && error.stack ? error.stack : String(error));
    process.exitCode = 1;
  });
}
module.exports = { construct };
