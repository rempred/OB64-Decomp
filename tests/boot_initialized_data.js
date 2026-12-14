'use strict';

const assert = require('assert');
const fs = require('fs');
const path = require('path');
const boot = require('../tools/lib/boot_initialized_data');
const { assembleWordAsmText } = require('../tools/lib/word_asm');
const { ROOT, loadAcceptedModel, sha256Buffer, validateDataRowCuts } = require('../tools/lib/phase7_conventional');

function runTests(model = loadAcceptedModel()) {
  const proof = model.bootInitializedDataProof;
  assert.deepStrictEqual(proof, { romStart: 0x1000, romEndExclusive: 0x101000,
    vramStart: 0x80070C00, vramEndExclusive: 0x80170C00, delta: 0x8006FC00,
    clearStart: 0x800AEDB0, clearEndExclusive: 0x800E9C20, preservedRomEndExclusive: 0x3F1B0 });
  const headerPath = 'data/source-owners/rev0/raw_header/0000_raw_header_00000000_00001000.srcbin';
  const header = fs.readFileSync(path.join(ROOT, headerPath));
  const source = fs.readFileSync(path.join(ROOT, 'asm/original/rev0/boot/boot_entry_clear_bss.s'), 'utf8');
  const clear = assembleWordAsmText(source).bytes;
  assert.deepStrictEqual(boot.authenticateSources(model.config, model.assemblyManifest, header, Buffer.from(source)), proof);
  assert.deepStrictEqual(boot.recognizeOriginalBytes(header, clear), proof);
  // Disassembly comments are not the emitted-word authority.
  assert.deepStrictEqual(boot.recognizeOriginalBytes(header,
    assembleWordAsmText(source.replace(/#.*$/gm, '# deliberately unrelated')).bytes), proof);
  let rejected = 0;
  const rejects = action => { assert.throws(action); rejected++; };
  for (const offset of [8, 0x4F0, 0x508, 0x590, 0x76C]) {
    const changed = Buffer.from(header); changed[offset + 3] ^= 4;
    rejects(() => boot.authenticateSources(model.config, model.assemblyManifest, changed, Buffer.from(source)));
  }
  rejects(() => boot.authenticateSources(model.config, model.assemblyManifest, header,
    Buffer.from(source.replace('.word 0x2508EDB0', '.word 0x2508EDB4'))));
  for (const offset of [0x4C4, 0x4D8, 0x4E8, 0x4F0, 0x500, 0x504, 0x508, 0x510, 0x58C, 0x590, 0x76C]) {
    const changed = Buffer.from(header); changed[offset + 3] ^= 4;
    rejects(() => boot.recognizeOriginalBytes(changed, clear));
  }
  for (const offset of [0, 4, 8, 12, 16, 24, 28, 32, 36]) {
    const changed = Buffer.from(clear); changed[offset + 3] ^= 4;
    rejects(() => boot.recognizeOriginalBytes(header, changed));
  }
  const changedConfig = structuredClone(model.config);
  delete changedConfig.acceptedInputSha256[headerPath];
  rejects(() => boot.loadProof(ROOT, changedConfig, model.assemblyManifest));
  changedConfig.acceptedInputSha256[headerPath] = '0'.repeat(64);
  rejects(() => boot.loadProof(ROOT, changedConfig, model.assemblyManifest));
  const changedManifest = structuredClone(model.assemblyManifest);
  changedManifest.chunks.flatMap(c => c.parts).find(p => p.file.endsWith('/boot_entry_clear_bss.s')).sha256 = '0'.repeat(64);
  rejects(() => boot.loadProof(ROOT, model.config, changedManifest));
  const validate = () => boot.validateSlabs(model.config, model.nonDescriptorLoadSlabs,
    model.overlays, model.rows, proof);
  const slab = model.nonDescriptorLoadSlabs.find(s => s.kind === 'boot-initialized-data');
  const row = model.rows[789], slice = row.slices[0];
  validate();
  // The identical object passes, then rejects only the named invalid mutation,
  // then passes again after restoration. This prevents broken fixtures from
  // giving vacuous negative coverage.
  function mutation(object, key, value, action = validate) {
    action(); const previous = object[key]; object[key] = value;
    try { rejects(action); } finally { object[key] = previous; }
    action();
  }
  mutation(model.config.rom, 'earlyBootLinearBase', proof.delta + 4);
  mutation(model.config.rom, 'earlyBootLinearEndExclusive', 0x3F1B0);
  mutation(slab, 'vramStart', slab.vramStart + 4);
  mutation(slab, 'romStart', slab.romStart + 4);
  mutation(slab, 'romStart', Number.MAX_SAFE_INTEGER);
  mutation(slab, 'executableRanges', [{ id: 'bad', romStart: slab.romStart, romEndExclusive: slab.romEndExclusive }]);
  mutation(slab, 'nonExecutableRanges', [{ id: 'bad', romStart: slab.romStart, romEndExclusive: slab.romEndExclusive }]);
  mutation(row, 'primaryClass', 'code');
  mutation(row, 'inputKind', 'splat-data');
  mutation(slice, 'executable', true);
  mutation(row, 'romEndExclusive', row.romEndExclusive - 4);
  mutation(row, 'part', null);
  mutation(slab, 'kind', 'loader-dma');
  const oldBound = model.config.rom.bootInitializedDataRomEndExclusive;
  model.config.rom.bootInitializedDataRomEndExclusive += 4;
  slab.romEndExclusive += 4; slab.vramEndExclusive += 4;
  try { rejects(validate); } finally {
    model.config.rom.bootInitializedDataRomEndExclusive = oldBound;
    slab.romEndExclusive -= 4; slab.vramEndExclusive -= 4;
  }
  validate();
  for (const conflict of [
    { id: 'rom-conflict', romStart: slab.romStart, romEndExclusive: slab.romEndExclusive, vramStart: 0x81000000, vramEndExclusive: 0x81001000 },
    { id: 'ram-conflict', romStart: 0x400000, romEndExclusive: 0x401000, vramStart: slab.vramStart, vramEndExclusive: slab.vramEndExclusive },
  ]) {
    model.nonDescriptorLoadSlabs.push(conflict);
    try { rejects(validate); } finally { model.nonDescriptorLoadSlabs.pop(); }
    model.overlays.push({ rom_start: conflict.romStart, rom_end_exclusive: conflict.romEndExclusive,
      vram_start: conflict.vramStart, vram_end_exclusive: conflict.vramEndExclusive });
    try { rejects(validate); } finally { model.overlays.pop(); }
    validate();
  }
  rejects(() => boot.validateSlabs(model.config, model.nonDescriptorLoadSlabs, model.overlays, model.rows, { ...proof }));

  assert.strictEqual(row.part.hasOwnerLabel, false);
  assert.deepStrictEqual([slice.sectionName, slice.romStart, slice.romEndExclusive, slice.vramStart,
    slice.vramEndExclusive, slice.bytes, slice.executable, slice.placementKind, slice.loadSlabId],
  ['.ob64.r0789', 0x3DDC0, 0x3F1B0, 0x800AD9C0, 0x800AEDB0, 5104, false,
    'non-descriptor-load-slab', 'boot-initialized-data-0003ddc0']);
  // Frozen E02 authority: commit09bb1810 conventional-build.json SHA4484916D;
  // accepted layout SHA16A712E0 (full identities/derivation in isolation handoff).
  const e02Cuts = [
    {
      "id": "registered-row4522-terminal",
      "rowIndex": 4522,
      "romStart": 2450440,
      "romEndExclusive": 2450448,
      "edge": "terminal",
      "sourceSha256": "AB49E1A8AF39F6E1FD54D63E9B7182A1A2751CAD9F6B5536B39F610746B738CC",
      "expectedSha256": "AF5570F5A1810B7AF78CAF4BC70A660F0DF51E42BAF91D4DE5B2328DE0E83DFC",
      "compilerFunctions": [
        {
          "symbol": "func_0025630C",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "registered-row4646-terminal",
      "rowIndex": 4646,
      "romStart": 2491420,
      "romEndExclusive": 2491424,
      "edge": "terminal",
      "sourceSha256": "408C79CD395E7366BE7482360D8E2AD5C4291C3BE909A4F166D036D412A637CB",
      "expectedSha256": "DF3F619804A92FDB4057192DC43DD748EA778ADC52BC498CE80524C014B81119",
      "compilerFunctions": [
        {
          "symbol": "func_002603EC",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "registered-row4656-terminal",
      "rowIndex": 4656,
      "romStart": 2493848,
      "romEndExclusive": 2493856,
      "edge": "terminal",
      "sourceSha256": "8DFEE405B38D4841DD345FB75016C4B9387A1ACD1DE012B7D503A7A7194BCB4C",
      "expectedSha256": "AF5570F5A1810B7AF78CAF4BC70A660F0DF51E42BAF91D4DE5B2328DE0E83DFC",
      "compilerFunctions": [
        {
          "symbol": "func_00260CE0",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "registered-row4673-terminal",
      "rowIndex": 4673,
      "romStart": 2497668,
      "romEndExclusive": 2497680,
      "edge": "terminal",
      "sourceSha256": "FB60A503D6E24A28BAA2E61BDC1460BD7BE3A3FF7EEB58D741DE7866C5564FC4",
      "expectedSha256": "15EC7BF0B50732B49F8228E07D24365338F9E3AB994B00AF08E5A3BFFE55FD8B",
      "compilerFunctions": [
        {
          "symbol": "func_00261BD4",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "registered-row4723-terminal",
      "rowIndex": 4723,
      "romStart": 2504332,
      "romEndExclusive": 2504336,
      "edge": "terminal",
      "sourceSha256": "04292A1F0D3F737139CC5EE7AD1399ED07129F17639E7773FDF0A3FC6B15B9AF",
      "expectedSha256": "DF3F619804A92FDB4057192DC43DD748EA778ADC52BC498CE80524C014B81119",
      "compilerFunctions": [
        {
          "symbol": "func_00263400",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "registered-row4727-terminal",
      "rowIndex": 4727,
      "romStart": 2504908,
      "romEndExclusive": 2504912,
      "edge": "terminal",
      "sourceSha256": "37762FB1B2D79675D37000B61973BF79CC1C9707408C07BCE75B5C757AF483FC",
      "expectedSha256": "DF3F619804A92FDB4057192DC43DD748EA778ADC52BC498CE80524C014B81119",
      "compilerFunctions": [
        {
          "symbol": "func_002637DC",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    }
  ];
  // Accepted after the frozen E02 fixture: P02 3b63bb3c (four cuts),
  // E04 e86969ed (two), P04 76b2ce11 (one). Exact source/ROM identities below
  // come from those commits; none of the frozen predecessor hashes is replaced.
  const successorCuts = [
    {
      "id": "registered-row4867-terminal",
      "rowIndex": 4867,
      "romStart": 2545516,
      "romEndExclusive": 2545520,
      "edge": "terminal",
      "sourceSha256": "B01B289F6A12D6346AE818DA428F40FF51E9A8EF30B8D324CDDB9E21D9E9684F",
      "expectedSha256": "DF3F619804A92FDB4057192DC43DD748EA778ADC52BC498CE80524C014B81119",
      "compilerFunctions": [
        {
          "symbol": "func_0026d714",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "registered-row4878-terminal",
      "rowIndex": 4878,
      "romStart": 2552276,
      "romEndExclusive": 2552288,
      "edge": "terminal",
      "sourceSha256": "53644A158567B59F6148E2936101750E4414028D6951463FDD4CBD813FABCC15",
      "expectedSha256": "15EC7BF0B50732B49F8228E07D24365338F9E3AB994B00AF08E5A3BFFE55FD8B",
      "compilerFunctions": [
        {
          "symbol": "func_0026F12C",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "registered-row4899-terminal",
      "rowIndex": 4899,
      "romStart": 2563620,
      "romEndExclusive": 2563632,
      "edge": "terminal",
      "sourceSha256": "CAFBFA88F153010D104056271A39E5A78E57F4A8AD7A037B230589D488D4EA6D",
      "expectedSha256": "15EC7BF0B50732B49F8228E07D24365338F9E3AB994B00AF08E5A3BFFE55FD8B",
      "compilerFunctions": [
        {
          "symbol": "func_00271DBC",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "registered-row4904-terminal",
      "rowIndex": 4904,
      "romStart": 2566020,
      "romEndExclusive": 2566032,
      "edge": "terminal",
      "sourceSha256": "2B61D69032136A8C1861BBB6AE81C5461F28DE9E42D143ACD243299A428CEB49",
      "expectedSha256": "15EC7BF0B50732B49F8228E07D24365338F9E3AB994B00AF08E5A3BFFE55FD8B",
      "compilerFunctions": [
        {
          "symbol": "func_0027271C",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "registered-row4629-terminal",
      "rowIndex": 4629,
      "romStart": 2488296,
      "romEndExclusive": 2488304,
      "edge": "terminal",
      "sourceSha256": "6F5CC16EB09B6DDC6AE68FE2CE82858DD2970C261DFB47B7675CD170608DF70C",
      "expectedSha256": "AF5570F5A1810B7AF78CAF4BC70A660F0DF51E42BAF91D4DE5B2328DE0E83DFC",
      "compilerFunctions": [
        {
          "symbol": "battle_roster_get_actor_world_z",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "registered-row4861-terminal",
      "rowIndex": 4861,
      "romStart": 2542824,
      "romEndExclusive": 2542832,
      "edge": "terminal",
      "sourceSha256": "F07C2AFF69E8F1B4DF659BE1F80B01E11E2C5F645EDFB0424D562A348A726E35",
      "expectedSha256": "AF5570F5A1810B7AF78CAF4BC70A660F0DF51E42BAF91D4DE5B2328DE0E83DFC",
      "compilerFunctions": [
        {
          "symbol": "func_0026CCB4",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row4956-terminal",
      "rowIndex": 4956,
      "romStart": 2584536,
      "romEndExclusive": 2584544,
      "edge": "terminal",
      "sourceSha256": "E52D0EE3A9BDBC14540AC337E081BD9053ED0BB3F729DBAC1CF6BF8A38C7AE78",
      "expectedSha256": "AF5570F5A1810B7AF78CAF4BC70A660F0DF51E42BAF91D4DE5B2328DE0E83DFC",
      "compilerFunctions": [
        {
          "symbol": "func_00276e48",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    }
  ];
  // The earlier eight cuts and the nine newer successors are explicit fixtures,
  // not a census copied from the current model. Their sources are authenticated
  // below against pinned input rows and the complete canonical ROM owners.
  const earlierCuts = [
    {
      "id": "registered-row58-terminal",
      "rowIndex": 58,
      "romStart": 26840,
      "romEndExclusive": 26848,
      "edge": "terminal",
      "sourceSha256": "59C9C72EF37287D5B2814AF55636FB803B1041342A2A006EBF8EA38F2E1FF33D",
      "expectedSha256": "AF5570F5A1810B7AF78CAF4BC70A660F0DF51E42BAF91D4DE5B2328DE0E83DFC",
      "compilerFunctions": [
        {
          "symbol": "func_000065E4",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        },
        {
          "symbol": "func_00006724",
          "binding": "GLOBAL",
          "entryEvidence": "fixed-address-call"
        },
        {
          "symbol": "func_00006830",
          "binding": "LOCAL",
          "entryEvidence": "internal-call-only"
        }
      ]
    },
    {
      "id": "registered-row2351-leading",
      "rowIndex": 2351,
      "romStart": 1182652,
      "romEndExclusive": 1182656,
      "edge": "leading",
      "sourceSha256": "ABB7CD02C14D08061E2CC6D3E9FFBF87B6BD328D2B569EDADCAB1C63F3210660",
      "expectedSha256": "DF3F619804A92FDB4057192DC43DD748EA778ADC52BC498CE80524C014B81119",
      "compilerFunctions": [
        {
          "symbol": "func_00120BC0",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "registered-row2327-terminal",
      "rowIndex": 2327,
      "romStart": 1160228,
      "romEndExclusive": 1160240,
      "edge": "terminal",
      "sourceSha256": "49D476B0505B845A4CD7535B0884AD3706C81C724BB73B8C69CE4FD1E658D49C",
      "expectedSha256": "15EC7BF0B50732B49F8228E07D24365338F9E3AB994B00AF08E5A3BFFE55FD8B",
      "compilerFunctions": [
        {
          "symbol": "func_0011B344",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "registered-row2287-terminal",
      "rowIndex": 2287,
      "romStart": 1114460,
      "romEndExclusive": 1114464,
      "edge": "terminal",
      "sourceSha256": "0E9F377D78A56ED7844EE98998A5C17A1818A3F9EE0C74BA1998F1BF415F0E65",
      "expectedSha256": "DF3F619804A92FDB4057192DC43DD748EA778ADC52BC498CE80524C014B81119",
      "compilerFunctions": [
        {
          "symbol": "func_0010DDB4",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "library-l1-row554-terminal",
      "rowIndex": 554,
      "romStart": 145812,
      "romEndExclusive": 145824,
      "edge": "terminal",
      "sourceSha256": "B07EBA870ACDCD8C6EFC72CC07891650030E51635B8998A70A1BCE861237FC1E",
      "expectedSha256": "15EC7BF0B50732B49F8228E07D24365338F9E3AB994B00AF08E5A3BFFE55FD8B",
      "compilerFunctions": [
        {
          "symbol": "func_00023970",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "library-l1-row555-terminal",
      "rowIndex": 555,
      "romStart": 146132,
      "romEndExclusive": 146144,
      "edge": "terminal",
      "sourceSha256": "BE597DCC88FB9B182EB597F83CB15317EF8E614AF9893AA9B9AF12E8EF9554CB",
      "expectedSha256": "15EC7BF0B50732B49F8228E07D24365338F9E3AB994B00AF08E5A3BFFE55FD8B",
      "compilerFunctions": [
        {
          "symbol": "osJamMesg",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "library-l1-row556-terminal",
      "rowIndex": 556,
      "romStart": 146436,
      "romEndExclusive": 146448,
      "edge": "terminal",
      "sourceSha256": "7A0348D3C787FF3F5B8EF6772CC9143D54BBC0BECC44A4007716D877ACC7B029",
      "expectedSha256": "15EC7BF0B50732B49F8228E07D24365338F9E3AB994B00AF08E5A3BFFE55FD8B",
      "compilerFunctions": [
        {
          "symbol": "osRecvMesg",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "registered-row581-terminal",
      "rowIndex": 581,
      "romStart": 150856,
      "romEndExclusive": 150864,
      "edge": "terminal",
      "sourceSha256": "55952F60D9717D30387C99850FFE5B29116E590C607EB1AC68AF0B1D80BC08DA",
      "expectedSha256": "AF5570F5A1810B7AF78CAF4BC70A660F0DF51E42BAF91D4DE5B2328DE0E83DFC",
      "compilerFunctions": [
        {
          "symbol": "func_00024C60",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        },
        {
          "symbol": "func_00024D30",
          "binding": "GLOBAL",
          "entryEvidence": "fixed-address-call"
        }
      ]
    }
  ];
  const newSuccessorCuts = [
    {
      "id": "routine-row4461-terminal",
      "rowIndex": 4461,
      "romStart": 2419308,
      "romEndExclusive": 2419312,
      "edge": "terminal",
      "sourceSha256": "FA3E27AEE0D00CD8808356B2AAF1E72F0DF4D6FF452E3398548B11856DA73566",
      "expectedSha256": "DF3F619804A92FDB4057192DC43DD748EA778ADC52BC498CE80524C014B81119",
      "compilerFunctions": [
        {
          "symbol": "func_0024E9BC",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row4490-terminal",
      "rowIndex": 4490,
      "romStart": 2433756,
      "romEndExclusive": 2433760,
      "edge": "terminal",
      "sourceSha256": "0015705F948B906636A327E043717806933B9BCC57090DDFA78859AC34F900F2",
      "expectedSha256": "DF3F619804A92FDB4057192DC43DD748EA778ADC52BC498CE80524C014B81119",
      "compilerFunctions": [
        {
          "symbol": "func_00252198",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row4547-terminal",
      "rowIndex": 4547,
      "romStart": 2465960,
      "romEndExclusive": 2465968,
      "edge": "terminal",
      "sourceSha256": "B7259769575F01AE2643364942F2099FD3502F73AA764657890AC072DF9ECE47",
      "expectedSha256": "AF5570F5A1810B7AF78CAF4BC70A660F0DF51E42BAF91D4DE5B2328DE0E83DFC",
      "compilerFunctions": [
        {
          "symbol": "func_00259FD4",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row4585-terminal",
      "rowIndex": 4585,
      "romStart": 2477488,
      "romEndExclusive": 2477492,
      "edge": "terminal",
      "sourceSha256": "C79D101FCCA039ACD55BBE8B4AFECEBBB7A5E3A0212E1F2D07983EBAB7FFAAD7",
      "expectedSha256": "DF3F619804A92FDB4057192DC43DD748EA778ADC52BC498CE80524C014B81119",
      "compilerFunctions": [
        {
          "symbol": "func_0025CD38",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row4815-terminal",
      "rowIndex": 4815,
      "romStart": 2531060,
      "romEndExclusive": 2531072,
      "edge": "terminal",
      "sourceSha256": "AB08704EB9CEBED5F1026416FBECCFD0818B6656BACCEB973F51C553EA986F25",
      "expectedSha256": "15EC7BF0B50732B49F8228E07D24365338F9E3AB994B00AF08E5A3BFFE55FD8B",
      "compilerFunctions": [
        {
          "symbol": "func_00269E38",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row4833-terminal",
      "rowIndex": 4833,
      "romStart": 2536284,
      "romEndExclusive": 2536288,
      "edge": "terminal",
      "sourceSha256": "8C5C56C204A9DF8C2149E954AAAFA32C1A02D041F0201850D92904A6C741D6B9",
      "expectedSha256": "DF3F619804A92FDB4057192DC43DD748EA778ADC52BC498CE80524C014B81119",
      "compilerFunctions": [
        {
          "symbol": "func_0026B32C",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row4835-terminal",
      "rowIndex": 4835,
      "romStart": 2537492,
      "romEndExclusive": 2537504,
      "edge": "terminal",
      "sourceSha256": "C8A4BD63107F978B7C3C96C7FC2EC1A8C04B4C22ADB608E13BF56CA5DF1BE039",
      "expectedSha256": "15EC7BF0B50732B49F8228E07D24365338F9E3AB994B00AF08E5A3BFFE55FD8B",
      "compilerFunctions": [
        {
          "symbol": "func_0026B7E4",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row4839-terminal",
      "rowIndex": 4839,
      "romStart": 2539052,
      "romEndExclusive": 2539056,
      "edge": "terminal",
      "sourceSha256": "93C1870D276ECC4258156CD657DDD646C5DE34A7AC1DF5A165D153C31AFF1BCE",
      "expectedSha256": "DF3F619804A92FDB4057192DC43DD748EA778ADC52BC498CE80524C014B81119",
      "compilerFunctions": [
        {
          "symbol": "func_0026BDFC",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "e07-c09c-terminal",
      "rowIndex": 4845,
      "romStart": 2540008,
      "romEndExclusive": 2540016,
      "edge": "terminal",
      "sourceSha256": "148BAEF0E0C4CB3C0B86E5229AF909394F3D3B52AAB83015549F1CF6C05EDFDA",
      "expectedSha256": "AF5570F5A1810B7AF78CAF4BC70A660F0DF51E42BAF91D4DE5B2328DE0E83DFC",
      "compilerFunctions": [
        {
          "symbol": "func_0026C09C",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    }
  ];
  // E09 admitted these original four-byte terminal suffixes after the prior fixture set.
  const e09SuccessorCuts = [
    {
      "id": "routine-row4595-terminal",
      "rowIndex": 4595,
      "romStart": 2481224,
      "romEndExclusive": 2481228,
      "edge": "terminal",
      "sourceSha256": "52ECF3EBC4C19E0933174F1682A24B528F21C0D723E16757236B240CA42A9487",
      "expectedSha256": "DF3F619804A92FDB4057192DC43DD748EA778ADC52BC498CE80524C014B81119",
      "compilerFunctions": [
        {
          "symbol": "func_0025DB50",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row4596-terminal",
      "rowIndex": 4596,
      "romStart": 2481548,
      "romEndExclusive": 2481552,
      "edge": "terminal",
      "sourceSha256": "601D4B78FC006F531C6B7D773622F743CF885C142E2E8FD17C24D10B175267C2",
      "expectedSha256": "DF3F619804A92FDB4057192DC43DD748EA778ADC52BC498CE80524C014B81119",
      "compilerFunctions": [
        {
          "symbol": "func_0025DC4C",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    }
  ];
  // Independently authenticated E03/E05/E06/P06 terminal owners; literal fixtures
  // retain the exact full-census and source/ROM checks below.
  const acceptedWaveCuts = [
    {
      "id": "routine-row4691-terminal",
      "rowIndex": 4691,
      "romStart": 2499652,
      "romEndExclusive": 2499664,
      "edge": "terminal",
      "sourceSha256": "60AC9BE558189B28F997E5F9FB6C7BB83AC14951BA1362EE6EADE9607D6B5EFA",
      "expectedSha256": "15EC7BF0B50732B49F8228E07D24365338F9E3AB994B00AF08E5A3BFFE55FD8B",
      "compilerFunctions": [
        {
          "symbol": "func_00262434",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row4712-terminal",
      "rowIndex": 4712,
      "romStart": 2501812,
      "romEndExclusive": 2501824,
      "edge": "terminal",
      "sourceSha256": "8A7A0B6C0EF1FB32C92313B45BD19EED723AE19F067A65B8ACCA1C75F07DE305",
      "expectedSha256": "15EC7BF0B50732B49F8228E07D24365338F9E3AB994B00AF08E5A3BFFE55FD8B",
      "compilerFunctions": [
        {
          "symbol": "func_00262C94",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row4741-terminal",
      "rowIndex": 4741,
      "romStart": 2510772,
      "romEndExclusive": 2510784,
      "edge": "terminal",
      "sourceSha256": "BB20124E907A9B55F400C4C236FD836CD670B30EBD9F9FED59B1A6E095E20078",
      "expectedSha256": "15EC7BF0B50732B49F8228E07D24365338F9E3AB994B00AF08E5A3BFFE55FD8B",
      "compilerFunctions": [
        {
          "symbol": "func_00264f58",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row4752-terminal",
      "rowIndex": 4752,
      "romStart": 2516132,
      "romEndExclusive": 2516144,
      "edge": "terminal",
      "sourceSha256": "12D785CBE10E653531EA553D53204AC98C8C5A45C8BD73A73A523FFCEB445CCD",
      "expectedSha256": "15EC7BF0B50732B49F8228E07D24365338F9E3AB994B00AF08E5A3BFFE55FD8B",
      "compilerFunctions": [
        {
          "symbol": "func_00266484",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row4764-terminal",
      "rowIndex": 4764,
      "romStart": 2520036,
      "romEndExclusive": 2520048,
      "edge": "terminal",
      "sourceSha256": "7947884C3502B0C0CE4508D56FE37B012FBDCB61546EB633752937E7E67AF1BD",
      "expectedSha256": "15EC7BF0B50732B49F8228E07D24365338F9E3AB994B00AF08E5A3BFFE55FD8B",
      "compilerFunctions": [
        {
          "symbol": "func_002673C4",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row4768-terminal",
      "rowIndex": 4768,
      "romStart": 2520900,
      "romEndExclusive": 2520912,
      "edge": "terminal",
      "sourceSha256": "A6B985419C2980F99DDA7D219F0D32B6A278507EB3BF0945F601D39DA882FEE4",
      "expectedSha256": "15EC7BF0B50732B49F8228E07D24365338F9E3AB994B00AF08E5A3BFFE55FD8B",
      "compilerFunctions": [
        {
          "symbol": "func_00267668",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row4800-terminal",
      "rowIndex": 4800,
      "romStart": 2528356,
      "romEndExclusive": 2528368,
      "edge": "terminal",
      "sourceSha256": "6CE4DFD46067285FD518A266655CB925CB7D76E8687D67C23F2B323280104974",
      "expectedSha256": "15EC7BF0B50732B49F8228E07D24365338F9E3AB994B00AF08E5A3BFFE55FD8B",
      "compilerFunctions": [
        {
          "symbol": "func_002693C4",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row4966-terminal",
      "rowIndex": 4966,
      "romStart": 2588548,
      "romEndExclusive": 2588560,
      "edge": "terminal",
      "sourceSha256": "E40494FB6A65A87EC51AE5E8DA9A07EB491B10E89C443B64DECF7E59969A87FF",
      "expectedSha256": "15EC7BF0B50732B49F8228E07D24365338F9E3AB994B00AF08E5A3BFFE55FD8B",
      "compilerFunctions": [
        {
          "symbol": "func_00277EBC",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row4971-terminal",
      "rowIndex": 4971,
      "romStart": 2592696,
      "romEndExclusive": 2592704,
      "edge": "terminal",
      "sourceSha256": "4DC912800B9E4572CF30A1639B5EF3464888858D925FB8E2C4DE082737D98968",
      "expectedSha256": "AF5570F5A1810B7AF78CAF4BC70A660F0DF51E42BAF91D4DE5B2328DE0E83DFC",
      "compilerFunctions": [
        {
          "symbol": "func_00278D5C",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    }
  ];
  // C01 retained this original ASM word after its complete 1004-byte C body.
  // Accepted in fece5b83; the split preserves the 1008-byte original owner.
  const c01Cuts = [{
    id: 'c01-row1831-terminal',
    rowIndex: 1831,
    romStart: 0x000C4A3C,
    romEndExclusive: 0x000C4A40,
    edge: 'terminal',
    sourceSha256: '8D9C9298ECC3CCEA5816D60A5A960812270A68F882906EE4BB905CCAC7C6FA3C',
    expectedSha256: 'DF3F619804A92FDB4057192DC43DD748EA778ADC52BC498CE80524C014B81119',
    compilerFunctions: [{ symbol: 'func_000c4650', binding: 'GLOBAL', entryEvidence: 'owner' }],
  }];
  // Independently frozen from accepted commits be483783 (5151), 1010386e (5142),
  // and f91e66c3 (330/340/1047/1265/2226/3989/4258). The checks below
  // authenticate each complete original ASM owner and retained range against retail.
  const laterAcceptedCuts = [
    {
      "id": "routine-row5151-terminal",
      "rowIndex": 5151,
      "romStart": 2664364,
      "romEndExclusive": 2664368,
      "edge": "terminal",
      "sourceSha256": "9F25C895D9F01E2E8FD16EE036CA2B6DF9C558B33857004670AFE8226360C98B",
      "expectedSha256": "DF3F619804A92FDB4057192DC43DD748EA778ADC52BC498CE80524C014B81119",
      "compilerFunctions": [
        {
          "symbol": "func_0028a6e4",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row5142-terminal",
      "rowIndex": 5142,
      "romStart": 2660220,
      "romEndExclusive": 2660224,
      "edge": "terminal",
      "sourceSha256": "46F998C344B95A7EFF39271BDCFA08FA1871622592E88DF0389EC5D349426F3F",
      "expectedSha256": "DF3F619804A92FDB4057192DC43DD748EA778ADC52BC498CE80524C014B81119",
      "compilerFunctions": [
        {
          "symbol": "func_00289558",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row330-terminal",
      "rowIndex": 330,
      "romStart": 96168,
      "romEndExclusive": 96176,
      "edge": "terminal",
      "sourceSha256": "483624493EF2867F214CC9B3E01CE85EB1D1E867ADCCA25C738F3AD10C0C55C0",
      "expectedSha256": "AF5570F5A1810B7AF78CAF4BC70A660F0DF51E42BAF91D4DE5B2328DE0E83DFC",
      "compilerFunctions": [
        {
          "symbol": "func_00017664",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row340-terminal",
      "rowIndex": 340,
      "romStart": 99324,
      "romEndExclusive": 99328,
      "edge": "terminal",
      "sourceSha256": "7080BC4A6DA29CA6313B3D4DA7C61532CD794D2B9B010A13344FA548E9725932",
      "expectedSha256": "DF3F619804A92FDB4057192DC43DD748EA778ADC52BC498CE80524C014B81119",
      "compilerFunctions": [
        {
          "symbol": "func_000183c4",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row1047-terminal",
      "rowIndex": 1047,
      "romStart": 300504,
      "romEndExclusive": 300512,
      "edge": "terminal",
      "sourceSha256": "09A0F46CF68BD607D2BEE1C60655CF95FBCC75044DAEBF67E79419AFD91D8CD7",
      "expectedSha256": "AF5570F5A1810B7AF78CAF4BC70A660F0DF51E42BAF91D4DE5B2328DE0E83DFC",
      "compilerFunctions": [
        {
          "symbol": "func_00049574",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row1265-terminal",
      "rowIndex": 1265,
      "romStart": 377292,
      "romEndExclusive": 377296,
      "edge": "terminal",
      "sourceSha256": "4377E7525A1F7E7A75CBBB143A12292F24BDDA52BB8B2878A46C81C95BD4BD78",
      "expectedSha256": "DF3F619804A92FDB4057192DC43DD748EA778ADC52BC498CE80524C014B81119",
      "compilerFunctions": [
        {
          "symbol": "func_0005c1a8",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row2226-terminal",
      "rowIndex": 2226,
      "romStart": 1072316,
      "romEndExclusive": 1072320,
      "edge": "terminal",
      "sourceSha256": "21F6736C878058C785D03AA0BD018A70359A609AF4E7DDB3B577443AB6792E95",
      "expectedSha256": "DF3F619804A92FDB4057192DC43DD748EA778ADC52BC498CE80524C014B81119",
      "compilerFunctions": [
        {
          "symbol": "func_00105C78",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row3989-terminal",
      "rowIndex": 3989,
      "romStart": 2177864,
      "romEndExclusive": 2177872,
      "edge": "terminal",
      "sourceSha256": "6FAE73416E50833D18EA53C17CE1750506BAEA555E182BC516F622F200A4DB05",
      "expectedSha256": "AF5570F5A1810B7AF78CAF4BC70A660F0DF51E42BAF91D4DE5B2328DE0E83DFC",
      "compilerFunctions": [
        {
          "symbol": "func_00213B24",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row4258-terminal",
      "rowIndex": 4258,
      "romStart": 2339804,
      "romEndExclusive": 2339808,
      "edge": "terminal",
      "sourceSha256": "8B4127C0067DC54744CBB6BCD2B23E9191B9E706447451A904032101A140128C",
      "expectedSha256": "DF3F619804A92FDB4057192DC43DD748EA778ADC52BC498CE80524C014B81119",
      "compilerFunctions": [
        {
          "symbol": "func_0023B3D4",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row4320-terminal",
      "rowIndex": 4320,
      "romStart": 2364940,
      "romEndExclusive": 2364944,
      "edge": "terminal",
      "sourceSha256": "B01B52DB7844148E206356D4B6F8F79DE01018619D615F678EC37F02F23754FA",
      "expectedSha256": "DF3F619804A92FDB4057192DC43DD748EA778ADC52BC498CE80524C014B81119",
      "compilerFunctions": [
        {
          "symbol": "func_00241494",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row2786-terminal",
      "rowIndex": 2786,
      "romStart": 1435244,
      "romEndExclusive": 1435248,
      "edge": "terminal",
      "sourceSha256": "519915996776050545024DB3219E7D1CDBC64B1E39B04CA3A34F5CBD0D0D7477",
      "expectedSha256": "DF3F619804A92FDB4057192DC43DD748EA778ADC52BC498CE80524C014B81119",
      "compilerFunctions": [
        {
          "symbol": "func_0015E498",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "formation-row3858-terminal",
      "rowIndex": 3858,
      "romStart": 2145492,
      "romEndExclusive": 2145504,
      "edge": "terminal",
      "sourceSha256": "11A891EAA5FD2E5202B79BB62DA578F63E68F937A0C2599EABF4362850AA426F",
      "expectedSha256": "15EC7BF0B50732B49F8228E07D24365338F9E3AB994B00AF08E5A3BFFE55FD8B",
      "compilerFunctions": [
        {
          "symbol": "func_00209F74",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row1333-terminal",
      "rowIndex": 1333,
      "romStart": 450424,
      "romEndExclusive": 450432,
      "edge": "terminal",
      "sourceSha256": "0797F9E0A492312C9A8594C13316B5C6F8BB79855D7F13A83F6C8AE9708B8CCC",
      "expectedSha256": "AF5570F5A1810B7AF78CAF4BC70A660F0DF51E42BAF91D4DE5B2328DE0E83DFC",
      "compilerFunctions": [
        {
          "symbol": "func_0006df34",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row1402-terminal",
      "rowIndex": 1402,
      "romStart": 492444,
      "romEndExclusive": 492448,
      "edge": "terminal",
      "sourceSha256": "A47734A2541D4905AA5821A2662285C0B13116C24BD75E7BB026B7CED3E6ECB4",
      "expectedSha256": "DF3F619804A92FDB4057192DC43DD748EA778ADC52BC498CE80524C014B81119",
      "compilerFunctions": [
        {
          "symbol": "func_00078344",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row1808-terminal",
      "rowIndex": 1808,
      "romStart": 792044,
      "romEndExclusive": 792048,
      "edge": "terminal",
      "sourceSha256": "38B0DEF00C5EEF651AE911D9036535508B105435205BC016F1C21AF1129751EB",
      "expectedSha256": "DF3F619804A92FDB4057192DC43DD748EA778ADC52BC498CE80524C014B81119",
      "compilerFunctions": [
        {
          "symbol": "func_000c1578",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row2024-terminal",
      "rowIndex": 2024,
      "romStart": 972072,
      "romEndExclusive": 972080,
      "edge": "terminal",
      "sourceSha256": "77BE4AE596E10E76A9BA1503D18D621EA814DD326082AAD1E3BFF7BDC88CA3AF",
      "expectedSha256": "AF5570F5A1810B7AF78CAF4BC70A660F0DF51E42BAF91D4DE5B2328DE0E83DFC",
      "compilerFunctions": [
        {
          "symbol": "func_000ed414",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row2396-terminal",
      "rowIndex": 2396,
      "romStart": 1215820,
      "romEndExclusive": 1215824,
      "edge": "terminal",
      "sourceSha256": "500D273D131853F14312533C074A779FE780DDE38A7C40C9FFA1E914E83C8589",
      "expectedSha256": "DF3F619804A92FDB4057192DC43DD748EA778ADC52BC498CE80524C014B81119",
      "compilerFunctions": [
        {
          "symbol": "func_00128D18",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row2501-terminal",
      "rowIndex": 2501,
      "romStart": 1285564,
      "romEndExclusive": 1285568,
      "edge": "terminal",
      "sourceSha256": "AF0E8879829CF66F1B0B775C7E5B3CCA18E0980A4F157D4048A8D5A1EAE98B00",
      "expectedSha256": "DF3F619804A92FDB4057192DC43DD748EA778ADC52BC498CE80524C014B81119",
      "compilerFunctions": [
        {
          "symbol": "func_00139D74",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row3046-terminal",
      "rowIndex": 3046,
      "romStart": 1646156,
      "romEndExclusive": 1646160,
      "edge": "terminal",
      "sourceSha256": "C694522B6FDC57154D56D8614AF46054CFB1E4E4528624D6CC47AFA3A197D252",
      "expectedSha256": "DF3F619804A92FDB4057192DC43DD748EA778ADC52BC498CE80524C014B81119",
      "compilerFunctions": [
        {
          "symbol": "func_00191DE8",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row3154-terminal",
      "rowIndex": 3154,
      "romStart": 1726956,
      "romEndExclusive": 1726960,
      "edge": "terminal",
      "sourceSha256": "1257AEDF4C1E2335C39F403DF9C45E7F3A35CD35F7696B496D4C174DC152ABAE",
      "expectedSha256": "DF3F619804A92FDB4057192DC43DD748EA778ADC52BC498CE80524C014B81119",
      "compilerFunctions": [
        {
          "symbol": "func_001A59D8",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row1257-terminal",
      "rowIndex": 1257,
      "romStart": 376924,
      "romEndExclusive": 376928,
      "edge": "terminal",
      "sourceSha256": "0CE00B1BB7B766CDC71B262A10996FACE30E391D07D303C883BA1EC1A39307B5",
      "expectedSha256": "DF3F619804A92FDB4057192DC43DD748EA778ADC52BC498CE80524C014B81119",
      "compilerFunctions": [
        {
          "symbol": "func_0005b864",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row4189-terminal",
      "rowIndex": 4189,
      "romStart": 2306564,
      "romEndExclusive": 2306576,
      "edge": "terminal",
      "sourceSha256": "CB41A1D4CDAA618F6021A8E98A917FA4C83CE87E055A179FBD085D47152E70F4",
      "expectedSha256": "15EC7BF0B50732B49F8228E07D24365338F9E3AB994B00AF08E5A3BFFE55FD8B",
      "compilerFunctions": [
        {
          "symbol": "func_002331AC",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row1821-terminal",
      "rowIndex": 1821,
      "romStart": 802628,
      "romEndExclusive": 802640,
      "edge": "terminal",
      "sourceSha256": "08B06F0AF36A78C9916CEC39736D44735B796FE1BE6F0AFCE5342F9AE835242F",
      "expectedSha256": "15EC7BF0B50732B49F8228E07D24365338F9E3AB994B00AF08E5A3BFFE55FD8B",
      "compilerFunctions": [
        {
          "symbol": "func_000c3dac",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row1309-terminal",
      "rowIndex": 1309,
      "romStart": 431272,
      "romEndExclusive": 431280,
      "edge": "terminal",
      "sourceSha256": "3135404B589371B666251461FCCD5BDB739069F16B5E28961364752B03248586",
      "expectedSha256": "AF5570F5A1810B7AF78CAF4BC70A660F0DF51E42BAF91D4DE5B2328DE0E83DFC",
      "compilerFunctions": [
        {
          "symbol": "func_0006947c",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row5397-terminal",
      "rowIndex": 5397,
      "romStart": 2765576,
      "romEndExclusive": 2765584,
      "edge": "terminal",
      "sourceSha256": "2FF1825A0CDA480FB29E248D3FD86DAC34DC96391BDE328E0CE1DF52C358CB90",
      "expectedSha256": "AF5570F5A1810B7AF78CAF4BC70A660F0DF51E42BAF91D4DE5B2328DE0E83DFC",
      "compilerFunctions": [
        {
          "symbol": "func_002a3198",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row1298-terminal",
      "rowIndex": 1298,
      "romStart": 426220,
      "romEndExclusive": 426224,
      "edge": "terminal",
      "sourceSha256": "492AAB81AF742555C20C3AFA9900BC5A4232BFCBEDFCDAC33890E3E1D390574F",
      "expectedSha256": "DF3F619804A92FDB4057192DC43DD748EA778ADC52BC498CE80524C014B81119",
      "compilerFunctions": [
        {
          "symbol": "func_00067fa8",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "structural-row35-terminal",
      "rowIndex": 35,
      "romStart": 19128,
      "romEndExclusive": 19144,
      "edge": "terminal",
      "retainedKind": "original-asm-tail",
      "sourceSha256": "C7934F8897549A5DDBBF619F5A7C459621B1E6AE68FC08E0758611393B866A28",
      "expectedSha256": "8DAF9A9E04A2C6264E1FFF9A632606F1734A02C648D3C1C0F529C2010D101330",
      "compilerFunctions": [
        {
          "symbol": "boot_bitstream_descriptor_encode",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "structural-row1877-terminal-zero",
      "rowIndex": 1877,
      "romStart": 852852,
      "romEndExclusive": 852864,
      "edge": "terminal",
      "sourceSha256": "5AAFC7450940AB2912AD0FDCB10375F809F17AFAE2F8AF19E4032DC52F98EEEF",
      "expectedSha256": "15EC7BF0B50732B49F8228E07D24365338F9E3AB994B00AF08E5A3BFFE55FD8B",
      "compilerFunctions": [
        {
          "symbol": "func_000d0150",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "structural-row1877-terminal",
      "rowIndex": 1877,
      "romStart": 852864,
      "romEndExclusive": 852872,
      "edge": "terminal",
      "retainedKind": "original-asm-tail",
      "sourceSha256": "5AAFC7450940AB2912AD0FDCB10375F809F17AFAE2F8AF19E4032DC52F98EEEF",
      "expectedSha256": "55980347C9B5112E3F0DF2675EB9B6CDAAB09D15E9B2FF7626321072EA751029",
      "compilerFunctions": [
        {
          "symbol": "func_000d0150",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "structural-row5557-terminal",
      "rowIndex": 5557,
      "romStart": 2831508,
      "romEndExclusive": 2831516,
      "edge": "terminal",
      "retainedKind": "original-asm-tail",
      "sourceSha256": "5F58A0B61F2F5E7784A14BA9D5F8440B3DD5B653C59FA5CB61E7D86EEA20FF65",
      "expectedSha256": "8EC747705EE05CF9289A5A00D0E6952E06361322797A85DE7F0BB6F3E28CAAB2",
      "compilerFunctions": [
        {
          "symbol": "func_002B3300",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row1810-terminal",
      "rowIndex": 1810,
      "romStart": 795432,
      "romEndExclusive": 795440,
      "edge": "terminal",
      "sourceSha256": "3B479491FC8D97FE32ABEE301B65BEA79EE3F6532D6F357F59FC3822022B3CB6",
      "expectedSha256": "AF5570F5A1810B7AF78CAF4BC70A660F0DF51E42BAF91D4DE5B2328DE0E83DFC",
      "compilerFunctions": [
        {
          "symbol": "func_000c1d68",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "func-0021d7cc-terminal-zero-tail",
      "rowIndex": 4052,
      "edge": "terminal",
      "romStart": 2217960,
      "romEndExclusive": 2217968,
      "sourceSha256": "4C6D354430797508665AF122224CF28AC7B0031520341E29BB14677771119EE9",
      "expectedSha256": "AF5570F5A1810B7AF78CAF4BC70A660F0DF51E42BAF91D4DE5B2328DE0E83DFC",
      "compilerFunctions": [
        {
          "symbol": "func_0021D7CC",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "func-00224d18-terminal-zero-tail",
      "rowIndex": 4097,
      "edge": "terminal",
      "romStart": 2248484,
      "romEndExclusive": 2248496,
      "sourceSha256": "91ED9F8BE64F2A82EF6171EB9239F5EBF30D336F86F5E7A69F9F7A01CD27996E",
      "expectedSha256": "15EC7BF0B50732B49F8228E07D24365338F9E3AB994B00AF08E5A3BFFE55FD8B",
      "compilerFunctions": [
        {
          "symbol": "func_00224D18",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "structural-row4251-terminal-zero-tail",
      "rowIndex": 4251,
      "edge": "terminal",
      "romStart": 2339344,
      "romEndExclusive": 2339360,
      "sourceSha256": "47A44193AF98B06DA100FC98AAA14B4EF7E81C4004A5594300C6DBDA283F3F45",
      "expectedSha256": "374708FFF7719DD5979EC875D56CD2286F6D3CF7EC317A3B25632AAB28EC37BB",
      "compilerFunctions": [
        {
          "symbol": "func_0023B048",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row0826-terminal",
      "rowIndex": 826,
      "edge": "terminal",
      "romStart": 270536,
      "romEndExclusive": 270544,
      "sourceSha256": "AB3B9F1F03DAD6E8EFF437FD9180B0633BA0824A3C3F553E7FFF2B7C16CD0FD7",
      "expectedSha256": "AF5570F5A1810B7AF78CAF4BC70A660F0DF51E42BAF91D4DE5B2328DE0E83DFC",
      "compilerFunctions": [
        {
          "symbol": "func_00042050",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row0839-terminal",
      "rowIndex": 839,
      "edge": "terminal",
      "romStart": 273452,
      "romEndExclusive": 273456,
      "sourceSha256": "A00BEE2781F47E20AD7114D2A422EE0B9EAD572E3C98A05A9E285CC1CC80967D",
      "expectedSha256": "DF3F619804A92FDB4057192DC43DD748EA778ADC52BC498CE80524C014B81119",
      "compilerFunctions": [
        {
          "symbol": "func_00042b2c",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row0843-terminal",
      "rowIndex": 843,
      "edge": "terminal",
      "romStart": 273544,
      "romEndExclusive": 273552,
      "sourceSha256": "39064A268961F49F7140C9BFEC022834267390CE8974BFAE80FCF7CA6CC9081B",
      "expectedSha256": "AF5570F5A1810B7AF78CAF4BC70A660F0DF51E42BAF91D4DE5B2328DE0E83DFC",
      "compilerFunctions": [
        {
          "symbol": "func_00042c5c",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row0950-terminal",
      "rowIndex": 950,
      "edge": "terminal",
      "romStart": 285864,
      "romEndExclusive": 285872,
      "sourceSha256": "BD84EA9C407879BE9E58B5C66ADCD852508F70C28D40E6E2EE01FF170179C2D1",
      "expectedSha256": "AF5570F5A1810B7AF78CAF4BC70A660F0DF51E42BAF91D4DE5B2328DE0E83DFC",
      "compilerFunctions": [
        {
          "symbol": "func_00045bec",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row1045-terminal",
      "rowIndex": 1045,
      "edge": "terminal",
      "romStart": 300300,
      "romEndExclusive": 300304,
      "sourceSha256": "D7972B67C97FA4CC41D2762380295BC67DC07257E37CE74C0AC662FD516F96F5",
      "expectedSha256": "DF3F619804A92FDB4057192DC43DD748EA778ADC52BC498CE80524C014B81119",
      "compilerFunctions": [
        {
          "symbol": "func_000493d4",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row1057-terminal",
      "rowIndex": 1057,
      "edge": "terminal",
      "romStart": 301084,
      "romEndExclusive": 301088,
      "sourceSha256": "EE9BFC65C9E7E02BC6EF844A7B6691B403FB7A4215FA8224AB5765E5EDF13A34",
      "expectedSha256": "DF3F619804A92FDB4057192DC43DD748EA778ADC52BC498CE80524C014B81119",
      "compilerFunctions": [
        {
          "symbol": "func_000497bc",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row1061-terminal",
      "rowIndex": 1061,
      "edge": "terminal",
      "romStart": 301612,
      "romEndExclusive": 301616,
      "sourceSha256": "AAE62CAEFF9DDCFA3F5FF827390C52CD65E7B17699428BB836EE4C340E2E73F8",
      "expectedSha256": "DF3F619804A92FDB4057192DC43DD748EA778ADC52BC498CE80524C014B81119",
      "compilerFunctions": [
        {
          "symbol": "func_000499cc",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row1193-terminal",
      "rowIndex": 1193,
      "edge": "terminal",
      "romStart": 332972,
      "romEndExclusive": 332976,
      "sourceSha256": "19D933924BD2ADA09D8F6D238D3D032D6EF436F964C1413853375D82BDCDB06F",
      "expectedSha256": "DF3F619804A92FDB4057192DC43DD748EA778ADC52BC498CE80524C014B81119",
      "compilerFunctions": [
        {
          "symbol": "func_0005148c",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row1251-terminal",
      "rowIndex": 1251,
      "edge": "terminal",
      "romStart": 371820,
      "romEndExclusive": 371824,
      "sourceSha256": "DAC4287B23165C9F381DC7D8C8E088F97BBF949F307CF43B0D02909BB1BA9D54",
      "expectedSha256": "DF3F619804A92FDB4057192DC43DD748EA778ADC52BC498CE80524C014B81119",
      "compilerFunctions": [
        {
          "symbol": "func_0005a0f4",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row1252-terminal",
      "rowIndex": 1252,
      "edge": "terminal",
      "romStart": 372708,
      "romEndExclusive": 372720,
      "sourceSha256": "56E98133975D24F083B64BD1E0B4F093A2FA707498BE516533F308D81DD37F7B",
      "expectedSha256": "15EC7BF0B50732B49F8228E07D24365338F9E3AB994B00AF08E5A3BFFE55FD8B",
      "compilerFunctions": [
        {
          "symbol": "func_0005ac70",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "registered-row2388-leading",
      "rowIndex": 2388,
      "romStart": 1212244,
      "romEndExclusive": 1212256,
      "edge": "leading",
      "sourceSha256": "AC85981D3A58ABDC8AAE02EB173CAFBE203C41829693A797E31920B4E227659C",
      "expectedSha256": "15EC7BF0B50732B49F8228E07D24365338F9E3AB994B00AF08E5A3BFFE55FD8B",
      "compilerFunctions": [
        {
          "symbol": "func_00127F60",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "registered-row2413-leading",
      "rowIndex": 2413,
      "romStart": 1224196,
      "romEndExclusive": 1224208,
      "edge": "leading",
      "sourceSha256": "41839B4D52DCADA62C6B0BF199AA6941F8BE3DE78035C1C561CE4144EC82FA64",
      "expectedSha256": "15EC7BF0B50732B49F8228E07D24365338F9E3AB994B00AF08E5A3BFFE55FD8B",
      "compilerFunctions": [
        {
          "symbol": "func_0012AE10",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row2467-terminal",
      "rowIndex": 2467,
      "edge": "terminal",
      "romStart": 1256740,
      "romEndExclusive": 1256752,
      "sourceSha256": "8B9960E7C7232126F83B4C7CA531C76C3DC244403047341554F87D90B6943266",
      "expectedSha256": "15EC7BF0B50732B49F8228E07D24365338F9E3AB994B00AF08E5A3BFFE55FD8B",
      "compilerFunctions": [
        {
          "symbol": "func_00132CBC",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row2224-terminal",
      "rowIndex": 2224,
      "edge": "terminal",
      "romStart": 1072148,
      "romEndExclusive": 1072160,
      "sourceSha256": "467438BE6655358B2B879CCF686DC92E3AB4A1CCBEF5027A6A89541C9DDF089F",
      "expectedSha256": "15EC7BF0B50732B49F8228E07D24365338F9E3AB994B00AF08E5A3BFFE55FD8B",
      "compilerFunctions": [
        {
          "symbol": "func_00105A6C",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row2482-terminal",
      "rowIndex": 2482,
      "edge": "terminal",
      "romStart": 1263656,
      "romEndExclusive": 1263664,
      "sourceSha256": "0DC80F9914E74E02C0FB5755C18E44C9CAC692DFEF950A48E6E11D98CE7B52D9",
      "expectedSha256": "AF5570F5A1810B7AF78CAF4BC70A660F0DF51E42BAF91D4DE5B2328DE0E83DFC",
      "compilerFunctions": [
        {
          "symbol": "func_001346F0",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row2291-terminal",
      "rowIndex": 2291,
      "edge": "terminal",
      "romStart": 1125368,
      "romEndExclusive": 1125376,
      "sourceSha256": "DBD412562F8B67363E09E482D673638980EB0938A053E3F304FC0FC6621C7B46",
      "expectedSha256": "AF5570F5A1810B7AF78CAF4BC70A660F0DF51E42BAF91D4DE5B2328DE0E83DFC",
      "compilerFunctions": [
        {
          "symbol": "func_00112650",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row2303-terminal",
      "rowIndex": 2303,
      "edge": "terminal",
      "romStart": 1143464,
      "romEndExclusive": 1143472,
      "sourceSha256": "2CD368FEC8B613DACBDCD888401F51F322EB22F6B82736A46DB28D0881F51356",
      "expectedSha256": "AF5570F5A1810B7AF78CAF4BC70A660F0DF51E42BAF91D4DE5B2328DE0E83DFC",
      "compilerFunctions": [
        {
          "symbol": "func_00115440",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row4265-terminal",
      "rowIndex": 4265,
      "edge": "terminal",
      "romStart": 2340472,
      "romEndExclusive": 2340480,
      "sourceSha256": "946CFD0D74E7DC6D1E247166375CFE1891D0AFAB278D00281F86FE0B1E335CE4",
      "expectedSha256": "AF5570F5A1810B7AF78CAF4BC70A660F0DF51E42BAF91D4DE5B2328DE0E83DFC",
      "compilerFunctions": [
        {
          "symbol": "func_0023B66C",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row3709-terminal",
      "rowIndex": 3709,
      "edge": "terminal",
      "romStart": 2067820,
      "romEndExclusive": 2067824,
      "sourceSha256": "4F8BBAE86E27853A08742B99CF9CDDAA1D23372FE531D01EC1190022973879AB",
      "expectedSha256": "DF3F619804A92FDB4057192DC43DD748EA778ADC52BC498CE80524C014B81119",
      "compilerFunctions": [
        {
          "symbol": "func_001F8BDC",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row1291-terminal",
      "rowIndex": 1291,
      "edge": "terminal",
      "romStart": 423268,
      "romEndExclusive": 423280,
      "sourceSha256": "1BC07D638C0BEDB9F6E8EB920BE589819EB3556E8D7A65C8C4F9400C98AB82AE",
      "expectedSha256": "15EC7BF0B50732B49F8228E07D24365338F9E3AB994B00AF08E5A3BFFE55FD8B",
      "compilerFunctions": [
        {
          "symbol": "func_00067320",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row1327-terminal",
      "rowIndex": 1327,
      "edge": "terminal",
      "romStart": 447432,
      "romEndExclusive": 447440,
      "sourceSha256": "28796BCFC2C6F71CA417E58119CAB15B0DF77E26C8FEAD9749BB29EC4497AA6E",
      "expectedSha256": "AF5570F5A1810B7AF78CAF4BC70A660F0DF51E42BAF91D4DE5B2328DE0E83DFC",
      "compilerFunctions": [
        {
          "symbol": "func_0006d2f8",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row1470-terminal",
      "rowIndex": 1470,
      "edge": "terminal",
      "romStart": 538116,
      "romEndExclusive": 538128,
      "sourceSha256": "9900CB73D170ECE7BEF5BA1F6C470D2BED0A80F460C83620350B1B8CF05FBECB",
      "expectedSha256": "15EC7BF0B50732B49F8228E07D24365338F9E3AB994B00AF08E5A3BFFE55FD8B",
      "compilerFunctions": [
        {
          "symbol": "func_000834f8",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row1449-terminal",
      "rowIndex": 1449,
      "edge": "terminal",
      "romStart": 517352,
      "romEndExclusive": 517360,
      "sourceSha256": "0F37E618247E6EF27736104EC700BE258334EBDFEAF0A8526B3D9EFF6DF8AFAA",
      "expectedSha256": "AF5570F5A1810B7AF78CAF4BC70A660F0DF51E42BAF91D4DE5B2328DE0E83DFC",
      "compilerFunctions": [
        {
          "symbol": "func_0007e2e4",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row1468-terminal",
      "rowIndex": 1468,
      "edge": "terminal",
      "romStart": 536696,
      "romEndExclusive": 536704,
      "sourceSha256": "12A8166CCEA477AABA28375DE90DE115D1177C6D7D326317DAE836CDEECD94FA",
      "expectedSha256": "AF5570F5A1810B7AF78CAF4BC70A660F0DF51E42BAF91D4DE5B2328DE0E83DFC",
      "compilerFunctions": [
        {
          "symbol": "func_00082924",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row5106-terminal",
      "rowIndex": 5106,
      "edge": "terminal",
      "romStart": 2637284,
      "romEndExclusive": 2637296,
      "sourceSha256": "72AD78BA43DDABC5C7C291688D01A368308B3EBC73D892925F040DF812A77CFF",
      "expectedSha256": "15EC7BF0B50732B49F8228E07D24365338F9E3AB994B00AF08E5A3BFFE55FD8B",
      "compilerFunctions": [
        {
          "symbol": "func_00283D94",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row5078-terminal",
      "rowIndex": 5078,
      "edge": "terminal",
      "romStart": 2633684,
      "romEndExclusive": 2633696,
      "sourceSha256": "B2B9ED5CC18391562AE2E72C250DEB24F275ADF54676A365305E8C08296F6C72",
      "expectedSha256": "15EC7BF0B50732B49F8228E07D24365338F9E3AB994B00AF08E5A3BFFE55FD8B",
      "compilerFunctions": [
        {
          "symbol": "func_00282F58",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row2121-terminal",
      "rowIndex": 2121,
      "edge": "terminal",
      "romStart": 1025484,
      "romEndExclusive": 1025488,
      "sourceSha256": "CC77C33B101A599326B6107BC19E64768FB3AC05E21B175FE51CD381D023F493",
      "expectedSha256": "DF3F619804A92FDB4057192DC43DD748EA778ADC52BC498CE80524C014B81119",
      "compilerFunctions": [
        {
          "symbol": "func_000fa56c",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row5506-terminal",
      "rowIndex": 5506,
      "romStart": 2808436,
      "romEndExclusive": 2808448,
      "edge": "terminal",
      "sourceSha256": "9AA74381ACA7A98095C9574DCB223FD303D36FE28E5B44CAC7A6148E3F30B995",
      "expectedSha256": "15EC7BF0B50732B49F8228E07D24365338F9E3AB994B00AF08E5A3BFFE55FD8B",
      "compilerFunctions": [
        {
          "symbol": "func_002ADA48",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row1961-terminal",
      "rowIndex": 1961,
      "romStart": 936916,
      "romEndExclusive": 936928,
      "edge": "terminal",
      "sourceSha256": "F43868357FA7D06C9149B8FC091B860552E04DE4F94526330F05FBC4C05F41AD",
      "expectedSha256": "15EC7BF0B50732B49F8228E07D24365338F9E3AB994B00AF08E5A3BFFE55FD8B",
      "compilerFunctions": [
        {
          "symbol": "func_000e495c",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "registered-row0805-leading",
      "rowIndex": 805,
      "romStart": 261736,
      "romEndExclusive": 261744,
      "edge": "leading",
      "sourceSha256": "858FCD008E7BE0D97605C749960CD18DE9E46B1E7A0D87055C43ECE1BEFD764D",
      "expectedSha256": "AF5570F5A1810B7AF78CAF4BC70A660F0DF51E42BAF91D4DE5B2328DE0E83DFC",
      "compilerFunctions": [
        {
          "symbol": "func_0003fe70",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "registered-row1973-leading",
      "rowIndex": 1973,
      "romStart": 940380,
      "romEndExclusive": 940384,
      "edge": "leading",
      "sourceSha256": "B32A16CD1DCE5A3432E9570CF043050F1F998EB05C243905FF183DC1BF29F64C",
      "expectedSha256": "DF3F619804A92FDB4057192DC43DD748EA778ADC52BC498CE80524C014B81119",
      "compilerFunctions": [
        {
          "symbol": "func_000E5960",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "registered-row2948-leading",
      "rowIndex": 2948,
      "romStart": 1540796,
      "romEndExclusive": 1540800,
      "edge": "leading",
      "sourceSha256": "7A1D03E0C5B302034416334CC2E66828FE5F756C2EEC90F6EB5D1B7E5C4D1C52",
      "expectedSha256": "DF3F619804A92FDB4057192DC43DD748EA778ADC52BC498CE80524C014B81119",
      "compilerFunctions": [
        {
          "symbol": "func_001782C0",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "registered-row2950-leading",
      "rowIndex": 2950,
      "romStart": 1541188,
      "romEndExclusive": 1541200,
      "edge": "leading",
      "sourceSha256": "4CE062927560C184905363FBDF0873C3B99B60549B81B015073C0561FF212BCC",
      "expectedSha256": "15EC7BF0B50732B49F8228E07D24365338F9E3AB994B00AF08E5A3BFFE55FD8B",
      "compilerFunctions": [
        {
          "symbol": "func_00178450",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row2978-terminal",
      "rowIndex": 2978,
      "romStart": 1578260,
      "romEndExclusive": 1578272,
      "edge": "terminal",
      "sourceSha256": "853C85E9B9EB42D35B607E6A60D42BB96D57DAFB8AB81C55D6B0032B53EE052F",
      "expectedSha256": "15EC7BF0B50732B49F8228E07D24365338F9E3AB994B00AF08E5A3BFFE55FD8B",
      "compilerFunctions": [
        {
          "symbol": "func_00181454",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row3041-terminal",
      "rowIndex": 3041,
      "romStart": 1643716,
      "romEndExclusive": 1643728,
      "edge": "terminal",
      "sourceSha256": "B5F45A9B25AD0A12219A1F4ADFA11C64DF7C10EF25A34D60F3017876D9A668CD",
      "expectedSha256": "15EC7BF0B50732B49F8228E07D24365338F9E3AB994B00AF08E5A3BFFE55FD8B",
      "compilerFunctions": [
        {
          "symbol": "func_001911E8",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row4378-terminal",
      "rowIndex": 4378,
      "romStart": 2392260,
      "romEndExclusive": 2392272,
      "edge": "terminal",
      "sourceSha256": "CF3F479160DC0D74BACD51CB0338A34F62D86D013A16A4878B8C9493830C932D",
      "expectedSha256": "15EC7BF0B50732B49F8228E07D24365338F9E3AB994B00AF08E5A3BFFE55FD8B",
      "compilerFunctions": [
        {
          "symbol": "func_00248088",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "registered-row3144-leading",
      "rowIndex": 3144,
      "romStart": 1720932,
      "romEndExclusive": 1720944,
      "edge": "leading",
      "sourceSha256": "134842721BD7E4286EE744AA310EB62998A702FAF219C14AFA9B246C8F5E30AF",
      "expectedSha256": "15EC7BF0B50732B49F8228E07D24365338F9E3AB994B00AF08E5A3BFFE55FD8B",
      "compilerFunctions": [
        {
          "symbol": "func_001A4270",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row2687-terminal",
      "rowIndex": 2687,
      "romStart": 1354564,
      "romEndExclusive": 1354576,
      "edge": "terminal",
      "sourceSha256": "9D3BF970B7B5844E1B4CA646647DBDCD7C6F9B3DBDFAEC52A12B097EA8F83BC5",
      "expectedSha256": "15EC7BF0B50732B49F8228E07D24365338F9E3AB994B00AF08E5A3BFFE55FD8B",
      "compilerFunctions": [
        {
          "symbol": "func_0014AA6C",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row5550-terminal",
      "rowIndex": 5550,
      "romStart": 2826600,
      "romEndExclusive": 2826612,
      "edge": "terminal",
      "sourceSha256": "8CAE411C577850A0E48A8054E2EE0BDBD707A4F2D1E695404FD73E7E70D9C874",
      "expectedSha256": "15EC7BF0B50732B49F8228E07D24365338F9E3AB994B00AF08E5A3BFFE55FD8B",
      "compilerFunctions": [
        {
          "symbol": "func_002B2118",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row5579-terminal",
      "rowIndex": 5579,
      "romStart": 2839080,
      "romEndExclusive": 2839088,
      "edge": "terminal",
      "sourceSha256": "C6070DFE3A9B07FEE8B4E10F3847B124268A0C9318CFA7D4E1E00962063B3A51",
      "expectedSha256": "AF5570F5A1810B7AF78CAF4BC70A660F0DF51E42BAF91D4DE5B2328DE0E83DFC",
      "compilerFunctions": [
        {
          "symbol": "func_002B506C",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row5601-terminal",
      "rowIndex": 5601,
      "romStart": 2846516,
      "romEndExclusive": 2846528,
      "edge": "terminal",
      "sourceSha256": "3FBEE935870E7E876D20CBE70E0EB364FDAE519DC0E9ED250DC1599821670A71",
      "expectedSha256": "15EC7BF0B50732B49F8228E07D24365338F9E3AB994B00AF08E5A3BFFE55FD8B",
      "compilerFunctions": [
        {
          "symbol": "func_002B6EDC",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "registered-row3236-leading",
      "rowIndex": 3236,
      "romStart": 1799724,
      "romEndExclusive": 1799728,
      "edge": "leading",
      "sourceSha256": "0A5C3675EE3F536B71F29A4A59B861291F3965BFD9E00BDAD0025A9B65389A9B",
      "expectedSha256": "DF3F619804A92FDB4057192DC43DD748EA778ADC52BC498CE80524C014B81119",
      "compilerFunctions": [
        {
          "symbol": "func_001B7630",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "structural-row2025-terminal",
      "rowIndex": 2025,
      "romStart": 974928,
      "romEndExclusive": 974936,
      "edge": "terminal",
      "retainedKind": "original-asm-tail",
      "sourceSha256": "D89DB422D4FA847C6BC79F223BC71F54062985BF93FA11219433D2CC371A41BC",
      "expectedSha256": "E15BD27798D70679BEC83240C318E87F536A16C05C6124A94806248F7E05DCFF",
      "compilerFunctions": [
        {
          "symbol": "func_000ED530",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row5325-terminal",
      "rowIndex": 5325,
      "romStart": 2738504,
      "romEndExclusive": 2738512,
      "edge": "terminal",
      "sourceSha256": "9119FC08B3380E64BF2AC97459944C9EEFE18DEDCB7688FD185D4A191107D4C3",
      "expectedSha256": "AF5570F5A1810B7AF78CAF4BC70A660F0DF51E42BAF91D4DE5B2328DE0E83DFC",
      "compilerFunctions": [
        {
          "symbol": "func_0029C92C",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row5381-terminal",
      "rowIndex": 5381,
      "romStart": 2761180,
      "romEndExclusive": 2761184,
      "edge": "terminal",
      "sourceSha256": "CB490CE76A5FFDA4677D5F7C9F61853DBB1B627AEAB7FCE2E291492715CFAF16",
      "expectedSha256": "DF3F619804A92FDB4057192DC43DD748EA778ADC52BC498CE80524C014B81119",
      "compilerFunctions": [
        {
          "symbol": "func_002A1EC4",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row5407-terminal",
      "rowIndex": 5407,
      "romStart": 2768664,
      "romEndExclusive": 2768672,
      "edge": "terminal",
      "sourceSha256": "B3CC94515F12D3435A149B31B53F4D8D3C51A11A42AABE669E446D453E0692C1",
      "expectedSha256": "AF5570F5A1810B7AF78CAF4BC70A660F0DF51E42BAF91D4DE5B2328DE0E83DFC",
      "compilerFunctions": [
        {
          "symbol": "func_002a3efc",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row5441-terminal",
      "rowIndex": 5441,
      "romStart": 2784604,
      "romEndExclusive": 2784608,
      "edge": "terminal",
      "sourceSha256": "EE4B6F3A960D686F909FDEB0213E58DABC5FC8FF896B8D574BBBBE1C4A81DA72",
      "expectedSha256": "DF3F619804A92FDB4057192DC43DD748EA778ADC52BC498CE80524C014B81119",
      "compilerFunctions": [
        {
          "symbol": "func_002A7C4C",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row5443-terminal",
      "rowIndex": 5443,
      "romStart": 2785356,
      "romEndExclusive": 2785360,
      "edge": "terminal",
      "sourceSha256": "D98A2FEC1AFF18B8DDF7AAD27C935022E21A6B84F90428F8FFCDF69E75D95BF8",
      "expectedSha256": "DF3F619804A92FDB4057192DC43DD748EA778ADC52BC498CE80524C014B81119",
      "compilerFunctions": [
        {
          "symbol": "func_002A7F3C",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row2779-terminal",
      "rowIndex": 2779,
      "romStart": 1433356,
      "romEndExclusive": 1433360,
      "edge": "terminal",
      "sourceSha256": "6BAD32985309813FCA08EC56518941F74970303E308FB2742100065C713955FE",
      "expectedSha256": "DF3F619804A92FDB4057192DC43DD748EA778ADC52BC498CE80524C014B81119",
      "compilerFunctions": [
        {
          "symbol": "func_0015D964",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "registered-row2781-leading",
      "rowIndex": 2781,
      "romStart": 1433448,
      "romEndExclusive": 1433456,
      "edge": "leading",
      "sourceSha256": "9845805B76CF284F40ECB65B7A11CF77BD564515933C212A3BDEBF4B3EA0DE58",
      "expectedSha256": "AF5570F5A1810B7AF78CAF4BC70A660F0DF51E42BAF91D4DE5B2328DE0E83DFC",
      "compilerFunctions": [
        {
          "symbol": "func_0015DF70",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "registered-row2890-leading",
      "rowIndex": 2890,
      "romStart": 1502364,
      "romEndExclusive": 1502368,
      "edge": "leading",
      "sourceSha256": "57C959001CEC5F9EE13E8FA5E7271351F65E8EC6A05F9C92EC1E904FE83F4FE6",
      "expectedSha256": "DF3F619804A92FDB4057192DC43DD748EA778ADC52BC498CE80524C014B81119",
      "compilerFunctions": [
        {
          "symbol": "func_0016ECA0",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "registered-row2891-leading",
      "rowIndex": 2891,
      "romStart": 1505676,
      "romEndExclusive": 1505680,
      "edge": "leading",
      "sourceSha256": "0D84292394BA1D233FA288494454B7A318D5FCBBD3ECF662C148EB21B40322E2",
      "expectedSha256": "DF3F619804A92FDB4057192DC43DD748EA778ADC52BC498CE80524C014B81119",
      "compilerFunctions": [
        {
          "symbol": "func_0016F990",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row3019-terminal",
      "rowIndex": 3019,
      "romStart": 1622744,
      "romEndExclusive": 1622752,
      "edge": "terminal",
      "sourceSha256": "AD325A3DFCCFC2D037AB4EDA24A636BE87B7048915E81956B15949FE4160DDF3",
      "expectedSha256": "AF5570F5A1810B7AF78CAF4BC70A660F0DF51E42BAF91D4DE5B2328DE0E83DFC",
      "compilerFunctions": [
        {
          "symbol": "func_0018BAB4",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row5432-terminal",
      "rowIndex": 5432,
      "romStart": 2781188,
      "romEndExclusive": 2781200,
      "edge": "terminal",
      "sourceSha256": "887377555ACAF8BC31EE3B677C9BD7467D0AAC55348B8A323B049C5EB9A169DA",
      "expectedSha256": "15EC7BF0B50732B49F8228E07D24365338F9E3AB994B00AF08E5A3BFFE55FD8B",
      "compilerFunctions": [
        {
          "symbol": "func_002A6E50",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row76-terminal",
      "rowIndex": 76,
      "romStart": 34548,
      "romEndExclusive": 34560,
      "edge": "terminal",
      "sourceSha256": "23CD9C8934A277AD77CDE6E92E688D963346A4B4B48122328D8A5455CA18996A",
      "expectedSha256": "15EC7BF0B50732B49F8228E07D24365338F9E3AB994B00AF08E5A3BFFE55FD8B",
      "compilerFunctions": [
        {
          "symbol": "boot_state_slot_render_noop_tail",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row142-terminal",
      "rowIndex": 142,
      "romStart": 64628,
      "romEndExclusive": 64640,
      "edge": "terminal",
      "sourceSha256": "8EC336BB45D0BDB24373A24395FFBDCB55355C8614F01312880096038D7288A1",
      "expectedSha256": "15EC7BF0B50732B49F8228E07D24365338F9E3AB994B00AF08E5A3BFFE55FD8B",
      "compilerFunctions": [
        {
          "symbol": "ui_set_scroll_window",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        },
        {
          "symbol": "func_0000FC44",
          "binding": "LOCAL",
          "entryEvidence": "fixed-address-call"
        }
      ]
    },
    {
      "id": "registered-row145-leading",
      "rowIndex": 145,
      "romStart": 64952,
      "romEndExclusive": 64960,
      "edge": "leading",
      "sourceSha256": "F9AB6239D048BE1958EED7F87D5ED7B0FDBF0E1A4D3CAF3B77BEBB32216263EE",
      "expectedSha256": "AF5570F5A1810B7AF78CAF4BC70A660F0DF51E42BAF91D4DE5B2328DE0E83DFC",
      "compilerFunctions": [
        {
          "symbol": "func_0000FDC0",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row146-terminal",
      "rowIndex": 146,
      "romStart": 65284,
      "romEndExclusive": 65296,
      "edge": "terminal",
      "sourceSha256": "346E79DD3073463DC473841E8CBBB252CAC78F6666C35EB4D29CEB253CF96EA4",
      "expectedSha256": "15EC7BF0B50732B49F8228E07D24365338F9E3AB994B00AF08E5A3BFFE55FD8B",
      "compilerFunctions": [
        {
          "symbol": "fade_channel_init_3ch",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row149-terminal",
      "rowIndex": 149,
      "romStart": 65932,
      "romEndExclusive": 65936,
      "edge": "terminal",
      "sourceSha256": "5FFA1504D65513698694459276DE42206C447D3C770BE6B4DD6546FBAFEA6107",
      "expectedSha256": "DF3F619804A92FDB4057192DC43DD748EA778ADC52BC498CE80524C014B81119",
      "compilerFunctions": [
        {
          "symbol": "rand_float_unit",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row150-terminal",
      "rowIndex": 150,
      "romStart": 66116,
      "romEndExclusive": 66128,
      "edge": "terminal",
      "sourceSha256": "B50EAFFCF86C688AAD19226368119CCE657A02598874F723A7F9D99D86F18281",
      "expectedSha256": "15EC7BF0B50732B49F8228E07D24365338F9E3AB994B00AF08E5A3BFFE55FD8B",
      "compilerFunctions": [
        {
          "symbol": "rand_gaussian_cached",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row173-terminal",
      "rowIndex": 173,
      "romStart": 68968,
      "romEndExclusive": 68976,
      "edge": "terminal",
      "sourceSha256": "D111C4E3D5E81595D29DD11CD517861AD0927F070BEF997008F50194E686A733",
      "expectedSha256": "AF5570F5A1810B7AF78CAF4BC70A660F0DF51E42BAF91D4DE5B2328DE0E83DFC",
      "compilerFunctions": [
        {
          "symbol": "rand_unit_double",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "registered-row179-leading",
      "rowIndex": 179,
      "romStart": 69992,
      "romEndExclusive": 70000,
      "edge": "leading",
      "sourceSha256": "D966ED934C29FD9F865A61F3E413CC301F048AA5FF76476E1E1A1041156CF402",
      "expectedSha256": "AF5570F5A1810B7AF78CAF4BC70A660F0DF51E42BAF91D4DE5B2328DE0E83DFC",
      "compilerFunctions": [
        {
          "symbol": "func_00011170",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row183-terminal",
      "rowIndex": 183,
      "romStart": 70712,
      "romEndExclusive": 70720,
      "edge": "terminal",
      "sourceSha256": "61D5835067347E1608ED7FF6696985A0A816E8D4C235D34A8BBD913A3F748389",
      "expectedSha256": "AF5570F5A1810B7AF78CAF4BC70A660F0DF51E42BAF91D4DE5B2328DE0E83DFC",
      "compilerFunctions": [
        {
          "symbol": "func_00011378",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row184-terminal",
      "rowIndex": 184,
      "romStart": 70776,
      "romEndExclusive": 70784,
      "edge": "terminal",
      "sourceSha256": "59770FDF0CD896F9FEDD31FCFF2F074F3F4C8C6E1F36AC5FA7374FF2EFE61D75",
      "expectedSha256": "AF5570F5A1810B7AF78CAF4BC70A660F0DF51E42BAF91D4DE5B2328DE0E83DFC",
      "compilerFunctions": [
        {
          "symbol": "func_00011440",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row185-terminal",
      "rowIndex": 185,
      "romStart": 70892,
      "romEndExclusive": 70896,
      "edge": "terminal",
      "sourceSha256": "4141B8399F310C42021DF56F414E8C77682FA6D042387F048DB5BD1186C3AB74",
      "expectedSha256": "DF3F619804A92FDB4057192DC43DD748EA778ADC52BC498CE80524C014B81119",
      "compilerFunctions": [
        {
          "symbol": "func_00011480",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row305-terminal",
      "rowIndex": 305,
      "romStart": 88600,
      "romEndExclusive": 88608,
      "edge": "terminal",
      "sourceSha256": "37F1E32FDC305D543C3B4FD0B3D0CA1CBDE16931562250AF875E4DBF450B1B91",
      "expectedSha256": "AF5570F5A1810B7AF78CAF4BC70A660F0DF51E42BAF91D4DE5B2328DE0E83DFC",
      "compilerFunctions": [
        {
          "symbol": "func_0001587c",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row311-terminal",
      "rowIndex": 311,
      "romStart": 89732,
      "romEndExclusive": 89744,
      "edge": "terminal",
      "sourceSha256": "2E073F80B47BD6591F7B38DA4FD39F53D09B951E3D187EB572CAE07585C5A318",
      "expectedSha256": "15EC7BF0B50732B49F8228E07D24365338F9E3AB994B00AF08E5A3BFFE55FD8B",
      "compilerFunctions": [
        {
          "symbol": "func_00015d08",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row327-terminal",
      "rowIndex": 327,
      "romStart": 94340,
      "romEndExclusive": 94352,
      "edge": "terminal",
      "sourceSha256": "8521AC345247E5738775EF4FF09D66A9B4806B6CB1BEF4A5AE5AEB0E165DCB37",
      "expectedSha256": "15EC7BF0B50732B49F8228E07D24365338F9E3AB994B00AF08E5A3BFFE55FD8B",
      "compilerFunctions": [
        {
          "symbol": "func_0001703c",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row332-terminal",
      "rowIndex": 332,
      "romStart": 96652,
      "romEndExclusive": 96656,
      "edge": "terminal",
      "sourceSha256": "1778B2A713F9C7EC2BDDC902A20C7FD6602CE6D92C06434B0D39C5E6E2642042",
      "expectedSha256": "DF3F619804A92FDB4057192DC43DD748EA778ADC52BC498CE80524C014B81119",
      "compilerFunctions": [
        {
          "symbol": "func_0001796c",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row343-terminal",
      "rowIndex": 343,
      "romStart": 99880,
      "romEndExclusive": 99888,
      "edge": "terminal",
      "sourceSha256": "148BBE34969ED78F3D36A978BA0DB6D65464F7C4A1724CF082D7D3A94D1546BC",
      "expectedSha256": "AF5570F5A1810B7AF78CAF4BC70A660F0DF51E42BAF91D4DE5B2328DE0E83DFC",
      "compilerFunctions": [
        {
          "symbol": "func_00018568",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row358-terminal",
      "rowIndex": 358,
      "romStart": 102184,
      "romEndExclusive": 102192,
      "edge": "terminal",
      "sourceSha256": "6A16E67A5544915A48C922DFE49F5266FF3F9D7865AD32B13A308FF25EA86585",
      "expectedSha256": "AF5570F5A1810B7AF78CAF4BC70A660F0DF51E42BAF91D4DE5B2328DE0E83DFC",
      "compilerFunctions": [
        {
          "symbol": "func_00018ed4",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row385-terminal",
      "rowIndex": 385,
      "romStart": 106564,
      "romEndExclusive": 106576,
      "edge": "terminal",
      "sourceSha256": "D58DC9091FDC2B51183C2241495CBE6635718E17A1706CBDA8493EF7C72E1B01",
      "expectedSha256": "15EC7BF0B50732B49F8228E07D24365338F9E3AB994B00AF08E5A3BFFE55FD8B",
      "compilerFunctions": [
        {
          "symbol": "func_00019fe4",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row405-terminal",
      "rowIndex": 405,
      "romStart": 108948,
      "romEndExclusive": 108960,
      "edge": "terminal",
      "sourceSha256": "7DFE90DA302B1FA6ADD303AEA134ABFFDCA9EE1EB8990A697E3332BBC4DCBDC0",
      "expectedSha256": "15EC7BF0B50732B49F8228E07D24365338F9E3AB994B00AF08E5A3BFFE55FD8B",
      "compilerFunctions": [
        {
          "symbol": "func_0001a928",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row420-terminal",
      "rowIndex": 420,
      "romStart": 109832,
      "romEndExclusive": 109840,
      "edge": "terminal",
      "sourceSha256": "F399C3E5530144910D2B93BD22E6D9D30D65D12B03CB95FF1136F878C8C895F6",
      "expectedSha256": "AF5570F5A1810B7AF78CAF4BC70A660F0DF51E42BAF91D4DE5B2328DE0E83DFC",
      "compilerFunctions": [
        {
          "symbol": "func_0001ace8",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row426-terminal",
      "rowIndex": 426,
      "romStart": 110936,
      "romEndExclusive": 110944,
      "edge": "terminal",
      "sourceSha256": "3C4EDC000C55C7B2B9C2B28D57DC515CF47C73E5C5D6C502C0292719B42BC3B0",
      "expectedSha256": "AF5570F5A1810B7AF78CAF4BC70A660F0DF51E42BAF91D4DE5B2328DE0E83DFC",
      "compilerFunctions": [
        {
          "symbol": "func_0001b0a0",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "registered-row1608-leading",
      "rowIndex": 1608,
      "romStart": 713368,
      "romEndExclusive": 713376,
      "edge": "leading",
      "sourceSha256": "D6F4123C728FF19F8FD937F4E855887B7F068F57C4FAF1BBF7A56ACCB54808C5",
      "expectedSha256": "AF5570F5A1810B7AF78CAF4BC70A660F0DF51E42BAF91D4DE5B2328DE0E83DFC",
      "compilerFunctions": [
        {
          "symbol": "func_000AE2A0",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row1644-terminal",
      "rowIndex": 1644,
      "romStart": 739564,
      "romEndExclusive": 739568,
      "edge": "terminal",
      "sourceSha256": "35C3A72B76864B1FCBF51764E92B7CF0B7926B7A21249296A18327BFE6BFF840",
      "expectedSha256": "DF3F619804A92FDB4057192DC43DD748EA778ADC52BC498CE80524C014B81119",
      "compilerFunctions": [
        {
          "symbol": "func_000b47fc",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row1871-terminal",
      "rowIndex": 1871,
      "romStart": 836692,
      "romEndExclusive": 836704,
      "edge": "terminal",
      "sourceSha256": "620FBC489CAEB5A64A784C2503D5045A7C2F2DA2569665392A3AD085FF37B2EB",
      "expectedSha256": "15EC7BF0B50732B49F8228E07D24365338F9E3AB994B00AF08E5A3BFFE55FD8B",
      "compilerFunctions": [
        {
          "symbol": "func_000cc2ac",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row3559-terminal",
      "rowIndex": 3559,
      "romStart": 1979444,
      "romEndExclusive": 1979456,
      "edge": "terminal",
      "sourceSha256": "764BBD59E9BA09688559867C31365F231D48BBC5D5C5FAC4DEEDBB7C98A5E473",
      "expectedSha256": "15EC7BF0B50732B49F8228E07D24365338F9E3AB994B00AF08E5A3BFFE55FD8B",
      "compilerFunctions": [
        {
          "symbol": "func_001E32E0",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row3590-terminal",
      "rowIndex": 3590,
      "romStart": 2006524,
      "romEndExclusive": 2006528,
      "edge": "terminal",
      "sourceSha256": "4E0AD73DB455A6055A3E1ABD2685A4ABCD9423064E12EDE0979B74521C176506",
      "expectedSha256": "DF3F619804A92FDB4057192DC43DD748EA778ADC52BC498CE80524C014B81119",
      "compilerFunctions": [
        {
          "symbol": "func_001E9D84",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row3616-terminal",
      "rowIndex": 3616,
      "romStart": 2019780,
      "romEndExclusive": 2019792,
      "edge": "terminal",
      "sourceSha256": "CDFBC40532728C679512258D499625557C40D38ABD0BAF8F967A3133306C7A8B",
      "expectedSha256": "15EC7BF0B50732B49F8228E07D24365338F9E3AB994B00AF08E5A3BFFE55FD8B",
      "compilerFunctions": [
        {
          "symbol": "func_001ED108",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row172-terminal",
      "rowIndex": 172,
      "romStart": 68836,
      "romEndExclusive": 68848,
      "edge": "terminal",
      "sourceSha256": "0C84FFB9484DF2087ADA02597744907FCB8DEC7BB13AE7DE33FE58FFFCB2316D",
      "expectedSha256": "15EC7BF0B50732B49F8228E07D24365338F9E3AB994B00AF08E5A3BFFE55FD8B",
      "compilerFunctions": [
        {
          "symbol": "parse_decimal_inline",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row422-terminal",
      "rowIndex": 422,
      "romStart": 110540,
      "romEndExclusive": 110544,
      "edge": "terminal",
      "sourceSha256": "D4EB8440711C43B6E5B4638B60AD0CDE6AED96D49ABBD8626DFC27C29B7B25FD",
      "expectedSha256": "DF3F619804A92FDB4057192DC43DD748EA778ADC52BC498CE80524C014B81119",
      "compilerFunctions": [
        {
          "symbol": "decode_glyph_to_ascii",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "registered-row1695-leading",
      "rowIndex": 1695,
      "romStart": 757208,
      "romEndExclusive": 757216,
      "edge": "leading",
      "sourceSha256": "FC4CF261ECF6BFD628101970082C9E49797434304FA94F14E1DD7A60A36C6EC3",
      "expectedSha256": "AF5570F5A1810B7AF78CAF4BC70A660F0DF51E42BAF91D4DE5B2328DE0E83DFC",
      "compilerFunctions": [
        {
          "symbol": "func_000B8DE0",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row1835-terminal",
      "rowIndex": 1835,
      "romStart": 808116,
      "romEndExclusive": 808128,
      "edge": "terminal",
      "sourceSha256": "9E38B6C115075E21E1065EC0BDAB697B801DA3CD647874914506F5FD0AD31425",
      "expectedSha256": "15EC7BF0B50732B49F8228E07D24365338F9E3AB994B00AF08E5A3BFFE55FD8B",
      "compilerFunctions": [
        {
          "symbol": "func_000c53a8",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row175-terminal",
      "rowIndex": 175,
      "romStart": 69228,
      "romEndExclusive": 69232,
      "edge": "terminal",
      "sourceSha256": "4973CB0FCBEFE5DAB530F2035F850DAA2EDF87D434E5D586C29616DB0249C748",
      "expectedSha256": "DF3F619804A92FDB4057192DC43DD748EA778ADC52BC498CE80524C014B81119",
      "compilerFunctions": [
        {
          "symbol": "memcpy_aligned",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row1848-terminal",
      "rowIndex": 1848,
      "romStart": 818424,
      "romEndExclusive": 818432,
      "edge": "terminal",
      "sourceSha256": "160B12B02F998715082DDC4776BE85DB7EDE5A0450927E9C3D6B8FC8A7FCB46F",
      "expectedSha256": "AF5570F5A1810B7AF78CAF4BC70A660F0DF51E42BAF91D4DE5B2328DE0E83DFC",
      "compilerFunctions": [
        {
          "symbol": "func_000c71e0",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row1883-terminal",
      "rowIndex": 1883,
      "romStart": 860604,
      "romEndExclusive": 860608,
      "edge": "terminal",
      "sourceSha256": "D3673C4C6EB86A3592425116052A4B08A53A018D8A12352B5D265178F41276AD",
      "expectedSha256": "DF3F619804A92FDB4057192DC43DD748EA778ADC52BC498CE80524C014B81119",
      "compilerFunctions": [
        {
          "symbol": "func_000d16d0",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "routine-row1847-terminal",
      "rowIndex": 1847,
      "romStart": 815572,
      "romEndExclusive": 815584,
      "edge": "terminal",
      "sourceSha256": "0D0710B28ABD8A4DD4BDBF35DB39D610B3E1E8CD748608B1A3DBDAC2500D10F0",
      "expectedSha256": "15EC7BF0B50732B49F8228E07D24365338F9E3AB994B00AF08E5A3BFFE55FD8B",
      "compilerFunctions": [
        {
          "symbol": "func_000c6fe8",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "structural-row1713-leading",
      "rowIndex": 1713,
      "romStart": 762548,
      "romEndExclusive": 762560,
      "edge": "leading",
      "sourceSha256": "A597B8BC7E0710156E48CFB908798434595F1A32F89B12890BB1C5225EDF8858",
      "expectedSha256": "15EC7BF0B50732B49F8228E07D24365338F9E3AB994B00AF08E5A3BFFE55FD8B",
      "compilerFunctions": [
        {
          "symbol": "func_000BA2C0",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "structural-row1878-terminal",
      "rowIndex": 1878,
      "romStart": 854916,
      "romEndExclusive": 854924,
      "edge": "terminal",
      "retainedKind": "original-asm-tail",
      "sourceSha256": "B39A8EE45B074B3EB35ADE2D8B18B77ADF431408CD88387CBE4890231D291B26",
      "expectedSha256": "0DC4825D2B5C6B4BD2601787A29C30F58C0CE1497638AF67791E192B8871F036",
      "compilerFunctions": [
        {
          "symbol": "func_000D0380",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "structural-row5036-leading",
      "rowIndex": 5036,
      "romStart": 2622676,
      "romEndExclusive": 2622688,
      "edge": "leading",
      "sourceSha256": "C0241B2816C3821ED9ACEDD99B5D2D4B4154FFE8EF38D090278E34A54CF6B2CD",
      "expectedSha256": "15EC7BF0B50732B49F8228E07D24365338F9E3AB994B00AF08E5A3BFFE55FD8B",
      "compilerFunctions": [
        {
          "symbol": "func_002804E0",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "structural-row5036-terminal",
      "rowIndex": 5036,
      "romStart": 2623224,
      "romEndExclusive": 2623232,
      "edge": "terminal",
      "retainedKind": "original-asm-tail",
      "sourceSha256": "C0241B2816C3821ED9ACEDD99B5D2D4B4154FFE8EF38D090278E34A54CF6B2CD",
      "expectedSha256": "B5A9B60409094FD5C07181A06667755211DC130903D8264A4BB976EFF3D75E58",
      "compilerFunctions": [
        {
          "symbol": "func_002804E0",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    },
    {
      "id": "registered-row729-terminal",
      "rowIndex": 729,
      "romStart": 187008,
      "romEndExclusive": 187012,
      "edge": "terminal",
      "sourceSha256": "49233BE57AE47EB6D51A6509849DEC93A45AC316E2B9929F6809E1645260AB2A",
      "expectedSha256": "DF3F619804A92FDB4057192DC43DD748EA778ADC52BC498CE80524C014B81119",
      "compilerFunctions": [
        {
          "symbol": "func_0002d7f0",
          "binding": "GLOBAL",
          "entryEvidence": "owner"
        }
      ]
    }
  ];
  const testedCuts = [...e02Cuts, ...successorCuts, ...newSuccessorCuts, ...e09SuccessorCuts, ...acceptedWaveCuts, ...c01Cuts, ...laterAcceptedCuts];
  const allCutFixtures = [...earlierCuts, ...testedCuts];
  const independentConfig = JSON.parse(fs.readFileSync(path.join(ROOT, 'config/phase7/conventional-build.json')));
  const pinnedInput = relative => {
    const bytes = fs.readFileSync(path.join(ROOT, relative));
    assert.strictEqual(sha256Buffer(bytes), independentConfig.acceptedInputSha256[relative], relative);
    return JSON.parse(bytes);
  };
  const semantic = pinnedInput('config/splat/us_rev0.semantic.json');
  const linker = pinnedInput('config/splat/us_rev0.overlay-linker-inputs.json');
  const originalManifest = pinnedInput('asm/original/rev0/manifest.json');
  const canonicalRom = fs.readFileSync(path.join(ROOT, 'build/baserom.us_rev0.z64'));
  assert.strictEqual(canonicalRom.length, 41943040);
  assert.strictEqual(sha256Buffer(canonicalRom), '571E83396BC81E70DA4C0A20313D82DBD7DFE685F2C37418C8E27F927E2CC67A');
  const boundaries = new Set();
  for (const overlay of linker.overlayReservations) {
    for (const field of ['rom_start', 'text_rom_end_exclusive', 'data_rodata_rom_end_exclusive', 'rom_end_exclusive']) {
      boundaries.add(overlay[field]);
    }
  }
  for (const slab of independentConfig.nonDescriptorLoadSlabs) {
    for (const range of [slab, ...(slab.executableRanges || []), ...(slab.nonExecutableRanges || [])]) {
      boundaries.add(range.romStart); boundaries.add(range.romEndExclusive);
    }
  }
  for (const range of independentConfig.fixedOverlayNonExecutableRanges) {
    boundaries.add(range.romStart); boundaries.add(range.romEndExclusive);
  }
  const interiorBoundaries = owner => [...boundaries].filter(value => value > owner.romStart && value < owner.romEndExclusive);
  const geometryRows = semantic.rows.filter(owner => interiorBoundaries(owner).length).map(owner => owner.index);
  const geometrySliceCount = semantic.rows.length + semantic.rows.reduce((count, owner) => count + interiorBoundaries(owner).length, 0);
  const originalParts = originalManifest.chunks.flatMap(chunk => chunk.parts);
  const fixtureSources = new Map();
  function authenticateFixtureSource(cut, original, owner) {
    assert.strictEqual(sha256Buffer(original), cut.sourceSha256);
    const words = assembleWordAsmText(original.toString('utf8')).bytes;
    assert.strictEqual(words.length, owner.bytes);
    assert(words.equals(canonicalRom.subarray(owner.romStart, owner.romEndExclusive)), 'whole original owner bytes');
    const kept = words.subarray(cut.romStart - owner.romStart, cut.romEndExclusive - owner.romStart);
    assert.strictEqual(kept.length, cut.romEndExclusive - cut.romStart);
    if (cut.retainedKind === 'original-asm-tail') {
      assert(kept.some(byte => byte !== 0), 'retained original-asm tail must be nonzero');
    } else {
      assert(kept.every(byte => byte === 0), 'retained edge is zero');
    }
    assert.strictEqual(sha256Buffer(kept), cut.expectedSha256);
  }
  for (const cut of allCutFixtures) {
    const owner = semantic.rows[cut.rowIndex];
    const matches = originalParts.filter(part => Number(part.romStart) === owner.romStart
      && Number(part.romEndExclusive) === owner.romEndExclusive);
    assert.strictEqual(matches.length, 1, 'unique independently pinned original owner');
    const part = matches[0], original = fs.readFileSync(path.join(ROOT, part.file));
    assert.strictEqual(part.sha256, cut.sourceSha256);
    assert.strictEqual(part.textBytes, original.length);
    authenticateFixtureSource(cut, original, owner);
    fixtureSources.set(cut.rowIndex, { owner, part, original });
  }
  function checkCuts(fixtures = allCutFixtures) {
    const byRow = new Map();
    for (const cut of fixtures) {
      if (!byRow.has(cut.rowIndex)) byRow.set(cut.rowIndex, []);
      byRow.get(cut.rowIndex).push(cut);
    }
    const allCutRows = [...byRow.keys()].sort((a, b) => a - b);
    const dataCutRows = (model.config.dataRowCuts || []).map(cut => cut.rowIndex).sort((a, b) => a - b);
    const placementBoundaries = new Set([
      ...model.overlays.flatMap(o => [o.rom_start, o.text_rom_end_exclusive, o.data_rodata_rom_end_exclusive, o.rom_end_exclusive]),
      ...model.nonDescriptorLoadSlabs.flatMap(s => [
        s.romStart, s.romEndExclusive,
        ...(s.executableRanges || []).flatMap(r => [r.romStart, r.romEndExclusive]),
        ...(s.nonExecutableRanges || []).flatMap(r => [r.romStart, r.romEndExclusive]),
      ]),
      ...model.fixedOverlayNonExecutableRanges.flatMap(r => [r.romStart, r.romEndExclusive]),
    ]);
    const dataCutAddedSlices = (model.config.dataRowCuts || []).reduce((sum, cut) => (
      sum + cut.cutRomOffsets.filter(off => !placementBoundaries.has(off)).length
    ), 0);
    assert.strictEqual(new Set(fixtures.map(cut => cut.id)).size, fixtures.length, 'unique fixture ID');
    assert.deepStrictEqual(allCutRows.filter(index => geometryRows.includes(index)), [], 'geometry/cut sets disjoint');
    assert.deepStrictEqual(dataCutRows.filter(index => allCutRows.includes(index)), [], 'dataRowCuts disjoint from retained padding');
    const splitRows = [...new Set([...geometryRows, ...allCutRows, ...dataCutRows])].sort((a, b) => a - b);
    assert.deepStrictEqual(model.rows.filter(owner => owner.slices.length > 1).map(owner => owner.index), splitRows);
    assert.strictEqual(independentConfig.expected.splitOwners, splitRows.length);
    assert.strictEqual(model.config.expected.splitOwners, splitRows.length);
    assert.deepStrictEqual(model.counts, { assemblyOwners: 6184, dataOwners: 1058, splitOwners: splitRows.length,
      rspRows: 13, fixedOverlayNonExecutableRanges: 5, nonDescriptorLoadSlabs: 30 });
    const expectedSlices = geometrySliceCount + fixtures.length + dataCutAddedSlices;
    assert.strictEqual(model.config.expected.linkSlices, expectedSlices);
    assert.strictEqual(independentConfig.expected.linkSlices, expectedSlices);
    assert.strictEqual(model.slices.length, expectedSlices);
    assert.deepStrictEqual(model.slices, model.rows.flatMap(owner => owner.slices));
    for (const [ordinal, part] of model.slices.entries()) {
      assert.strictEqual(part.ordinal, ordinal);
      assert.strictEqual(part.phdrName, 'p' + String(ordinal).padStart(5, '0'));
    }
    assert.deepStrictEqual(model.rows.filter(owner => owner.retainedPadding).map(owner => owner.index), allCutRows);
    assert.deepStrictEqual(model.rows.filter(owner => owner.dataRowCut).map(owner => owner.index), dataCutRows);
    assert.strictEqual((model.config.dataRowCuts || []).length, model.config.expected.dataRowCuts || 0);
    // Negative controls for validateDataRowCuts
    if ((model.config.dataRowCuts || []).length > 0) {
      const sampleCut = model.config.dataRowCuts[0];
      const badCountCfg = structuredClone(model.config);
      badCountCfg.expected.dataRowCuts = sampleCut ? model.config.dataRowCuts.length + 1 : 1;
      assert.throws(() => validateDataRowCuts(badCountCfg, semantic.rows, model.parts, model.overlays, model.nonDescriptorLoadSlabs, model.fixedOverlayNonExecutableRanges, model.retainedPaddingCuts), /data row cut count drift/);
      const badShaCfg = structuredClone(model.config);
      badShaCfg.dataRowCuts[0].sourceSha256 = '0'.repeat(64);
      assert.throws(() => validateDataRowCuts(badShaCfg, semantic.rows, model.parts, model.overlays, model.nonDescriptorLoadSlabs, model.fixedOverlayNonExecutableRanges, model.retainedPaddingCuts), /data row cut physical owner drift/);
      const badOrderCfg = structuredClone(model.config);
      badOrderCfg.dataRowCuts[0].cutRomOffsets = [sampleCut.cutRomOffsets[0], sampleCut.cutRomOffsets[0]];
      assert.throws(() => validateDataRowCuts(badOrderCfg, semantic.rows, model.parts, model.overlays, model.nonDescriptorLoadSlabs, model.fixedOverlayNonExecutableRanges, model.retainedPaddingCuts), /data row cut offset invalid or unsorted/);
      const badAlignCfg = structuredClone(model.config);
      badAlignCfg.dataRowCuts[0].cutRomOffsets = [sampleCut.cutRomOffsets[0] + 2];
      assert.throws(() => validateDataRowCuts(badAlignCfg, semantic.rows, model.parts, model.overlays, model.nonDescriptorLoadSlabs, model.fixedOverlayNonExecutableRanges, model.retainedPaddingCuts), /data row cut offset invalid or unsorted/);
      const badCodeRowCfg = structuredClone(model.config);
      badCodeRowCfg.dataRowCuts[0].rowIndex = allCutRows[0];
      assert.throws(() => validateDataRowCuts(badCodeRowCfg, semantic.rows, model.parts, model.overlays, model.nonDescriptorLoadSlabs, model.fixedOverlayNonExecutableRanges, model.retainedPaddingCuts), /data row cut physical owner drift/);
      const boundaryCut = model.config.dataRowCuts.find(c => c.cutRomOffsets.some(off => placementBoundaries.has(off)));
      if (boundaryCut) {
        const omitBoundaryCfg = structuredClone(model.config);
        const idx = omitBoundaryCfg.dataRowCuts.findIndex(c => c.rowIndex === boundaryCut.rowIndex);
        omitBoundaryCfg.dataRowCuts[idx].cutRomOffsets = boundaryCut.cutRomOffsets.filter(off => !placementBoundaries.has(off));
        assert.throws(() => validateDataRowCuts(omitBoundaryCfg, semantic.rows, model.parts, model.overlays, model.nonDescriptorLoadSlabs, model.fixedOverlayNonExecutableRanges, model.retainedPaddingCuts), /data row cut intersects placement or execution boundary/);
      }
    }
    assert.strictEqual(model.config.retainedPaddingCuts.length, fixtures.length);
    assert.strictEqual(model.config.expected.retainedPaddingCuts, fixtures.length);
    assert.strictEqual(independentConfig.expected.retainedPaddingCuts, fixtures.length);
    for (const [rowIndex, rowCuts] of byRow.entries()) {
      const owner = model.rows[rowIndex], evidence = fixtureSources.get(rowIndex);
      const configured = model.config.retainedPaddingCuts.filter(item => item.rowIndex === rowIndex);
      assert.strictEqual(configured.length, rowCuts.length, 'configured cut count for row ' + rowIndex);
      assert.deepStrictEqual(configured, rowCuts);
      assert.deepStrictEqual(owner.retainedPadding, rowCuts[0]);
      assert.strictEqual(owner.romStart, evidence.owner.romStart);
      assert.strictEqual(owner.romEndExclusive, evidence.owner.romEndExclusive);
      assert.strictEqual(owner.bytes, evidence.owner.bytes);
      assert.strictEqual(owner.part.file, evidence.part.file);
      assert.strictEqual(owner.part.sha256, rowCuts[0].sourceSha256);
      assert.strictEqual(owner.slices.length, rowCuts.length + 1);
      assert.strictEqual(owner.slices.reduce((bytes, part) => bytes + part.bytes, 0), owner.bytes);
      assert.strictEqual(owner.slices.filter(part => part.retainedPaddingId).length, rowCuts.length);
      const body = owner.slices.find(part => !part.retainedPaddingId);
      assert(body && body.bytes > 0);
      assert(!Object.hasOwn(body, 'retainedPaddingId'));
      assert(owner.slices.every(part => part.executable && part.nonExecutableRangeId === null));
      const delta = body.vramStart - body.romStart;
      for (const cut of rowCuts) {
        const kept = owner.slices.find(part => part.retainedPaddingId === cut.id);
        assert(kept, 'missing retained slice for ' + cut.id);
        assert.strictEqual(kept.romStart, cut.romStart);
        assert.strictEqual(kept.romEndExclusive, cut.romEndExclusive);
        assert.strictEqual(kept.bytes, cut.romEndExclusive - cut.romStart);
        assert.strictEqual(kept.vramStart, cut.romStart + delta);
        assert.strictEqual(kept.vramEndExclusive, cut.romEndExclusive + delta);
      }
      if (rowCuts.length === 1) {
        const cut = rowCuts[0];
        const leading = cut.edge === 'leading';
        const padding = owner.slices[leading ? 0 : 1];
        const bodyStart = leading ? cut.romEndExclusive : owner.romStart;
        const bodyEnd = leading ? owner.romEndExclusive : cut.romStart;
        assert.strictEqual(leading ? cut.romStart : cut.romEndExclusive, leading ? owner.romStart : owner.romEndExclusive);
        assert.strictEqual(body.romStart, bodyStart);
        assert.strictEqual(body.romEndExclusive, bodyEnd);
        assert.strictEqual(body.bytes, bodyEnd - bodyStart);
        assert.deepStrictEqual(padding, { ...body,
          ordinal: body.ordinal + (leading ? -1 : 1), sliceIndex: leading ? 0 : 1,
          sectionName: '.ob64.r' + String(owner.index).padStart(4, '0') + (leading ? '.s0' : '.s1'),
          phdrName: 'p' + String(body.ordinal + (leading ? -1 : 1)).padStart(5, '0'),
          romStart: cut.romStart, romEndExclusive: cut.romEndExclusive, bytes: cut.romEndExclusive - cut.romStart,
          vramStart: cut.romStart + delta, vramEndExclusive: cut.romEndExclusive + delta,
          retainedPaddingId: cut.id });
        assert.strictEqual(body.sectionName, '.ob64.r' + String(owner.index).padStart(4, '0') + (leading ? '.s1' : '.s0'));
        assert.strictEqual(body.sliceIndex, leading ? 1 : 0);
        assert.strictEqual(body.sliceCount, 2);
      }
    }
  }
  checkCuts();
  // L1 adds rows554/555/556 terminal12-byte cuts; row581 adds an eight-byte cut.
  // Physical owners are unchanged; each added cut contributes one slice and ordinal/phdr shifts.
  // Preserve every physical row, other slice (including743/790), reservation and29 slabs.
  const digest = value => sha256Buffer(Buffer.from(JSON.stringify(value)));
  // Exact reviewed profiles; no unknown-identity fallback.
  const characterLevelUpProfile = '46A61CECDC8D8C0DAEC98AB222B20B8B414006AD08D3C04F61111ED51D3863BA';
  const battleRosterProfile = 'F1CEA6EC2143610859832BC0A83223D3FF0B5712B377118C5AB4D587A5465BC8';
  function checkProfile() {
    checkCuts();
    const identity = model.config.acceptedInputSha256['config/splat/us_rev0.semantic.json'];
    assert.ok([
      '6CBD65B27BD4B57E5C824D52D6F15FF98CF4616BC8BFB3F42E1BA87575A55FE1',
      'BF8C79BFDB2AB3DDBFA0B160AD14CCA9E17884813C1007D37E384DB40BBD8204',
      'B9850563A1974FF155A16F9DCBCFB4494B6572166F894A5B5057D204AF801F68',
      characterLevelUpProfile, battleRosterProfile,
    ].includes(identity), 'unknown boot-test semantic identity: ' + identity);
    const battleRoster = identity === battleRosterProfile;
    const characterLevelUp = battleRoster || identity === characterLevelUpProfile;
    const l4Successor = characterLevelUp || identity === 'B9850563A1974FF155A16F9DCBCFB4494B6572166F894A5B5057D204AF801F68';
    const row566Successor = model.config.acceptedInputSha256['config/splat/us_rev0.semantic.json']
      === 'BF8C79BFDB2AB3DDBFA0B160AD14CCA9E17884813C1007D37E384DB40BBD8204';
    const r2712 = model.rows[2712];
    assert.strictEqual(r2712.slices.length, 1);
    assert.strictEqual(r2712.slices[0].executable, false);
    assert.strictEqual(r2712.slices[0].nonExecutableRangeId, 'func-00151f34-alignment-padding');
    const r3413 = model.rows[3413];
    assert.strictEqual(r3413.slices.length, 2);
    assert.strictEqual(r3413.slices[0].executable, false);
    assert.strictEqual(r3413.slices[0].nonExecutableRangeId, 'ovl18-row3413-leading-zero-pad');
    assert.strictEqual(r3413.slices[1].executable, true);
    const reverseR3413 = slice => (slice.rowIndex === 3413 && slice.sliceIndex === 0
      ? { ...slice, executable: true, nonExecutableRangeId: null } : slice);
    const collapseDataCutOwner = (owner) => {
      const groups = [];
      for (const sl of owner.slices) {
        const prev = groups.at(-1);
        if (prev && prev.placementKind === sl.placementKind
            && prev.overlayDescriptorId === sl.overlayDescriptorId
            && prev.loadSlabId === sl.loadSlabId
            && prev.overlaySection === sl.overlaySection
            && prev.executable === sl.executable) {
          prev.romEndExclusive = sl.romEndExclusive;
          prev.vramEndExclusive = sl.vramEndExclusive;
          prev.bytes += sl.bytes;
        } else {
          groups.push({ ...sl });
        }
      }
      return groups.map((g, idx) => ({
        ...g,
        sliceIndex: idx,
        sliceCount: groups.length,
        sectionName: groups.length === 1
          ? '.ob64.r' + String(owner.index).padStart(4, '0')
          : '.ob64.r' + String(owner.index).padStart(4, '0') + '.s' + idx,
      }));
    };
    assert.strictEqual(digest(model.rows.flatMap(owner => testedCuts.some(cut => cut.rowIndex === owner.index) ? [((({ retainedPaddingId, ...base }) => ({
      ...(owner.retainedPadding && owner.retainedPadding.edge === 'leading' ? base : owner.slices[0]), sliceIndex: 0, sliceCount: 1,
      sectionName: '.ob64.r' + String(owner.index).padStart(4, '0'),
      romEndExclusive: owner.romEndExclusive, bytes: owner.bytes,
      vramEndExclusive: owner.slices.at(-1).vramEndExclusive,
    }))(owner.slices[0]))] : owner.dataRowCut ? collapseDataCutOwner(owner) : owner.slices).map(reverseR3413).map((part, ordinal) => ({ ...part, ordinal,
      phdrName: 'p' + String(ordinal).padStart(5, '0') })).filter(part => part.rowIndex !== 789)), l4Successor
      ? 'EF2B9F05A1917C6BDF87862FEA4A9E7FF4C4C0BE144817B43D6C0BC6E766A047' : row566Successor
      ? 'F5E4B7AB19AA0FDB97C2E013DA8CE6E6E49C3132E9C625916EBCC61C47C68D37'
      : '37F0CD984BF9D797B3665C0598458212052CEE300B249EF4CBCA57EE0962D5E5');
    // Reverse all explicitly checked reviewed derived cuts to compare every legacy slice.
    // This is a test projection, not a generated count or production-layout reset.
    const priorSlices = model.rows.flatMap(owner => owner.retainedPadding ? [{
      ...owner.slices[0], sliceIndex: 0, sliceCount: 1,
      sectionName: '.ob64.r' + String(owner.index).padStart(4, '0'),
      romEndExclusive: owner.romEndExclusive, bytes: owner.bytes,
      vramEndExclusive: owner.slices.at(-1).vramEndExclusive,
    }] : owner.dataRowCut ? collapseDataCutOwner(owner) : owner.slices).map(reverseR3413).map(({ retainedPaddingId, ...slice }, ordinal) => ({
      ...slice, ordinal, phdrName: 'p' + String(ordinal).padStart(5, '0'),
    }));
    assert.strictEqual(digest(priorSlices.filter(slice => slice.rowIndex !== 789)),
      l4Successor ? 'D604C5F82A497626D32F5053C2AEF762D80B2E57013187AC4876B49B1461EE99' : row566Successor ? '6B459839D42684025BA9B9C919EFDD9480D56AD2DAAD2A49476E89E8023B9EFE'
        : '8897472E14020BB65D6CD7EBBD1716F503C2232D52F7E662D8E739605A4D873B');
    assert.strictEqual(digest(model.rows.map(({ slices, retainedPadding, retainedPaddingCuts, dataRowCut, ...metadata }) => metadata)), battleRoster
      ? '7F7A51B6F8E98AF9DEF054D7FC16C1FF612F266A2B33212A3F764307443F5825' : characterLevelUp
      ? '165F4BB698F2955C81FB552C170211B8E5588145A2781D3F8E41DB2828CA6B8D' : l4Successor
      ? '6915B2433009A1E6E0DDF57DB571BB9D37621A7A486985A7C9D5CC124076C385' : row566Successor
      ? 'A83A62A26E54CD29A50AAF0FE6286867CD34E5B62AE43D49CC0316C6499076C2'
      : '4F5EE5011B086824ED4256B53BCD214106AE1D38392A3029788C667383E2E315');
  }
  checkProfile();
  let profileNegativeControls = 0;
  function profileMutation(object, key, value) {
    checkProfile(); const had = Object.hasOwn(object, key); const previous = object[key]; object[key] = value;
    try { assert.throws(checkProfile); profileNegativeControls++; }
    finally { if (had) object[key] = previous; else delete object[key]; }
    checkProfile();
  }
  for (const cut of testedCuts) {
    profileMutation(model.rows[cut.rowIndex], 'retainedPadding', null);
    profileMutation(model.rows[cut.rowIndex].retainedPadding, 'romStart', cut.romStart + 4);
    profileMutation(model.rows[cut.rowIndex].slices[1], 'bytes', 0);
  }
  profileMutation(model.rows[1193].slices[0], 'retainedPaddingId', '');
  // Each newer successor is independently falsified; omitted fixtures cannot
  // silently lower the expected census, and source/tail hashes remain pinned.
  for (const cut of [...newSuccessorCuts, ...e09SuccessorCuts, ...c01Cuts]) {
    const owner = model.rows[cut.rowIndex], evidence = fixtureSources.get(cut.rowIndex);
    profileMutation(model.config, 'retainedPaddingCuts', model.config.retainedPaddingCuts.filter(item => item.rowIndex !== cut.rowIndex));
    profileMutation(model.config, 'retainedPaddingCuts', [...model.config.retainedPaddingCuts, cut]);
    profileMutation(owner.part, 'sha256', '0'.repeat(64));
    profileMutation(owner.part, 'file', 'asm/original/rev0/lib/wrong.s');
    profileMutation(owner.retainedPadding, 'expectedSha256', '0'.repeat(64));
    profileMutation(owner.slices[0], 'romEndExclusive', cut.romStart + 4);
    profileMutation(owner.slices[1], 'vramEndExclusive', owner.slices[1].vramEndExclusive + 4);
    rejects(() => checkCuts(allCutFixtures.filter(item => item.rowIndex !== cut.rowIndex)));
    rejects(() => checkCuts([...allCutFixtures, cut]));
    const changedSource = Buffer.from(evidence.original); changedSource[0] ^= 1;
    rejects(() => authenticateFixtureSource(cut, changedSource, evidence.owner));
    rejects(() => authenticateFixtureSource({ ...cut, expectedSha256: '0'.repeat(64) }, evidence.original, evidence.owner));
  }
  profileMutation(model.config.expected, 'splitOwners', model.config.expected.splitOwners - 1);
  profileMutation(model.counts, 'splitOwners', model.counts.splitOwners - 1);
  profileMutation(model.config.expected, 'retainedPaddingCuts', model.config.expected.retainedPaddingCuts - 1);
  profileMutation(model.config, 'retainedPaddingCuts', model.config.retainedPaddingCuts.slice(1));
  profileMutation(model.config, 'retainedPaddingCuts', [...model.config.retainedPaddingCuts, e02Cuts[0]]);
  profileMutation(model.rows[1000], 'retainedPadding', e02Cuts[0]);
  profileMutation(model.rows[4522].slices[0], 'ordinal', 0);
  profileMutation(model.rows[1000].slices[0], 'phdrName', 'wrong');
  const identityKey = 'config/splat/us_rev0.semantic.json';
  for (const identity of ['0'.repeat(64),
    '6CBD65B27BD4B57E5C824D52D6F15FF98CF4616BC8BFB3F42E1BA87575A55FE1',
    'BF8C79BFDB2AB3DDBFA0B160AD14CCA9E17884813C1007D37E384DB40BBD8204',
    'B9850563A1974FF155A16F9DCBCFB4494B6572166F894A5B5057D204AF801F68', characterLevelUpProfile, battleRosterProfile]) {
    if (identity !== model.config.acceptedInputSha256[identityKey])
      profileMutation(model.config.acceptedInputSha256, identityKey, identity);
  }
  for (const index of [476, 496, 497]) {
    const owner = model.rows[index], part = owner.slices[0];
    const successor = owner.primaryClass === 'code';
    profileMutation(owner, 'primaryClass', successor ? 'data' : 'code');
    profileMutation(owner, 'name', owner.name.replace(successor ? '_code_' : '_data_', successor ? '_data_' : '_code_'));
    profileMutation(part, 'executable', !part.executable);
    profileMutation(part, 'ownerName', part.ownerName.replace(successor ? '_code_' : '_data_', successor ? '_data_' : '_code_'));
  }
  profileMutation(model.rows[476], 'processorClass', 'unexpected');
  profileMutation(model.rows[476].slices[0], 'vramStart', model.rows[476].slices[0].vramStart + 4);
  for (const index of [475, 477, 495, 498, 1000])
    profileMutation(model.rows[index], 'primaryClass', 'unexpected');
  assert.strictEqual(digest(model.overlays), 'C699993FF5DB3D8A075BC2EBC22DEBA4FDDD9B8E6F7E257960DFD37E92BAD016');
  const slab18 = model.nonDescriptorLoadSlabs.find(s => s.id === 'ovl18-table-loader-001c3300');
  assert.deepStrictEqual(slab18?.nonExecutableRanges, [{ id: 'ovl18-row3413-leading-zero-pad', romStart: 0x1C904C, romEndExclusive: 0x1C9050 }]);
  assert.strictEqual(digest(model.nonDescriptorLoadSlabs.slice(0, 29).map(s => (s.id === 'ovl18-table-loader-001c3300'
    ? { id: s.id, kind: s.kind, romStart: s.romStart, romEndExclusive: s.romEndExclusive, vramStart: s.vramStart, vramEndExclusive: s.vramEndExclusive, executableRanges: s.executableRanges, nonExecutableRanges: [] }
    : s))), 'DD0C8A896DCBB5DEFEBF6463700FB79715479E74F9F9A599F9FE82C2AAF52695');
  return { originalByteAndMappingNegativeControls: rejected, profileNegativeControls };
}

function runAuxiliaryTests(model = loadAcceptedModel()) {
  const { normalizeAuxiliarySectionContracts, resolveAuxiliarySectionContracts } = require('../tools/lib/active_targets');
  const row = model.rows[789], slice = row.slices[0];
  const textRow = model.rows.find(r => r.part && r.part.file.endsWith('/boot_resource_tag_record_decode.s'));
  assert.ok(textRow, 'original decoder owner is missing');
  const text = textRow.slices[0];
  const target = { symbol: textRow.part.name, bytes: text.bytes, sectionName: text.sectionName,
    vramStartNumber: text.vramStart, row: textRow };
  // No native compilation or target activation. Original emitted words provide
  // an authentic table and original fallback for the admission/relocation test.
  const rom = Buffer.alloc(row.romEndExclusive);
  const original = assembleWordAsmText(fs.readFileSync(path.join(ROOT, row.part.file), 'utf8')).bytes;
  assert.strictEqual(original.length, row.bytes);
  original.copy(rom, row.romStart);
  const hex = n => `0x${n.toString(16).toUpperCase().padStart(8, '0')}`;
  const retained = (kind, start, end) => ({ inputSection: `${slice.sectionName}.${kind}`,
    sectionType: 'SHT_PROGBITS', sectionFlags: ['SHF_ALLOC'], alignment: 1,
    romStart: hex(start), romEndExclusive: hex(end), vramStart: hex(start + 0x8006FC00),
    vramEndExclusive: hex(end + 0x8006FC00), bytes: end - start,
    expectedSha256: sha256Buffer(rom.subarray(start, end)), ownerOriginalAssembly: row.part.file,
    ownerOriginalAssemblySha256: row.part.sha256 });
  const start = 0x3E528, end = 0x3E67C, object = Buffer.alloc(end - start);
  const relocations = Array.from({ length: 85 }, (_, index) => {
    const addend = rom.readUInt32BE(start + index * 4) - text.vramStart;
    object.writeUInt32BE(addend, index * 4);
    return { offset: hex(index * 4), type: 'R_MIPS_32', symbol: '.text', addend: hex(addend), section: '.rel.rodata' };
  });
  const raw = { kind: 'switch-table', compilerSection: '.rodata', outputSection: slice.sectionName,
    sectionType: 'SHT_PROGBITS', sectionFlags: ['SHF_ALLOC'], alignment: 4,
    romStart: hex(start), romEndExclusive: hex(end), vramStart: hex(start + 0x8006FC00),
    vramEndExclusive: hex(end + 0x8006FC00), bytes: end - start, entries: 85,
    expectedObjectSha256: sha256Buffer(object), expectedLinkedSha256: sha256Buffer(rom.subarray(start, end)),
    preservedPrefix: retained('prefix', row.romStart, start), preservedTail: retained('tail', end, row.romEndExclusive),
    expectedRelocations: relocations };
  const contracts = normalizeAuxiliarySectionContracts([raw], target.symbol, 'boot table admission fixture');
  const resolve = () => resolveAuxiliarySectionContracts(model, rom, target, contracts);
  const result = resolve()[0];
  assert.strictEqual(result.ownerRowIndex, 789);
  assert.strictEqual(result.ownerPrefixBytes + result.bytes + result.ownerTailBytes, 5104);
  assert.notStrictEqual(result.ownerChunkIndex, textRow.part.chunkIndex);
  const opRow = model.rows.find(r => r.part && r.part.file.endsWith('/boot_resource_op_dispatch.s'));
  assert.ok(opRow, 'original nine-entry consumer is missing');
  const opText = opRow.slices[0], opStart = 0x3E6E8, opEnd = 0x3E70C;
  const opObject = Buffer.alloc(opEnd - opStart);
  const opRelocations = Array.from({ length: 9 }, (_, index) => {
    const addend = rom.readUInt32BE(opStart + index * 4) - opText.vramStart;
    opObject.writeUInt32BE(addend, index * 4);
    return { offset: hex(index * 4), type: 'R_MIPS_32', symbol: '.text', addend: hex(addend), section: '.rel.rodata' };
  });
  const opTarget = { symbol: opRow.part.name, bytes: opText.bytes, sectionName: opText.sectionName,
    vramStartNumber: opText.vramStart, row: opRow };
  const opContracts = normalizeAuxiliarySectionContracts([{ ...raw,
    romStart: hex(opStart), romEndExclusive: hex(opEnd), vramStart: hex(opStart + 0x8006FC00),
    vramEndExclusive: hex(opEnd + 0x8006FC00), bytes: 36, entries: 9,
    expectedObjectSha256: sha256Buffer(opObject), expectedLinkedSha256: sha256Buffer(rom.subarray(opStart, opEnd)),
    preservedPrefix: retained('prefix', row.romStart, opStart), preservedTail: retained('tail', opEnd, row.romEndExclusive),
    expectedRelocations: opRelocations,
  }], opTarget.symbol, 'nine-entry boot table fixture');
  const opResult = resolveAuxiliarySectionContracts(model, rom, opTarget, opContracts)[0];
  assert.strictEqual(opResult.ownerRowIndex, 789);
  assert.strictEqual(opResult.ownerTailBytes, 2724);
  assert.deepStrictEqual([start - row.romStart, end - start, opStart - end, opEnd - opStart,
    row.romEndExclusive - opEnd], [1896, 340, 108, 36, 2724]);
  let rejected = 0;
  function mutation(object, key, value) {
    resolve(); const previous = object[key]; object[key] = value;
    try { assert.throws(resolve); rejected++; } finally { object[key] = previous; }
    resolve();
  }
  const slab = model.nonDescriptorLoadSlabs.find(s => s.id === slice.loadSlabId);
  mutation(slab, 'kind', 'loader-dma');
  mutation(slice, 'placementKind', 'rom-only');
  mutation(text, 'placementKind', 'overlay');
  mutation(text, 'executable', false);
  mutation(text, 'vramStart', text.vramStart + 4);
  mutation(slice, 'loadSlabId', 'unresolved-slab');
  mutation(model, 'bootInitializedDataProof', { ...model.bootInitializedDataProof });
  mutation(contracts[0], 'expectedLinkedSha256', '0'.repeat(64));
  mutation(contracts[0].expectedRelocations[0], 'addend', '0xFFFFFFFF');
  mutation(row, 'primaryClass', 'code');
  mutation(slice, 'executable', true);
  const oldPlacement = text.placementKind, oldSlab = text.loadSlabId;
  text.placementKind = 'non-descriptor-load-slab'; text.loadSlabId = slice.loadSlabId;
  try { assert.throws(resolve); rejected++; } finally { text.placementKind = oldPlacement; text.loadSlabId = oldSlab; }
  resolve();
  assert.strictEqual(boot.isAuxiliaryPair(model, slice, text), false, 'reverse pairing admitted');
  const prior = model.nonDescriptorLoadSlabs.length;
  model.nonDescriptorLoadSlabs.push({ ...slab });
  try { assert.throws(resolve); rejected++; } finally { model.nonDescriptorLoadSlabs.length = prior; }
  resolve();
  return { auxiliaryNegativeControls: rejected };
}

function runSharedChunkTests() {
  const active = require('../tools/lib/active_targets');
  const context = active.loadActiveTargetModel(), model = context.model;
  const rom = fs.readFileSync(path.join(ROOT, 'build/baserom.us_rev0.z64'));
  const config = context.linkageConfig;
  const row = model.rows[789], slice = row.slices[0];
  const hex = n => '0x' + n.toString(16).toUpperCase().padStart(8, '0');
  const retained = (start, end, suffix) => ({ inputSection: '.ob64.r0789.' + suffix,
    sectionType: 'SHT_PROGBITS', sectionFlags: ['SHF_ALLOC'], alignment: 1,
    romStart: hex(start), romEndExclusive: hex(end), vramStart: hex(slice.vramStart + start - row.romStart),
    vramEndExclusive: hex(slice.vramStart + end - row.romStart), bytes: end - start,
    expectedSha256: sha256Buffer(rom.subarray(start, end)), ownerOriginalAssembly: row.part.file,
    ownerOriginalAssemblySha256: row.part.sha256 });
  const resolve = (target, contract) => active.resolveAuxiliarySectionContracts(model, rom, target,
    active.normalizeAuxiliarySectionContracts([contract], target.symbol, 'shared boot fixture'));
  // Recover the complete three-fragment baseline independently of scheduler activation.
  const decoders = ['boot_command_stream_dispatch', 'boot_resource_tag_record_decode', 'boot_resource_op_dispatch'].map(symbol => {
    const source = context.targets.find(t => t.symbol === symbol);
    const contract = structuredClone(config.targets.find(t => t.symbol === symbol).auxiliarySections[0]);
    if (symbol === 'boot_command_stream_dispatch') {
      delete contract.preservedInteriorBefore;
      contract.preservedPrefix = retained(row.romStart, 0x3E3A8, 'prefix');
    }
    if (symbol === 'boot_resource_op_dispatch') contract.preservedTail = retained(0x3E70C, row.romEndExclusive, 'tail');
    return { ...source, auxiliarySections: resolve(source, contract) };
  }).sort((a, b) => a.auxiliarySections[0].romStartNumber - b.auxiliarySections[0].romStartNumber);
  active.validateAuxiliaryOwnerGroups(decoders, model);
  const resolved = active.resolveAcceptedRows(model, 'func_000248ac'), owner = resolved.owners[0];
  const target = { ...owner, symbol: 'func_000248ac', row: resolved.rows[0], textOwners: resolved.owners };
  const raw = Buffer.alloc(32), rels = Array.from({ length: 7 }, (_, i) => {
    const addend = rom.readUInt32BE(0x3EDF0 + i * 4) - owner.vramStartNumber;
    raw.writeUInt32BE(addend, i * 4);
    return { offset: hex(i * 4), type: 'R_MIPS_32', symbol: '.text', addend: hex(addend), section: '.rel.rodata' };
  });
  const table = { kind: 'switch-table', compilerSection: '.rodata', outputSection: '.ob64.r0789',
    sectionType: 'SHT_PROGBITS', sectionFlags: ['SHF_ALLOC'], alignment: 8,
    romStart: hex(0x3EDF0), romEndExclusive: hex(0x3EE10), vramStart: hex(0x800AE9F0), vramEndExclusive: hex(0x800AEA10),
    bytes: 32, entries: 7, expectedObjectSha256: sha256Buffer(raw),
    expectedLinkedSha256: sha256Buffer(rom.subarray(0x3EDF0, 0x3EE10)), trailingPaddingBytes: 4,
    expectedTrailingPaddingSha256: sha256Buffer(Buffer.alloc(4)), expectedRelocations: rels,
    preservedInteriorBefore: { ...retained(0x3E70C, 0x3EDF0, 'interior_0003E70C'), expectedRelocations: [] },
    preservedTail: retained(0x3EE10, row.romEndExclusive, 'tail') };
  target.auxiliarySections = resolve(target, table);
  const previous = config.targets.find(t => t.symbol === 'boot_resource_op_dispatch').auxiliarySections[0];
  const contributors = decoders.map(t => ({ ...t, auxiliarySections: t.symbol === 'boot_resource_op_dispatch'
    ? resolve(t, { ...previous, preservedTail: null }) : structuredClone(t.auxiliarySections) })).concat(target);
  assert.deepStrictEqual(contributors.map(t => t.chunkIndex), [0, 0, 0, 2]);
  const check = () => active.validateAuxiliaryOwnerGroups(contributors, model);
  check(); let rejected = 0;
  function mutate(object, key, value) {
    check(); const before = object[key]; object[key] = value;
    try { assert.throws(check); rejected++; } finally { object[key] = before; }
    check();
  }
  mutate(model, 'bootInitializedDataProof', { ...model.bootInitializedDataProof });
  mutate(target.textOwners[0], 'chunkIndex', 0);
  mutate(target.auxiliarySections[0], 'ownerOriginalAssemblySha256', '0'.repeat(64));
  mutate(contributors[2].auxiliarySections[0], 'ownerTailBytes', 1);
  mutate(target.auxiliarySections[0].preservedInteriorBefore, 'romStartNumber', 0x3E708);
  const slab = model.nonDescriptorLoadSlabs.find(s => s.kind === 'boot-initialized-data');
  mutate(slab, 'kind', 'loader-dma');
  // Reversed contributor declaration order is auto-sorted by romStartNumber and produces the exact same group.
  assert.deepStrictEqual(
    active.validateAuxiliaryOwnerGroups([...contributors].reverse(), model),
    active.validateAuxiliaryOwnerGroups(contributors, model)
  );
  check(); active.validateAuxiliaryOwnerGroups(decoders, model);
  return { sharedBootChunks: 'pass', sharedBootNegativeControls: rejected };
}

if (require.main === module) {
  const model = loadAcceptedModel();
  console.log(JSON.stringify({ ...runTests(model), ...runAuxiliaryTests(model), ...runSharedChunkTests() }));
}
module.exports = { runTests, runAuxiliaryTests, runSharedChunkTests };
