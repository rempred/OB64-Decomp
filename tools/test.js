#!/usr/bin/env node
'use strict';

const childProcess = require('child_process');
const fs = require('fs');
const path = require('path');

const ROOT = path.resolve(__dirname, '..');
const ROUTINE_TESTS = [
  ['c-interface-policy', 'tests/c_interface_policy.js'],
  // Synthetic interface fixtures; retained-ROM historical replay remains opt-in.
  ["c-interface-publication","tests/c_interface_publication.js"],
  ["c-interfaces","tests/c_interfaces.js",{"OB64_INTERFACE_REAL_BUILD":""}],
  ["c-interface-scan-seals","tests/c_interface_scan_seals.js"],
  ["c-interface-selected-external","tests/c_interface_selected.js",{"OB64_INTERFACE_INSIDE_ROOT":"0"}],
  ["c-interface-selected-local","tests/c_interface_selected.js",{"OB64_INTERFACE_INSIDE_ROOT":"1"}],
  ['cursor-budget', 'tests/cursor_budget.js'],
  ['declaration-inventory', 'tests/declaration_inventory.js'],
  ['matching-knowledge', 'tests/matching_knowledge.js'],
  ['matching-store-transport', 'tests/matching_store_transport.js'],
  ['matching-private-workspace', 'tests/matching_private_workspace.js'],
  ['matching-watch-batch', 'tests/matching_watch_batch.js'],
  ['matching-candidate-dependencies', 'tests/matching_candidate_dependencies.js'],
  ['matching-candidate-scaling', 'tests/matching_candidate_scaling.js'],
  ['matching-private-input-set', 'tests/matching_private_input_set.js'],
  ['matching-intake-research-inputs', 'tests/matching_intake_research_inputs.js'],
  ['matching-intake-scaling', 'tests/matching_intake_scaling.js'],
  ['matching-input-capture', 'tests/matching_input_capture.js'],
  ['matching-input-runtime', 'tests/matching_input_runtime.js'],
  ['audit-squad-migration', 'tests/audit_squad_migration.js'],
  ['verification-performance', 'tests/verification_performance.js'],
  ['source-policy', 'tests/source_policy.js'],
  ['compilation-input-confinement', 'tests/compilation_input_confinement.js'],
  ['current-metadata-reuse', 'tests/current_metadata_reuse.js'],
  ['local-tools', 'tests/local_tools.js'],
  ['active-targets', 'tests/active_targets.js'],
  ['registered-fixed-entry', 'tests/registered_fixed_entry.js'],
  ['retained-asm-tail', 'tests/retained_asm_tail.js'],
  ['retained-literal-contract', 'tests/retained_literal_contract.js'],
  ['retained-literal-nonboot', 'tests/retained_literal_nonboot.js'],
  ['active-model-sources', 'tests/active_model_sources.js'],
  ['compilation-groups', 'tests/compilation_groups.js'],
  ['owner-function-groups', 'tests/owner_function_groups.js'],
  ['owner-function-readonly-fragments', 'tests/owner_function_readonly_fragments.js'],
  ['mixed-readonly-group', 'tests/mixed_readonly_group.js'],
  ['auxiliary-interior', 'tests/auxiliary_interior.js'],
  ['auxiliary-mixed-rodata', 'tests/auxiliary_mixed_rodata.js'],
  ['auxiliary-projection', 'tests/auxiliary_projection.js'],
  ['auxiliary-partial-final-projection', 'tests/auxiliary_partial_final_projection.js'],
  ['auxiliary-occurrence-projection', 'tests/auxiliary_occurrence_projection.js'],
  ['group-auxiliary-projection', 'tests/group_auxiliary_projection.js'],
  ['group-auxiliary-bundles', 'tests/group_auxiliary_bundles.js'],
  ['paired-owner-projection', 'tests/paired_owner_projection.js'],
  ['single-owner-auxiliary-projection', 'tests/single_owner_auxiliary_projection.js'],
  ['atomic-owner-union', 'tests/atomic_owner_union.js'],
  ['reviewed-local-bodies', 'tests/reviewed_local_bodies.js'],
  ['native-function-projection', 'tests/native_function_projection.js'],
  ['matching-context', 'tests/matching_context.js'],
  ['status-accounting', 'tests/status.js'],
  ['status-command', 'tests/status_command.js'],
  ['source-checkout', 'tests/source_checkout.js'],
  ['matching-priorities', 'tests/matching_priorities.js'],
  ['matching-knowledge-details', 'tests/matching_knowledge_details.js'],
  ['wave-accounting', 'tests/wave_accounting.js'],
  ['emitted-states', 'tests/emitted_states.js'],
  ['diff-exactness', 'tests/diff_exactness.js'],
  ['scratch-retention', 'tests/scratch_retention.js'],
  ['diff-admission', 'tools/tests/diff_admission.js'],
  ['diff-profile', 'tests/diff_profile.js'],
  ['verification-profile', 'tests/verification_profile.js'],
  ['prepared-link-view', 'tests/prepared_link_view.js'],
  ['matching-diagnostics', 'tests/matching_diagnostics.js'],
  ['matching-multi-owner-diagnostic', 'tests/matching_multi_owner_diagnostic.js'],
  ['diff-object-cache', 'tests/diff_object_cache.js'],
  ['diff-preprocess-cache', 'tests/diff_preprocess_cache.js'],
  ['matching-studies', 'tests/matching_studies.js'],
  ['compiler-curriculum', 'tests/compiler_curriculum.js'],
  ['template-reuse', 'tests/template_reuse.js'],
  ['allocator-scheduler-trace', 'tests/allocator_scheduler_trace.js'],
  ['late-jump-provenance', 'tests/late_jump_provenance.js'],
  ['late-jump-trace', 'tests/late_jump_trace.js'],
  ['matching-terminal-tail', 'tests/matching_terminal_tail.js'],
  ['matching-workbench', 'tests/matching_workbench.js'],
  ['scratch-cop1', 'tests/scratch_cop1.js'],
  ['pipeline-ergonomics', 'tests/pipeline_ergonomics.js'],
  ['wave-preflight', 'tests/wave_preflight.js'],
  ['translation-units', 'tests/translation_units.js'],
  ['check-shiftable', 'tests/check_shiftable.js'],
];

function usage() {
  console.log('Usage: node tools/test.js [--list]');
  console.log('Runs the required routine tooling regression suites (not the heavyweight audit).');
}

function main() {
  const args = process.argv.slice(2);
  if (args.length > 1 || (args.length === 1 && !['--help', '-h', '--list'].includes(args[0]))) {
    usage();
    process.exitCode = 2;
    return;
  }
  if (args[0] === '--help' || args[0] === '-h') {
    usage();
    return;
  }
  if (args[0] === '--list') {
    for (const [name, relative] of ROUTINE_TESTS) console.log(`${name}: ${relative}`);
    return;
  }

  const failures = [];
  const startedAt = Date.now();
  for (const [name, relative, environment] of ROUTINE_TESTS) {
    console.log(`\n== ${name} (${relative}) ==`);
    const script = path.join(ROOT, ...relative.split('/'));
    if (!fs.existsSync(script) || !fs.statSync(script).isFile()) {
      const message = `required routine test is missing: ${relative}`;
      console.error(`FAIL: ${message}`);
      failures.push({ name, message });
      continue;
    }
    const result = childProcess.spawnSync(process.execPath, [script], {
      cwd: ROOT,
      env: { ...process.env, ...environment },
      stdio: 'inherit',
      windowsHide: true,
    });
    if (result.error) {
      const message = `could not start: ${result.error.message}`;
      console.error(`FAIL: ${name} ${message}`);
      failures.push({ name, message });
    } else if (result.status !== 0) {
      const message = result.signal
        ? `terminated by signal ${result.signal}`
        : `exited with status ${result.status}`;
      console.error(`FAIL: ${name} ${message}`);
      failures.push({ name, message });
    } else {
      console.log(`PASS: ${name}`);
    }
  }

  const elapsedSeconds = ((Date.now() - startedAt) / 1000).toFixed(1);
  console.log('');
  if (failures.length === 0) {
    console.log(`Routine tooling tests passed: ${ROUTINE_TESTS.length}/${ROUTINE_TESTS.length} suites in ${elapsedSeconds}s`);
    return;
  }
  console.error(`Routine tooling tests failed: ${failures.length}/${ROUTINE_TESTS.length} suites in ${elapsedSeconds}s`);
  for (const failure of failures) console.error(`- ${failure.name}: ${failure.message}`);
  process.exitCode = 1;
}

if (require.main === module) main();

module.exports = { ROUTINE_TESTS };

