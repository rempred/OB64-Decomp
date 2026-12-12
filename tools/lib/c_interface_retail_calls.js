'use strict';
// Mechanical, baserom/ASM-proven waiver ONLY for authentic retail omitted-argument
// GP tail calls expressed via explicit typed cast against the real shared header.
// Never weakens global-zero or allows arbitrary ABI/declaration mismatches.
const fs = require('fs');
const path = require('path');
const crypto = require('crypto');
const types = require('./c_interface_types');
const exceptionPolicy = require('./c_interface_exceptions');

const FILE = 'config/c-interface-retail-calls.json';
const MANIFEST_FILE = 'asm/original/rev0/manifest.json';

const GP32_PRIMITIVES = new Set([
  'char',
  'signed char',
  'unsigned char',
  'short',
  'unsigned short',
  'int',
  'unsigned int',
  'long',
  'unsigned long',
  '_Bool',
]);

function digest(value) {
  const bytes = Buffer.isBuffer(value) || typeof value === 'string'
    ? value
    : JSON.stringify(value);
  return crypto.createHash('sha256').update(bytes).digest('hex').toUpperCase();
}

function fail(message) {
  throw new Error('C interface retail call contract: ' + message);
}

function uint32(value, label) {
  if (!Number.isSafeInteger(value) || value < 0 || value > 0xFFFFFFFF) {
    fail(`invalid ${label}`);
  }
  return value >>> 0;
}

function nonNegInt(value, label) {
  if (!Number.isSafeInteger(value) || value < 0) {
    fail(`invalid ${label}`);
  }
  return value;
}

function isGp32Param(shape) {
  if (!shape || typeof shape !== 'object') return false;
  if (shape.kind === 'pointer') return true;
  if (shape.kind === 'primitive') return GP32_PRIMITIVES.has(shape.name);
  return false;
}

function parseOriginalWords(asmText) {
  const words = [];
  const lines = asmText.split(/\r?\n/);
  for (const rawLine of lines) {
    const line = rawLine.trim();
    if (!line) continue;
    const match = /\.word\s+0x([0-9A-Fa-f]{1,8})\b/.exec(line);
    if (match) {
      words.push(parseInt(match[1], 16) >>> 0);
    }
  }
  return words;
}

// Conservative MIPS I/III instruction decoder for omitted-register window proofs.
// Returns { known, writes, isControlTransfer, branchTargetOffset, jumpTargetAddress, isIndirectJump }.
function decodeInstruction(word, offset, callerVma) {
  const op = (word >>> 26) & 63;
  const rs = (word >>> 21) & 31;
  const rt = (word >>> 16) & 31;
  const rd = (word >>> 11) & 31;
  const fn = word & 63;
  const simm = ((word & 0xFFFF) << 16) >> 16;

  let known = true;
  let writes = [];
  let isControlTransfer = false;
  let branchTargetOffset = null;
  let jumpTargetAddress = null;
  let isIndirectJump = false;

  if (op === 0) {
    // SPECIAL
    if (fn === 8) {
      // jr
      isControlTransfer = true;
      if (rs !== 31) isIndirectJump = true;
    } else if (fn === 9) {
      // jalr
      writes = [rd];
      isControlTransfer = true;
    } else if ([
      0, 2, 3, 4, 6, 7, 16, 18, 20, 22, 23,
      32, 33, 34, 35, 36, 37, 38, 39, 42, 43,
      44, 45, 46, 47, 56, 58, 59, 60, 62, 63,
    ].includes(fn)) {
      writes = [rd];
    } else if ([17, 19, 24, 25, 26, 27, 28, 29, 30, 31].includes(fn)) {
      writes = [];
    } else {
      known = false;
    }
  } else if (op === 1) {
    // REGIMM branches (bltz, bgez, bltzl, bgezl, bltzal, bgezal, bltzall, bgezall)
    if ([0, 1, 2, 3, 16, 17, 18, 19].includes(rt)) {
      isControlTransfer = true;
      branchTargetOffset = offset + 4 + simm * 4;
      if (rt >= 16) writes = [31];
    } else {
      known = false;
    }
  } else if (op === 2) {
    // j
    isControlTransfer = true;
    jumpTargetAddress = ((((callerVma + offset + 4) >>> 0) & 0xF0000000) | ((word & 0x03FFFFFF) << 2)) >>> 0;
  } else if (op === 3) {
    // jal
    isControlTransfer = true;
    writes = [31];
    jumpTargetAddress = ((((callerVma + offset + 4) >>> 0) & 0xF0000000) | ((word & 0x03FFFFFF) << 2)) >>> 0;
  } else if ([4, 5, 6, 7, 20, 21, 22, 23].includes(op)) {
    // beq, bne, blez, bgtz, beql, bnel, blezl, bgtzl
    isControlTransfer = true;
    branchTargetOffset = offset + 4 + simm * 4;
  } else if ([8, 9, 10, 11, 12, 13, 14, 15, 24, 25].includes(op)) {
    // addi, addiu, slti, sltiu, andi, ori, xori, lui, daddi, daddiu
    writes = [rt];
  } else if (op === 17) {
    // COP1
    if (rs === 8) {
      // bc1f, bc1t, bc1fl, bc1tl
      isControlTransfer = true;
      branchTargetOffset = offset + 4 + simm * 4;
    } else if ([0, 1, 2].includes(rs)) {
      // mfc1, dmfc1, cfc1
      writes = [rt];
    } else if ([4, 5, 6, 16, 17, 20, 21].includes(rs)) {
      // mtc1, dmtc1, ctc1, .s/.d/.w/.l FP arithmetic/move/convert/compare
      writes = [];
    } else {
      known = false;
    }
  } else if ([32, 33, 34, 35, 36, 37, 38, 39, 48, 55, 56].includes(op)) {
    // lb, lh, lwl, lw, lbu, lhu, lwr, lwu, ll, ld, sc
    writes = [rt];
  } else if ([40, 41, 42, 43, 44, 45, 46, 49, 53, 57, 61, 63].includes(op)) {
    // sb, sh, swl, sw, sdl, sdr, swr, lwc1, ldc1, swc1, sdc1, sd
    writes = [];
  } else {
    known = false;
  }

  return {
    word,
    known,
    writes: writes.filter((reg) => reg !== 0),
    isControlTransfer,
    branchTargetOffset,
    jumpTargetAddress,
    isIndirectJump,
  };
}

function validateConfigShape(config) {
  if (!config || typeof config !== 'object' || Array.isArray(config)) {
    fail('malformed config object');
  }
  if (config.schemaVersion !== 1 || config.phase !== 'permanent' || !Array.isArray(config.calls)) {
    fail('expected schemaVersion 1, phase permanent, and calls array');
  }
  const seenIds = new Set();
  const seenConflicts = new Set();
  for (const entry of config.calls) {
    if (!entry || typeof entry !== 'object' || Array.isArray(entry)) {
      fail('malformed call entry');
    }
    if (typeof entry.id !== 'string' || !entry.id || seenIds.has(entry.id)) {
      fail(`invalid or duplicate entry id: ${entry.id}`);
    }
    seenIds.add(entry.id);
    if (entry.kind !== 'retail-omitted-arg-call') {
      fail(`unsupported entry kind: ${entry.kind}`);
    }
    if (typeof entry.conflictId !== 'string' || !/^[A-F0-9]{64}$/.test(entry.conflictId)
        || seenConflicts.has(entry.conflictId)) {
      fail(`invalid or duplicate conflictId on ${entry.id}`);
    }
    seenConflicts.add(entry.conflictId);
    const { caller, provider, omittedRegisters, retailWindow } = entry;
    if (!caller || typeof caller.source !== 'string' || !caller.source
        || typeof caller.owner !== 'string' || !caller.owner
        || typeof caller.functionFingerprint !== 'string' || !/^[A-F0-9]{64}$/.test(caller.functionFingerprint)
        || typeof caller.anchor !== 'string' || !caller.anchor) {
      fail(`malformed caller pin on ${entry.id}`);
    }
    nonNegInt(caller.occurrence, `caller.occurrence on ${entry.id}`);
    if (!provider || typeof provider.source !== 'string' || !provider.source
        || typeof provider.name !== 'string' || !provider.name
        || typeof provider.functionFingerprint !== 'string' || !/^[A-F0-9]{64}$/.test(provider.functionFingerprint)
        || typeof provider.section !== 'string' || !provider.section) {
      fail(`malformed provider pin on ${entry.id}`);
    }
    uint32(provider.address, `provider.address on ${entry.id}`);
    if (!Array.isArray(omittedRegisters) || omittedRegisters.length === 0
        || omittedRegisters.some((r) => !Number.isSafeInteger(r) || r < 4 || r > 7)) {
      fail(`invalid omittedRegisters on ${entry.id}`);
    }
    if (!retailWindow || typeof retailWindow.asmPath !== 'string' || !retailWindow.asmPath
        || typeof retailWindow.asmSha256 !== 'string' || !/^[A-F0-9]{64}$/.test(retailWindow.asmSha256)
        || typeof retailWindow.callerSection !== 'string' || !retailWindow.callerSection) {
      fail(`malformed retailWindow on ${entry.id}`);
    }
    const prevOff = nonNegInt(retailWindow.precedingJalOffset, `precedingJalOffset on ${entry.id}`);
    const callOff = nonNegInt(retailWindow.callOffset, `callOffset on ${entry.id}`);
    if (prevOff % 4 !== 0 || callOff % 4 !== 0 || prevOff + 8 > callOff) {
      fail(`invalid window offsets on ${entry.id}`);
    }
    uint32(retailWindow.jalWord, `jalWord on ${entry.id}`);
    uint32(retailWindow.delayWord, `delayWord on ${entry.id}`);
  }
}

function readConfig(root) {
  const file = path.join(root, FILE);
  if (!fs.existsSync(file)) {
    return {
      config: { schemaVersion: 1, phase: 'permanent', calls: [] },
      input: null,
    };
  }
  const bytes = fs.readFileSync(file);
  const config = JSON.parse(bytes.toString('utf8'));
  validateConfigShape(config);
  return {
    config,
    input: {
      path: FILE,
      sha256: digest(bytes),
      bytes: bytes.length,
    },
  };
}

function verifyRetailWindow(root, output, buildReport, linked, entry) {
  const win = entry.retailWindow;
  const manifestPath = path.join(root, MANIFEST_FILE);
  if (!fs.existsSync(manifestPath)) fail('original assembly manifest missing');
  const manifestBytes = fs.readFileSync(manifestPath);
  const manifestSha = digest(manifestBytes);
  const manifestPin = buildReport?.acceptedInputs?.phase7Model?.find((x) => x.path === MANIFEST_FILE);
  if (manifestPin && manifestSha !== manifestPin.sha256) {
    fail('original assembly manifest changed');
  }
  const manifest = JSON.parse(manifestBytes.toString('utf8'));
  const parts = (manifest.chunks || []).flatMap((chunk) => chunk.parts || []);
  const matchingParts = parts.filter((p) => p.file === win.asmPath && p.sha256 === win.asmSha256);
  if (matchingParts.length !== 1) {
    fail(`retail assembly source not authenticated in manifest: ${win.asmPath}`);
  }
  const part = matchingParts[0];

  const asmFullPath = path.join(root, win.asmPath);
  if (!fs.existsSync(asmFullPath)) fail(`retail assembly source missing: ${win.asmPath}`);
  const asmBytes = fs.readFileSync(asmFullPath);
  if (digest(asmBytes) !== win.asmSha256) {
    fail(`retail assembly source sha256 mismatch: ${win.asmPath}`);
  }

  const words = parseOriginalWords(asmBytes.toString('utf8'));
  const expectedAsmBytes = Number(part.romEndExclusive) - Number(part.romStart);
  if (!Number.isSafeInteger(expectedAsmBytes) || expectedAsmBytes <= 0 || words.length * 4 !== expectedAsmBytes) {
    fail(`retail assembly word count mismatch: ${win.asmPath}`);
  }

  const sections = new Map((linked.sections || []).map((s) => [s.name, s]));
  const callerSection = sections.get(win.callerSection);
  if (!callerSection || (callerSection.flags & 4) === 0) {
    fail(`caller section missing or non-executable: ${win.callerSection}`);
  }
  const callerVma = uint32(callerSection.address, 'caller section VMA');
  if (win.callOffset + 8 > words.length * 4 || win.callOffset + 8 > callerSection.size) {
    fail(`retail call window outside caller owner: ${entry.id}`);
  }

  // Verify preceding JAL.
  const prevWord = words[win.precedingJalOffset / 4];
  if (((prevWord >>> 26) & 63) !== 3) {
    fail(`precedingJalOffset is not a JAL instruction on ${entry.id}`);
  }

  // Scan the entire caller .s for branches/jumps targeting inside (precedingJalOffset + 4, callOffset + 4].
  const windowStart = win.precedingJalOffset + 8;
  const windowEnd = win.callOffset + 4;
  for (let i = 0; i < words.length; i += 1) {
    const off = i * 4;
    const dec = decodeInstruction(words[i], off, callerVma);
    if (dec.isIndirectJump) {
      fail(`indirect jump prevents static window proof on ${entry.id} at +0x${off.toString(16)}`);
    }
    if (dec.branchTargetOffset !== null
        && dec.branchTargetOffset >= windowStart && dec.branchTargetOffset <= windowEnd) {
      fail(`branch at +0x${off.toString(16)} enters retail window at +0x${dec.branchTargetOffset.toString(16)}`);
    }
    if (dec.jumpTargetAddress !== null && ((words[i] >>> 26) & 63) === 2) {
      const rel = dec.jumpTargetAddress - callerVma;
      if (rel >= windowStart && rel <= windowEnd) {
        fail(`jump at +0x${off.toString(16)} enters retail window at +0x${rel.toString(16)}`);
      }
    }
  }

  // Verify every instruction in [windowStart, windowEnd]:
  // - callOffset must match jalWord targeting provider.address;
  // - callOffset + 4 must match delayWord;
  // - every instruction except callOffset must decode cleanly as non-branch/non-jump
  //   with zero writes to any register in omittedRegisters.
  const omittedSet = new Set(entry.omittedRegisters);
  for (let off = windowStart; off <= windowEnd; off += 4) {
    const w = words[off / 4];
    if (off === win.callOffset) {
      if (w !== win.jalWord || ((w >>> 26) & 63) !== 3) {
        fail(`retail JAL word mismatch at +0x${off.toString(16)} on ${entry.id}`);
      }
      const targetAddr = ((((callerVma + off + 4) >>> 0) & 0xF0000000) | ((w & 0x03FFFFFF) << 2)) >>> 0;
      if (targetAddr !== entry.provider.address) {
        fail(`retail JAL target 0x${targetAddr.toString(16)} != provider address 0x${entry.provider.address.toString(16)}`);
      }
      continue;
    }
    if (off === win.callOffset + 4 && w !== win.delayWord) {
      fail(`retail delay-slot word mismatch at +0x${off.toString(16)} on ${entry.id}`);
    }
    const dec = decodeInstruction(w, off, callerVma);
    if (!dec.known || dec.isControlTransfer) {
      fail(`unsupported or control-transfer instruction inside retail window at +0x${off.toString(16)} on ${entry.id}`);
    }
    for (const reg of dec.writes) {
      if (omittedSet.has(reg)) {
        fail(`retail window writes omitted register $${reg} at +0x${off.toString(16)} on ${entry.id}`);
      }
    }
  }

  // In full builds with authenticated phase8.elf + targetReplacements, verify linked bytes & R_MIPS_26.
  if (output && buildReport?.outputs?.elf) {
    const elfPath = path.join(output, 'phase8.elf');
    const elfBytes = fs.readFileSync(elfPath);
    const expectedElf = buildReport.outputs.elf;
    if (elfBytes.length !== expectedElf.bytes || digest(elfBytes) !== expectedElf.sha256) {
      fail('linked phase8.elf identity mismatch');
    }
    if (!Number.isSafeInteger(callerSection.offset)) {
      fail(`caller section missing ELF offset: ${win.callerSection}`);
    }
    const linkedJal = elfBytes.readUInt32BE(callerSection.offset + win.callOffset);
    const linkedDelay = elfBytes.readUInt32BE(callerSection.offset + win.callOffset + 4);
    if (linkedJal !== win.jalWord || linkedDelay !== win.delayWord) {
      fail(`linked ELF call words differ from retail window on ${entry.id}`);
    }
    if (Array.isArray(buildReport.targetReplacements)) {
      const replacements = buildReport.targetReplacements.filter(
        (t) => t.source === entry.caller.source
          && (t.symbol === entry.caller.owner
            || (t.compilerTextFunctions || []).some((f) => f.symbol === entry.caller.owner)),
      );
      if (replacements.length !== 1) {
        fail(`replacement record missing or ambiguous for ${entry.caller.source}#${entry.caller.owner}`);
      }
      const replacement = replacements[0];
      const owner = (replacement.owners || []).find((o) => o.sectionName === win.callerSection) || null;
      const expectedRelocOffset = (owner && Number.isSafeInteger(owner.logicalOffset) ? owner.logicalOffset : 0) + win.callOffset;
      const parseRelocOffset = (val) => (
        typeof val === 'string' && /^0x[0-9A-Fa-f]+$/i.test(val)
          ? Number.parseInt(val, 16)
          : val
      );
      const relocs = (replacement.relocations || []).filter(
        (r) => parseRelocOffset(r.offset) === expectedRelocOffset
          && r.type === 'R_MIPS_26'
          && r.symbol === entry.provider.name,
      );
      if (relocs.length !== 1) {
        fail(`expected R_MIPS_26 relocation to ${entry.provider.name} at +0x${expectedRelocOffset.toString(16)}`);
      }
    }
  }
}

function verifyTailGpTruncation(entry, report, units, linked, conflict) {
  if (!report || !Array.isArray(report.findings) || report.findings.length !== 0) {
    fail(`cannot admit retail call waiver while definite findings exist on ${entry.id}`);
  }
  const callerUnits = units.filter((u) => u.identity.source === entry.caller.source);
  const providerUnits = units.filter((u) => u.identity.source === entry.provider.source);
  if (callerUnits.length !== 1 || providerUnits.length !== 1) {
    fail(`caller or provider unit missing/ambiguous on ${entry.id}`);
  }
  const callerUnit = callerUnits[0];
  const providerUnit = providerUnits[0];

  const callerDefs = (callerUnit.analysis.functions || []).filter(
    (f) => f.definition && f.name === entry.caller.owner,
  );
  if (callerDefs.length !== 1 || callerDefs[0].bodyFingerprint !== entry.caller.functionFingerprint) {
    fail(`caller bodyFingerprint mismatch on ${entry.id}`);
  }

  const providerDefs = (providerUnit.analysis.functions || []).filter(
    (f) => f.definition && f.name === entry.provider.name,
  );
  if (providerDefs.length !== 1 || providerDefs[0].bodyFingerprint !== entry.provider.functionFingerprint) {
    fail(`provider bodyFingerprint mismatch on ${entry.id}`);
  }
  const providerDef = providerDefs[0];

  // Authenticate provider section and global symbol address in linked model.
  if (!Array.isArray(providerUnit.sections) || !providerUnit.sections.includes(entry.provider.section)) {
    fail(`provider unit does not own section ${entry.provider.section} on ${entry.id}`);
  }
  const providerSection = (linked.sections || []).find((s) => s.name === entry.provider.section);
  if (!providerSection) fail(`provider section missing in linked model: ${entry.provider.section}`);
  const providerSyms = (linked.symbols || []).filter(
    (s) => s.name === entry.provider.name && s.binding === 1 && s.symbolType === 2
      && s.sectionIndex === providerSection.index && s.value === entry.provider.address,
  );
  if (providerSyms.length !== 1) {
    fail(`provider global symbol/address mismatch for ${entry.provider.name} on ${entry.id}`);
  }

  // Locate exact call expression in callerUnit.
  const matchingCalls = (callerUnit.analysis.calls || []).filter(
    (c) => c.owner === entry.caller.owner
      && c.anchor === entry.caller.anchor
      && c.occurrence === entry.caller.occurrence,
  );
  if (matchingCalls.length !== 1) {
    fail(`call site not uniquely located in ${entry.caller.source}#${entry.caller.owner} on ${entry.id}`);
  }
  const call = matchingCalls[0];
  if (call.name || call.addressedDeclaration?.name !== entry.provider.name) {
    fail(`retail call must use explicit cast expression referencing ${entry.provider.name} on ${entry.id}`);
  }

  // Ensure every non-waived declaration/comparison in caller for this provider is compatible
  // (no conflicting local declaration, no K&R unprototyped declaration, and exactly one
  // incompatible cast invocation matching the pinned call site).
  const matchingComps = (report.comparisons || []).filter(
    (comp) => comp.caller === entry.caller.source && comp.name === entry.provider.name,
  );
  if (matchingComps.length === 0) {
    fail(`no comparisons found for ${entry.caller.source} -> ${entry.provider.name} on ${entry.id}`);
  }
  const incompatibleComps = [];
  for (const comp of matchingComps) {
    if (comp.result === 'incompatible') {
      incompatibleComps.push(comp);
    } else if (comp.result !== 'compatible') {
      fail(`unresolved/unknown declaration or comparison (${comp.result}) for ${entry.provider.name} in ${entry.caller.source}`);
    }
  }
  if (incompatibleComps.length !== 1) {
    fail(`expected exactly 1 incompatible cast comparison for ${entry.provider.name} in ${entry.caller.source}, found ${incompatibleComps.length}`);
  }
  const exactComp = incompatibleComps[0];
  if (exceptionPolicy.evidence(exactComp, units).id !== entry.conflictId
      || exactComp.owner !== entry.caller.owner
      || exactComp.anchor !== entry.caller.anchor
      || exactComp.occurrence !== entry.caller.occurrence) {
    fail(`incompatible comparison call-site pin mismatch for ${entry.id}`);
  }

  // Verify caller's own declaration of provider is fixed-prototype compatible (not K&R unspecified).
  const callerDecls = (callerUnit.analysis.functions || []).filter(
    (f) => !f.definition && f.name === entry.provider.name,
  );
  if (callerDecls.length === 0 || callerDecls.some((d) => d.contract?.mode !== 'fixed')) {
    fail(`caller must declare ${entry.provider.name} with a fixed prototype on ${entry.id}`);
  }

  // Verify conflict evidence metadata matches pinned caller/provider/use.
  if (conflict.caller !== entry.caller.source
      || conflict.provider !== entry.provider.source
      || conflict.providerName !== entry.provider.name
      || conflict.providerBody !== entry.provider.functionFingerprint) {
    fail(`conflict boundary metadata mismatch on ${entry.id}`);
  }

  // Verify strict tail GP truncation shape:
  // - both fixed, non-variadic
  // - return types compatible
  // - invoked.params.length < def.params.length <= 4
  // - every retained leading parameter is compatible
  // - every parameter (leading and omitted) maps 1:1 to a 32-bit GP register ($4..$7)
  const invoked = call.invoked;
  const def = providerDef.contract;
  const callerRecords = callerUnit.analysis.typeRecords || {};
  const providerRecords = providerUnit.analysis.typeRecords || {};
  if (!invoked || invoked.kind !== 'function' || invoked.mode !== 'fixed' || invoked.variadic
      || !def || def.kind !== 'function' || def.mode !== 'fixed' || def.variadic) {
    fail(`non-fixed or variadic signature rejected on ${entry.id}`);
  }
  if (types.compare(invoked.result, def.result, callerRecords, providerRecords, false) !== 'compatible') {
    fail(`return type mismatch rejected on ${entry.id}`);
  }
  if (invoked.params.length >= def.params.length || def.params.length > 4) {
    fail(`parameter truncation count out of bounds on ${entry.id}`);
  }
  for (let i = 0; i < def.params.length; i += 1) {
    if (!isGp32Param(def.params[i])) {
      fail(`parameter ${i} is not a 32-bit GP scalar/pointer on ${entry.id}`);
    }
    if (i < invoked.params.length) {
      if (!isGp32Param(invoked.params[i])
          || types.compare(invoked.params[i], def.params[i], callerRecords, providerRecords, true) !== 'compatible') {
        fail(`retained parameter ${i} is incompatible on ${entry.id}`);
      }
    }
  }
  const expectedOmitted = [];
  for (let i = invoked.params.length; i < def.params.length; i += 1) {
    expectedOmitted.push(4 + i);
  }
  if (JSON.stringify(entry.omittedRegisters) !== JSON.stringify(expectedOmitted)) {
    fail(`omittedRegisters ${JSON.stringify(entry.omittedRegisters)} != expected ${JSON.stringify(expectedOmitted)} on ${entry.id}`);
  }
}

function assess(root, output, buildReport, report, units, linked, actualRichConflicts, options = {}) {
  const { config, input } = readConfig(root);
  const scopedSources = options.scopedSources || null;
  const conflictById = new Map((actualRichConflicts || []).map((c) => [c.id, c]));
  const verified = [];
  const stale = [];
  const waivedIds = new Set();

  for (const entry of config.calls) {
    if (scopedSources && !scopedSources.has(entry.caller.source)) {
      continue;
    }
    const conflict = conflictById.get(entry.conflictId);
    if (!conflict) {
      stale.push(entry.id);
      fail(`stale retail call waiver (expected conflict not reproduced): ${entry.id}`);
    }
    verifyTailGpTruncation(entry, report, units, linked, conflict);
    verifyRetailWindow(root, output, buildReport, linked, entry);
    waivedIds.add(entry.conflictId);
    verified.push({
      id: entry.id,
      kind: entry.kind,
      conflictId: entry.conflictId,
      caller: entry.caller.source + '#' + entry.caller.owner,
      provider: entry.provider.source + '#' + entry.provider.name,
      omittedRegisters: entry.omittedRegisters,
      callOffset: entry.retailWindow.callOffset,
    });
  }

  return {
    pass: stale.length === 0,
    input,
    verified,
    stale,
    waivedIds,
  };
}

module.exports = {
  FILE,
  MANIFEST_FILE,
  decodeInstruction,
  parseOriginalWords,
  validateConfigShape,
  readConfig,
  assess,
};
