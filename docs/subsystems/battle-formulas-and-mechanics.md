# Battle engine formulas, turn resolution, targeting, status effects and recruitment

This guide follows US Rev 0 from squad records to a battle result. For a damage change, start with [power and hit chance](#power-and-hit-chance) and [attack amounts](#attack-amounts). For a spell that picks the wrong actor, follow [target selection](#target-selection) through [target packets](#target-packets) before changing its amount. [Recruitment](#persuasion-and-recruitment) and [soldier promotion](#soldier-promotion) have separate gates. The [modder's cookbook](#modders-cookbook) pairs proposed edits with test cases.

These rules come from the live C, record layouts and normalized retail image checked against the project SHA-256. Examples illustrate the arithmetic. No emulator trace is implied. All offsets are bytes. Numbers are decimal unless prefixed with `0x` or explicitly identified as hex. In formulas `div` truncates toward zero, `trunc` converts a floating result toward zero, and `clamp` includes both ends. Keep float assignments and evaluation order when reproducing a result.

## System architecture and file map
The short names in the first column identify the source file for each rule below. Header names in this table are relative to `include/game/`.

| Key | Live source | Responsibility | Useful headers or records |
| :- | :- | :- | :- |
| Scene | `src/overlays/descriptor_10/battle_scene_state.c` | Scene lifetime, actor reset, pose timing and attack options | `battle_scene.h`, `combat_pose_record.h` |
| Roster | `src/overlays/descriptor_10/battle_roster_setup.c` | Member import, positions, class predicates, soldiers, action limits | `battle_roster_types.h`, `battle_roster_record.h`, `battle_clash.h` |
| Art | `src/overlays/descriptor_10/battle_art_tables.c` | Attack and effect ID conversion, movement and pose tables | `battle_art_lookup.h`, `combat_pose_lookup.h` |
| Lookup | `src/overlays/descriptor_10/battle_lookup_tables_and_utilities.c` | Variation, immunity and combination tables | Local `LookupNode` and `LookupPairNode`, class bits in `character_record.h` |
| Turn | `src/battle/loader_0022a280/battle_turn_resolution.c` | Row order, attack dispatch, hit tests, HP changes and scheduling | `battle_resolution_record.h`, `battle_dispatch_descriptor.h` |
| Rules | `src/battle/loader_0022a280/battle_roster_rules_and_modifiers.c` | Tactics, leader, terrain, class changes, support and alignment | `army_records.h`, `battle_predicates.h`, `battle_clash.h` |
| Power | `src/battle/loader_0022a280/battle_power_and_hit_chance.c` | Attack, defense, accuracy, evasion and hit chance | `class_field_lookups.h`, `equipment_data.h` |
| Amount | `src/battle/loader_0022a280/battle_attack_amount.c` | Resistance, luck, variation, effect arithmetic and caps | Local `BattleActionEntry`, `equipment_data.h` |
| Targets | `src/battle/loader_0022a280/battle_action_targets_and_effects.c` | Patterns, combined power, status protection and class triggers | `battle_dispatch_descriptor.h`, `character_equipment_preview.h` |
| Stream | `src/battle/loader_00213b10/battle_command_stream_and_stat_modifiers.c` | Command insertion and seeking, temporary stat changes | `battle_scene.h`, `character_record.h` |
| Motion | `src/battle/loader_00213b10/battle_movement_timing_and_result_flags.c` | Travel duration and result queries after writeback | `battle_roster_record.h` |
| Contact | `src/battle/loader_00213b10/battle_strike_contact.c` | Queued impacts, reactions, group waits and followups | `battle_callbacks.h`, `battle_record_flag.h` |
| Phases | `src/battle/loader_00213b10/battle_phases_menu_and_recruitment.c` | Menu, persuasion, transfer, results, promotion and regeneration | `battle_recruitment.h`, `battle_scene_steps.h`, `army_records.h` |
| Legion | `src/battle/loader_00213b10/battle_legion_support_and_roster_replacement.c` | Active legions, temporary formations and replacement actors | `army_records.h`, `battle_roster_side_one.h` |

Scene `battle_scene_init` loads Art tables, allocates the scene and places the command stream inside it. Roster builds combatants. Turn simulates actions and writes timed commands. Contact can schedule further commands as effects reach actors. Phases evaluates the outcome and handles roster changes. Compare planned HP, the contact work copy and the saved member separately when debugging an apparent double hit.

### Address guide for modders
Use big-endian reads on a normalized `.z64`. The mapping below is for the unmodified image. Recalculate addresses after moving data. See `config/overlays/us_rev0.json` and `config/matching-c-linkage.json` for the loaded bases.

| Data owner | Convert a loaded address V to a ROM offset |
| :- | :- |
| Descriptor 10 initialized image | `0x1F0A30 + (V - 0x801AD5A0)` |
| Battle loader at `0x213B10` | `0x213B10 + (V - 0x801D0840)` |
| Battle loader at `0x22A280` | `0x22A280 + (V - 0x801E6FB0)` |

For the archive keys below, `resource_dma_read` in `src/boot/tu_0002de50.c` reads the size word at `0x594280 + key` and the payload four bytes later. Offsets inside these resources use the loaded payload or a subtable as their base. Do not apply an overlay conversion to a resource key.

| Archive key | Payload in ROM | Contents and reader |
| :- | :- | :- |
| `0x315736` | `0x8A99BA` | Art `battle_art_load_scene_tables` reads a directory, including speeds at index 1, pose selection at 7 and spacing at 8 |
| `0x31823A` | `0x8AC4BE` | Lookup `battle_load_lookup_tables` loads combination trees, length `0x670` |
| `0x3188AE` | `0x8ACB32` | Same loader, 164 class flag bytes indexed by class ID minus one |
| `0x31D32C` | `0x8B15B0` | Phases persuasion tables, length `0x154` |

### Records and flags
| Location | Fields used in battle |
| :- | :- |
| `g_battle_scene_context`, `BattleSceneContext` | Progress float `+0x1AC`, charge word `+0x1B0`, side zero tactic word `+0x1C0`, 20 roster slots at `+0x1C4` |
| Scene `+0x57E0` | `g_battle_command_stream` points here. `BattleCommandStream` has pass at `+0`, elapsed and time at `+4,+8`, command bytes at `+0x10`, cursor and length at `+0x810,+0x814` |
| Scene `+0x6044` onward | Phase, timer at `+0x6048`, signed scores at `+0x6060,+0x6064`, result code and flags at `+0x6068,+0x606A`, forced mode at `+0x6087` |
| `BattleRosterRecord`, stride `0xF8` | Three primary and three secondary child pointers, then u16 HP, max HP, STR, VIT, INT, MEN, AGI, DEX at `+0x20` through `+0x2E` |
| Actor `+0x30` onward | Luck, level, experience, element, alignment, then four u16 equipment IDs at `+0x36`, fatigue at `+0x3E` and reference alignment at `+0x3F` |
| Actor `+0x40` onward | Flags, float modifier at `+0x44`, primary and secondary class words at `+0x48,+0x4C`, body key, column, row, world X/Y/Z |
| Actor `+0x68` onward | Target word, used and limit at `+0x6C,+0x70`, kind byte at `+0x78`, action ID at `+0x7C`, converted code at `+0x80`, scheduled time at `+0x94`, member ID at `+0xF6` |
| `g_squad_records`, `SquadRecord`, stride `0x19` | Five IDs at `+2`, five positions at `+7`, unity at `+0x0C`, ten squad items at `+0x0D`, tactic at `+0x17`, result input at `+0x18` |

Actor masks belong to `battle_flags`. The clash flags at `0x801976D8`, session halfword at `0x80197B60`, equipment flags and scene result flags are separate.

| Actor mask | Observed use |
| :- | :- |
| `0x0001` | Defeated or inactive. `battle_actor_is_absent_or_has_flag_0` also accepts null |
| `0x0002` | Petrified, imported from persistent status `0x04` |
| `0x0004`, `0x0008`, `0x0010` | Two turn recovery branches and a stat penalty respectively |
| `0x0020` | Included with the previous four status bits in clear mask `0x003E` |
| `0x0100`, `0x0200` | Side one when `0x0100` is set. Leader `0x0200` comes from persistent status `0x02` |
| `0x0400` | Resource variant, initially set with side one |
| `0x0800`, `0x1000`, `0x2000` | Special setup or promotion, exclusion from several scans, saved contact flag for results 13 and 14 respectively |

Below, **restricted** means `battle_get_clash_flag_08` is nonzero or `battle_get_session_flags` returns any nonzero bit. Both getters are in Roster. Clash `0x40` has separate tests.

## Roster, formation and actions
Roster `battle_roster_build_scene_actors` visits side one first if terrain is nonzero, then side zero. Session `0x8000` limits side zero to slot 0. Squad indices below 30 use player rows of `0x38` bytes, others use scenario rows of `0x34`. The shared prefix is `CharacterRecord`.

- Member 0 is empty. IDs 1-99 require HP or a nonzero build selector. If scene `+0x6084` is zero, petrified templates are discarded. Scene initialization sets this byte to one.
- IDs from 100 use soldier pool index `id - 100`. `BattleSoldierPool` has 120 entries. Setup requires nonzero pool HP, uses character row 0 as a template and substitutes the member, HP, maximum and pool status. Keep IDs within 100-219.
- `battle_roster_init_actor_from_army_member` and `battle_roster_init_actor_from_scenario_member` copy stats and initialize both alignment bytes alike. Secondary class 1 starts with zero fatigue.
- `battle_roster_lookup_actor` rejects out-of-range indices and zero primary class words. Scan all 20 slots. A member that fails the HP check can leave a hole. Side one primary `0x87` adds a second actor in the same cell, initially with zero actions and mask `0x1000`.

### Formation and attack limits
Roster `battle_formation_remap_position_by_angle` and the build path map a token 0-8 using the squad angle. Index the following lists by the original token. Each lower bound is inclusive and the upper bound is exclusive.

| Angle | Output tokens in index order | Loaded table |
| :- | :- | :- |
| 0.208 to 0.375 | 6,3,0,7,4,1,8,5,2 | `0x801CFC98` |
| 0.375 to 0.625 | 8,7,6,5,4,3,2,1,0 | `0x801CFCA4` |
| 0.625 to 0.791 | 2,5,8,1,4,7,0,3,6 | `0x801CFCB0` |
| Other | Input unchanged | Also used by ordinary side one primary classes `0x87,0x88,0xA1` |

For output token t, side one uses `(column,row) = (t % 3, t div 3)` and side zero uses `(2 - t % 3, 8 - t div 3)`. World X is `38 * (row - 4)` and Z is `38 * (column - 1)`. `battle_formation_row_to_rank` reads ROM `0x21311C`. Rows 0-8 hold `2,1,0,255,255,255,0,1,2`. Keep ordinary actors out of rows 3-5.

`class_get_row_attack_id` and `class_get_row_attack_count` in `src/engine/class_defaults_and_row_attacks.c` use the low class bytes p and s. Choose p if `class[p].related_class_id == s`, else s. In `CharacterClassRecord` at RAM `0x80187C14`, stride `0x48`, the related byte is `+0x45`. Rank 0, 1 or other selects the front, middle or rear pair at `+0x37,+0x39,+0x3B`. ID comes first, count second. A selected byte of `0xFF` falls back to the same field of class s.

Roster `battle_roster_setup_actor_at_formation_position` sets the base limit and fills empty slots from the four default halfwords at `+0x2E`. A different, already visible same-side leader of secondary class 33 with `flags & 3 == 0` grants `base count + 1`. Setup takes the first leader and does not revisit earlier actors. `battle_actor_apply_class_33_peer_attack_bonus` handles an explicit peer. Scene `battle_scene_reset_actor_actions` restores base counts without repeating that bonus.

### Soldier HP bands
Roster `battle_count_soldiers_from_hp`, `battle_get_soldier_group_hp_capacity` and `battle_actor_limit_hp_gain` share this arithmetic for secondary class 1.

```text
q = max_hp div 3
groups = min(3, ceil(max(hp,0) / q))
cap = max_hp if groups == 3 else groups * q
permitted_gain = min(requested, cap - hp)
```

Other classes use max HP as the cap. With max HP 101, HP 66 fills two groups and allows no healing. HP 67 allows healing to 101. A positive HP soldier needs max HP at least 3 because the count loop repeatedly subtracts q.

## Turn resolution
### Which row acts next
Turn `battle_build_command_stream` loads Lookup data, clears the `0x800` command bytes, resets the pass, waits, result flags, pending state and actor times, then processes any pending opening option. The support mask at stream `+0x82E` is separate.

1. Stop on forced mode or Roster `battle_roster_should_stop_actions`. The latter needs at least one occupied actor with `(flags & 0x1003) == 0` on each side and at least one such actor anywhere with `used < limit` to continue.
2. Turn `battle_build_row_action_order` builds six `BattleResolutionRecord` entries of `0x24` bytes for rows 0,1,2,6,7,8. Admit occupied, undefeated actors with `used == pass` and `used < limit`. Insert by descending raw AGI using strict comparisons into three slots per row.
3. Exclude petrified actors from the score. With zero, one or two qualified actors use 0, AGI or the sum of both AGIs. With three in order a,b,c use `c + ((a + b) >> 1)`. Occupancy still comes from slot 0.
4. Compare only the highest occupied row below 6 and the lowest occupied row from 6 up. The latter wins ties. Move the winner to the front, preserving other rows' relative order. Thus 90,70,40 ties 65,55 at 120.
5. `battle_prioritize_side_one_row` can override this with clash `0x40` and scene `+0x6074`. It promotes the row containing the first side one actor and clears the request. If that actor is missing from the rows, it reduces its used count by one, rebuilds and retries.
6. An empty head advances the pass, tries eligible legion support and rebuilds. Testing the old retry counter of 3 permits four advances. The side one override is outside that retry loop.
7. Try `func_00230A9C` for soldiers, then `battle_try_resolve_combined_row_attack`. If neither succeeds, run `battle_actor_resolve_turn` in slot order. Recheck stopping after a group or each individual.
8. Append `0x41` at `max(0, stream word at +0x828, all scheduled times) + 20`. Free lookup tables and reset playback counters.

### Individual actions
Turn `battle_actor_resolve_turn` ignores null or exhausted actors. Otherwise it increments the wait byte. Spending an action normally emits `0x1C` and increments `actions_used`. Defeat, petrification or a pass mismatch spends one at the latest of the actor time, requested time and stream bound. Recovery for `0x08` then `0x04` takes precedence over the pass check. The persuasion trigger precedes normal attack selection.

Turn `func_0022EF50` gets the class attack for the rank. Secondary `0xA4` uses `D_801CE8F8 % 3` after the individual path increments that byte. Categories outside 3-5 keep their ID and category and store converted code -1. Within 3-5 the following substitutions matter.

- `0x31,0x32` force kind 3. Compare `0x39,0x41,0x49,0x51,0x5D` against a rear-first target using amount flag 2. The first maximum wins. Without a target use `0x39`.
- `0x91` becomes kind 4, ID `0x92 + weapon element` for elements 1-6, else `0x92`.
- For the rest, `attack_resolve_effective_category` in `src/engine/attack_resolution_and_character_growth.c` fills missing gear, adds the actor element to item `0xF3` and prefers a spellbook. IDs `0x2D-0x30` use the element matrix at `0x8018B46C` for elements 1-6. For those four IDs, missing gear, element zero or an element of at least 8 selects the front attack. Element 7 takes priority over the fixed replacements below and maps items `0xF9-0xFC` to `0x63-0x66`. Otherwise IDs `0x33-0x36` become `0x37,0x57,0x59,0x5F`.

Art `battle_attack_id_to_effect_id` and `battle_effect_id_to_attack_id` translate the following inclusive hex ranges in order. Each returns 1 for unmatched input.

| Attack ID | 11-2C | 37-5A | 5B-90 | 92-99 | 9A-9C |
| :- | :- | :- | :- | :- | :- |
| Effect ID | 61-7C | 00-23 | 27-5C | 7D-84 | 24-26 |

Turn sends kind 0 to `battle_actor_resolve_approach_attack`, except secondary classes 10,25,123 use `func_0022C78C` with paired children. Kind 1 goes to `func_0022BFF8`. Other kinds use the packet path `func_0022D14C`. A zero dispatch result resets the target to -1. An ordinary approach with action byte `+2` equal to zero takes a timed animation branch after selecting its target and skips the hit calculation.

## Power and hit chance
### Stats and equipment
Use a for attacker and t for target. Bare stats are current roster values. `B(X)` sums the signed bonuses for stat X from four nonzero equipped IDs. `S(X) = X + B(X)`. Read each term from the actor whose power is being computed. Luck difference `dL = S(luck,a) - S(luck,t)` includes gear.

`EquipmentRecord` in `include/game/equipment_data.h` has stride `0x20` at RAM `0x8018C40C`. Category and element are at `+4,+5`. Bytes `+0x0A` through `+0x10` give STR, INT, AGI, DEX, VIT, MEN and luck in that order. The next seven bytes give physical, air, fire, earth, water, virtue and bane resistance. Growth uses `+0x18,+0x19`, inflict and protect use `+0x1B,+0x1C`.

- In `src/engine/item_and_equipment_queries.c`, `equipment_find_weapon` takes the first category 1-13 or 24. `equipment_find_spellbook` seeks category 23. Item 132 substitutes player record 1's corresponding stat divided by 20 for each of the six main stat bonuses, with byte conversion.
- Physical power uses `W`, the first weapon's STR bonus or zero, and `N`, STR bonuses for slots that fail `equipment_is_weapon`. The N loop can read ID 0 and excludes all weapons. Adding a second weapon does not add a second W.
- `src/engine/class_table_queries.c` supplies the unsigned class bytes below using the related-class choice. Power calls their loaded addresses.

| Symbol | Class offset | Getter | Call in Power |
| :- | :- | :- | :- |
| PA | `+0x3D` | `class_get_physical_attack_coefficient` | `D_8016D2FC` |
| MA | `+0x3E` | `class_get_magic_attack_coefficient` | `D_8016D350` |
| PD | `+0x3F` | `class_get_physical_defense_coefficient` | `D_8016D3A4` |
| MD | `+0x40` | `class_get_magic_defense_coefficient` | `D_8016D3F8` |

### Element, terrain and row modifiers
`attack_get_effective_element` in `src/engine/attack_resolution_and_character_growth.c` uses the attack element unless it is `0xFF` or `0x0F`. Those values request a spellbook for category 3 or a weapon otherwise. Missing gear returns 0. `equipment_get_element` substitutes player record 1's element for equipment byte `0x10`.

Keep the packet's element 8 handling separate. Rules `battle_actor_resolve_equipment_element` tries a book, then a weapon if absent, then the actor element if no item or the result is 8. Amount reads the effective element directly.

| Effective IDs in decimal | Normalized n | Resistance in Amount | Affinity for actor u |
| :- | :- | :- | :- |
| 0 | 0 | Physical | No extra resistance term |
| 1,9,13 | 1 | Air | +4 at u.element 1, -4 at 3 |
| 2,10,14 | 2 | Fire | +4 at 2, -4 at 4 |
| 3,11 | 3 | Earth | +4 at 3, -4 at 1 |
| 4,12 | 4 | Water | +4 at 4, -4 at 2 |
| 5 | 5 | Virtue | `(u.alignment - 50) * 0.1` |
| 6 | 6 | Bane | `(50 - u.alignment) * 0.1` |
| Other | 0 | Zero, including no gear term | Row 0 for power |

Rules `battle_compute_element_affinity_adjustment` uses `g_battle_element_affinity_table[n][u.element]` for n 0-4. ROM `0x239CE4` holds signed rows of five bytes. Other cells within this matrix are zero. For 5 and 6, the three pairs of doubles at ROM `0x239FE0`, `0x23A060` and `0x23A0A8` are all 0.1. Power and Amount also use literal 0.1. Elemental defense can affect both defense power and resistance.

| Term | Rule and data |
| :- | :- |
| Terrain(u) | `m = (terrain & 0x80) ? 15 : terrain`. `g_battle_terrain_movement_modifiers[(u32(movement) - 1) % 7][m % 27]`, signed bytes at ROM `0x239BE0`. Subtraction is unsigned |
| Mode(t) | Rules `battle_compute_terrain_defense_bonus` gives 3 for m 15 or 19 with that side's source bit `0x08`, else 0. Test m before modulo |
| Row(a) | Rules `battle_get_attack_row_modifier` indexes `g_battle_attack_row_modifiers` by attack category and rank. At ROM `0x239D00` categories 0,2,5 read `[5,0,-5]` and 1,3,4 read `[-5,0,5]` |
| Weapon(a) | Rules `battle_get_weapon_attack_element_modifier` uses `D_801F6A44[weapon element][n]`, seven signed columns at ROM `0x239D14`. Rows 1-6 give +2 on equality, -2 for pairs 1/3, 2/4, 5/6 in either order. Other cells in rows 0-6 are zero |
| AttackGear | Rules `battle_compute_class_or_equipment_attack_bonus` gives 5 if t has secondary 56-68 or 164 and a has secondary 20 or any inflict byte with bit `0x01`. Otherwise 0 |
| DefenseGear | Rules `battle_compute_class_or_equipment_defense_bonus` reverses the roles and uses protect bit `0x01` instead |

### Leadership and fatigue
Rules `battle_compute_leader_class_bonus` uses the first leader on the recipient's side. Missing or defeated leader, petrified recipient or no matching class pair returns 0. Both axes use secondary class IDs in hex. Later tests in the switch can still apply when an earlier recipient range misses.

| Leader | 45-4C | 4E-50 | 38-44 | 31,34,35,37 |
| :- | :- | :- | :- | :- |
| 09 | 10 | 10 | 10 | 10 |
| 18,5A | 15 | 10 | 10 | 10 |
| 0A | 0 | 10 | 10 | 10 |
| 19,7B | 0 | 15 | 10 | 10 |
| 0E | 0 | 0 | 10 | 10 |
| 1D | 0 | 0 | 15 | 10 |
| 2B,36 | 0 | 0 | 0 | 10 |
| 74 | 0 | 0 | 0 | 15 |

Power `battle_compute_leader_bonus_after_fatigue` subtracts 0 below 70 fatigue, 5 at 70-79, 18 at 80-89 and 40 from 90. Several callers repeat the thresholds. In the following sums L means add the leader bonus, then subtract that penalty.

```text
Physical = Terrain(a) + affinity(a) + Row(a) + AttackGear + L(a)
Magic    = Terrain(a) + affinity(a) + Weapon(a) + Row(a) + AttackGear + L(a)
Defense  = Terrain(t) + Mode(t) + affinity(t) + DefenseGear + L(t)
Accuracy = L(a)
Evasion  = Terrain(t) + L(t)
```

Rules `battle_compute_physical_attack_modifier` and `battle_compute_target_defense_modifier` implement Physical and Defense. Defense returns zero for a null attacker. Power `battle_compute_magic_attack_modifier`, `battle_compute_accuracy_power` and `battle_compute_evasion_modifier` implement the other three. Edit the active expressions as well as any standalone helpers that repeat them.

### Seven integer scores
All seven functions are in Power. Set `scale(m) = (100.0f + m) / 100.0f`. Evaluate each ratio as a float, multiply successively from left to right, then truncate the final score. Use attacker stats for attacks and accuracy, target stats for defenses and evasion.

| Function | Product before truncation |
| :- | :- |
| `battle_compute_physical_attack_power` | `((PA + W) / 6) * ((STR + N + 50) / 50) * ((S(DEX) + 100) / 100) * scale(Physical)` |
| `battle_compute_dexterity_attack_power` | `((PA + B(DEX)) / 6) * ((DEX + 50) / 50) * ((S(VIT) + 100) / 100) * scale(Physical)` |
| `battle_compute_magic_attack_power` | `((MA + B(INT)) / 6) * ((INT + 50) / 50) * ((S(MEN) + 100) / 100) * scale(Magic)` |
| `battle_compute_physical_defense_power` | `(PD / 20) * ((S(VIT) + 25) / 25) * ((S(STR) + 100) / 100) * scale(Defense)` |
| `battle_compute_magic_defense_power` | `(MD / 20) * ((S(MEN) + 25) / 25) * ((S(INT) + 100) / 100) * scale(Defense)` |
| `battle_compute_accuracy_power` | `(S(DEX) + 50) * ((S(AGI) + 100) / 55) * scale(Accuracy)` |
| `battle_compute_evasion_power` | `(S(AGI) + 50) * ((S(DEX) + 100) / 50) * scale(Evasion)` |

### Hit, critical and displacement
Power `battle_compute_hit_chance` accepts a numerator and denominator. Usually these are accuracy and evasion. Packets can replace the numerator. There is no explicit zero denominator guard.

```text
if (t.flags & 0x0E) != 0 or t.secondary == 1: return 100
chance = trunc((float(numerator) / float(denominator)) * (100 + dL))
if side zero attacks: chance += 10
chance = clamp(chance, 0, 100)
if event flag 0xB2: return 100 for side zero, 0 for side one
return chance
```

The first return bypasses the event override. For example, numerator 80, denominator 100 and equal equipped luck give 90 for side zero and 80 for side one before overrides. The common hit test is strict. With three successive random draws r0,r1,r2, use the unsigned word below.

```text
mixed = ((r0 << 18) & 0x0C000000) | (r1 << 15) | r2
hit = (mixed % 100) < chance
```

Targets `battle_actor_roll_luck_advantage` uses raw roster luck. Set `q = (a.luck - t.luck) div 2 + 5`. If q is positive, test one random draw modulo 100 below q. Otherwise fail without drawing. Direct critical hits double the already capped amount. Equal raw luck gives threshold 5.

Turn `battle_actor_can_shift_back_row` rejects target primary `0x87,0x88,0xA1` or nonzero `D_801936E0`. Let d be +1 on side zero, -1 on side one. Reject the rear edge, an occupied cell immediately behind, or an occupant two rows behind in the same or adjacent column when either actor has size 2. `battle_actor_shift_back_row` adds d to row and `38*d` to world X and present primary child X. Blocking the move preserves the double.

## Attack amounts
Amount `battle_resolve_single_attack_amount` chooses DEX power for kinds 4 and 5, magic for 3 and physical otherwise. `battle_compute_attack_amount` also accepts power supplied by a caller. Magic defense applies only to kind 3.

The resident `AttackRecord` begins at RAM `0x8018AA7C` and has a name pointer. `g_battle_action_table` begins four bytes later at `0x8018AA80`. Both strides are `0x10`. Index from the latter for the following byte offsets. Byte 0 is category and 1 is element.

1. Select the effect from `+4` for primary or `+8` for any nonzero secondary argument. Effect 7 multiplies power by 1.5, effect 8 by 1.6, storing back to float.
2. Compute defense and effective element. For the matching resistance add class byte and signed gear sum. Add target affinity only for the elemental rows above. An unlisted effective ID takes zero resistance.
3. Lookup `battle_roll_bounded_gaussian` retries `trunc((cached Gaussian / 1.5) * limit)` until inside the inclusive signed bounds. Amount uses limit 10, giving factors 0.90 through 1.10. This is a bounded Gaussian draw.

```text
R = clamp(resistance, 0.0, 100.0)
if flags & 1: R = 0
sample = bounded Gaussian integer with limit 10
variation = float((sample + 100) / 100.0)
if flags & 2: variation = 1.0
amount = trunc((power - defense + dL) * (100.0f - R) / 100.0f * variation)
```

Flag 2 still consumes the sample. The integer amount now passes through a second switch on the same effect.

| Effect | Replacement |
| :- | :- |
| 2 | `amount div 2` |
| 3 | `u16(a.hp div 20)` |
| 4 | `t.hp div 2` |
| 5 | `trunc(power / 6.0f)` |
| 6 | Caller supplied `fixed_amount` |
| 9 | `a.hp div 2` |
| 10 | `trunc(amount * 0.8)` |
| Other | Keep the computed integer |

Clamp to 1-9999. Event `0xB2` then returns `clamp(amount * 4,0,9999)` for side zero or zero for side one. At resistance 100 an ordinary result still reaches the minimum of one. HP and fixed replacements can bypass the subtraction entirely.

**Worked hit.** Power 120, defense 40, dL 5, resistance 25 and sample 0 give `trunc(85 * 75 / 100) = 63`. Effect 2 gives 31. A direct critical then gives 62. A missed damage packet with stored amount 31 instead gives 15.

## Target selection
### Candidate lists and tactics
Rules `battle_collect_column_target_candidates` scans the source column, then its neighbors at each row. Retain the first eligible actor per column. Skip missing actors, defeat and `0x1000`. When both neighbors first qualify together, a random low bit of 1 puts column +1 first, 0 puts column -1 first. If an outer column yields no candidates at all, search the far outer column for one. The scan itself relies on row ranges to select a side.

| Rules entry point | Side zero source scans | Side one source scans |
| :- | :- | :- |
| `battle_select_front_row_first_target_index` | 2,1,0 | 6,7,8 |
| `battle_select_kind_1_target_index` | 0,1,2 | 8,7,6 |
| `battle_select_rear_row_first_target_index` | 0,1,2 | 8,7,6 |

Roster `battle_actor_get_targeting_tactic` reads scene `+0x1C0` for side zero or squad `field_17` for side one. The wrappers return -1 for an empty list. Rules `battle_select_candidate_by_targeting_mode` uses the following choices.

| Tactic | Normal choice | Threat-based choice |
| :- | :- | :- |
| 0 | Random index modulo count | Highest threat |
| 1 | First highest current HP | Highest threat |
| 2 | First leader, otherwise random | First leader, otherwise highest threat |
| 3 | First maximum of `battle_resolve_single_attack_amount` with secondary, fixed and flags all zero | Highest threat |

Mode 3 samples variation for each candidate. It does not multiply by hit chance. Rules `battle_select_priority_threat_target_index` and the Targets packet branch for primary effects 8,10,4 use the threat policy. Other tactics return no choice.

Rules `battle_select_highest_threat_candidate` treats the candidate as attacker with a null target in all three power calls.

```text
score = (physical + magic + dexterity) * (limit - used) + 1
if effect != 0 and flags & 0x02: score = 0
if effect == 8  and flags & 0x08: score = 0
if effect == 10 and flags & 0x10: score = 0
if effect == 4  and flags & 0x04: score = 0
```

The best score starts at -9999. Zero remains selectable. On equality the candidate replaces the incumbent if a random low bit is 1. Repeating this for three tied actors favors the last over either earlier actor.

Rules `battle_select_target_by_recoverable_hp_ratio` and the equivalent Targets scan consider the same side, including self. Skip absent, defeated, `0x1000` and secondary classes 45-48. For each candidate use `gain = battle_actor_limit_hp_gain(candidate,999)` and maximize `(100 * gain) div (hp + gain)`. Start at -1 and break ties as for threat. Full HP can win a tie of zeros. There is no local zero divisor guard.

## Target packets
Targets `battle_build_action_target_packet` clears a `BattleDispatchDescriptor` of `0x80` bytes, sets the actor target to -1 and copies action bytes 2-9 to header H0-H7. The descriptor holds ten parallel entries. Count is at `+0x0C`, IDs at `+0x10`, u16 accuracy selectors at `+0x38`, primary results at `+0x4C`, amount selectors at `+0x56`, s16 amounts at `+0x60` and secondary results at `+0x74`.

| Header | What reads it |
| :- | :- |
| H0 | Zero returns immediately. For categories other than 3 map 2,3,4,5,6 to patterns 6,2,12,10,5 respectively. Other nonzero values give 1 |
| H1 | Primary operation, such as damage 1, healing 2 or status 3,4,8,10 |
| H2,H3 | Primary amount effect and special hit or amount rule |
| H4,H5 | Secondary path and operation |
| H6,H7 | Secondary amount effect and secondary test |
| H8 | Computed pattern. For category 3 use Art `func_00201550`, the low nibble of byte 1 in the effect's two-byte row at `0x801CECF0`. `battle_get_resolution_kind` reads byte 0 |

### Choosing a center
Targets `battle_target_to_formation_pos` interprets 0-19 as roster indices. For 20-46 subtract 20 and use remainder and quotient by 3 for column and row. For 47-86 subtract 47 and use divisor 4. IDs from 87 give `(-1,-1)`. Empty positions can appear in effect lists. Amount evaluation skips IDs at least 20.

- Pattern 14 returns the first undefeated same-side actor in roster order. Pattern 12 takes undefeated opponents, skipping those in the source column if `battle_actor_has_clear_front_lane` fails. The test looks for undefeated occupants ahead in that column toward row 6 on side zero or row 2 on side one. Other columns bypass it. Set accuracy selector 1 for equipment category 14 or 15, otherwise 2. Both patterns return before generic expansion.
- For the remaining patterns, effect IDs `0x20-0x23` or `0x67` use recoverable HP with the side argument reversed. Otherwise patterns 5 and 6 go straight to position 24 for a side zero attacker or 42 for side one. The rest use rear-first candidates and the relevant tactic.
- `battle_choose_best_pattern_target` returns -1 for negative input. Patterns 1,2,3,8,9,10 return the actor's cell `p = 20 + 3*row + column`. Patterns 5,6,11,12 return 24 for a nonzero side argument and 42 otherwise.
- For other patterns, walk the `0xFF` terminated list at `D_801F6B80[p-20]` for p below 38 or `D_801F6BCC[p-38]` otherwise. Count eligible occupants, excluding defeat and `0x1000`. For a small-grid cross award 4 for an occupied center and 2 per occupied orthogonal neighbor. A large-grid center scores 3 per occupied cell in its 2 by 2 square, or zero for input code `0x3A`. The first strictly positive maximum wins, else -1.

### Expanding a center
Targets `battle_expand_target_pattern` uses offsets in (column,row) order. The cross at ROM `0x239D64` is `(0,0),(1,0),(-1,0),(0,1),(0,-1)`. The square at `0x239D8C` is `(0,0),(-1,0),(0,-1),(-1,-1)`. The nine cells at `0x239DAC` use the cross then `(1,1),(-1,1),(-1,-1),(1,-1)`.

Append occupied, undefeated cells in that order. The amount selector belongs to the offset, so a gap drops its selector too. Generic appends start with accuracy selector 0.

| Pattern | Shape | Amount selectors in offset order |
| :- | :- | :- |
| 1,8 | Exact cell, retaining the input ID if empty | 0 for 1, 6 for 8 |
| 2 | Cross | 4,8,8,8,8 |
| 3 | Cross | 6,3,3,3,3 |
| 4,7 | Cross for target below 47, square otherwise | 0,9,9,9,9 or 0,0,0,0 |
| 5 | Nine cells | 4,2,2,2,2,7,7,7,7 |
| 6 | Nine cells | 6,5,5,5,5,3,3,3,3 |
| 9,10 | Six draws with replacement from the nine cells | All 0 |
| 11 | Nine cells | All 0 |

For 9 and 10 compact n valid actors first. Draw a remainder modulo `40 + 15*(n - 1)`. Below 40 take entry 0, otherwise take `1 + (remainder - 40) div 15`. With three actors the spans are 40,15,15 out of 70. The first valid actor can be off center. Keep n positive since the first access has no empty-list guard.

Turn `func_0022D14C` additionally separates out movement type 1 targets with `(flags & 0x0E) == 0` for action `0x29`. It compacts the remaining IDs and selectors. This action can continue with an empty retained list.

## Group attacks and packet arithmetic
### Soldiers sharing a target
Turn `func_00230A9C` looks for two or three secondary class 1 actors with low four flags clear, current pass and remaining actions, sharing a valid front-first target. A third excluded actor can take an individual turn before the tactic 1 rejection. The shared target must still be active.

After an initial hit, roll once per populated primary child across participants, each time using the first soldier's accuracy and the target's evasion. Multiply the first soldier's physical power by the float indexed by successes and truncate before calling Amount. No critical double or displacement occurs on this group path. The ordinary approach path uses the same table for its own children after its initial hit and can still roll a critical.

| Successes | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 |
| :- | :- | :- | :- | :- | :- | :- | :- | :- | :- | :- |
| `D_801F68D0` at ROM `0x239BA0` | 0 | 0.6 | 0.8 | 1 | 1.3 | 1.6 | 2 | 2.3 | 2.6 | 3 |

### Combined actions
Turn `battle_try_resolve_combined_row_attack` compares the random remainder modulo 100 with the acting squad's `field_0C`. Equality passes. A zero byte therefore admits residue zero.

1. Require current pass, remaining actions and low four flags clear. Select each action, keeping kind 3 with raw action byte 1 below 7. At least two must qualify and the first one's tactic must differ from 1.
2. Obtain provisional recoverable HP or rear-first targets. A pair must agree. Of three, exactly two matching indices keep that pair. Three distinct targets fall through without a rejection here. Reducing three to two can leave the third pointer populated when all three slots are later passed for amounts.
3. Targets `battle_resolve_combined_action_code` builds five-byte rows of effect ID, group, resolution kind, selection bit and original index. Keep kinds 1,3,5. Sort by kind, apply the kind mask, sort survivors by group and apply the group mask. Bits refer to sorted positions. Each stage needs two survivors.
4. Mark original entries, sort retained effect IDs numerically with Scene `battle_compare_first_byte` and look up the resulting code and pattern. Code `0xFF` fails. Turn converts a valid result back to an attack, copies its header and selects a fresh center.

`func_0025FD00` in `src/overlays/descriptor_12/effect_scene_lifecycle_camera_and_color.c` assigns groups 1-7 to hex ranges 00-07, 08-0F, 10-17, 18-1F, 20-26, 27-2E and 2F-32 respectively. Other inputs give 0.

Lookup reads three big-endian u16 offsets in resource `0x31823A`. Use these roots in **execution order**.

| Reader | Root in payload | Node bytes |
| :- | :- | :- |
| `battle_lookup_combined_attack_kind_mask` | `+0x138` | Key, mask, u16 next |
| `battle_lookup_combined_attack_group_mask` | `+0x008` | Key, mask, u16 next |
| `battle_lookup_combined_attack_code_and_pattern` | `+0x198` | Key, result, pattern, unused here, u16 next |

Scan siblings to a match or key `0xFF`. On a match consume one input and follow next **relative to this root**. Retain the last nonzero mask, initially zero. Result and pattern update independently on bytes other than `0xFF`, starting at `0xFF` and 0. A deeper miss can keep a shorter match. For a data check, sorted codes `[0,0]` follow the result root to `+0x200` in the payload and yield code 1, pattern 2. A third 0 takes the path to `+0x232` and gives code 1, pattern 3.

### Amount and accuracy selectors
Targets `battle_evaluate_combined_attack_amounts` also serves single-source packets. It uses the first actor's kind for **all** participants, DEX for 4 or 5, magic otherwise. Missing partners contribute zero. Let raw powers be x,y,z.

```text
h = max(x,y)
l = min(x,y)
if z <= l:     (A,B,C) = (h,l,z)
else if z > h: (A,B,C) = (z,h,l)
else:          (A,B,C) = (z,l,l)
```

The final assignments in the local swap run even when its last comparison fails. For example `(100,40,70)` becomes `(70,40,40)`. A descending sort changes retail results.

Let `D(v)` mean `battle_compute_attack_amount` using first actor, target, float v, secondary and fixed zero, and flags 1 only for H1 equal to 2. The combined header selects packet behavior, while Amount still reads effects using the first actor's action ID. Store the signed result in `values[i]`.

| Selector | Amount | Selector | Amount |
| :- | :- | :- | :- |
| 0 | `D(A)` | 5 | `D(A + B + C div 2)` |
| 1 | `D(A div 2)` | 6 | `D(A + B + C)` |
| 2 | `D(A + B div 2)` | 7 | `D((A+B) div 2)` |
| 3 | `D((A+B+C) div 2)` | 8 | `D((A+B) div 4)` |
| 4 | `D(A+B)` | 9 | `D(A) div 2` |

Unrecognized selectors yield zero. Selector 9 can produce zero because it halves after clamping. Accuracy uses the integer mean of consecutive present actors starting with the first. Replace input halfword 0 by that mean, 2 by 100, and all other values by zero. These become hit numerators. A numerator of 100 still goes through evasion, luck and side adjustments.

## Status effects and HP resolution
### Four encodings for a status
Lookup `battle_class_has_status_immunity` tests either class at `g_battle_class_status_immunity_table[id - 1]`. Both IDs must be valid and one-based. Targets `battle_compute_unblocked_weapon_inflict_mask` ORs the protect bytes of all nonempty target slots with class-derived protection, then returns `weapon inflict & ~protection`. No weapon gives zero. `battle_effect_passes_protection_check` tests one effect against the same protection and allows unlisted effects.

| Effect | Class test selector | Bit in class resource | Protect or inflict bit | Actor bit | Set / clear commands |
| :- | :- | :- | :- | :- | :- |
| 3 | `0x02` | `0x08` | `0x08` | `0x02` | `0x23 / 0x24` |
| 4 | `0x04` | `0x02` | `0x02` | `0x04` | `0x25 / 0x26` |
| 8 | `0x08` | `0x04` | `0x04` | `0x08` | `0x1A / 0x1B` |
| 10 | `0x10` | `0x01` | `0x20` | `0x10` | `0x27 / 0x28` |

For example, blocking effect 10 on a class uses bit `0x01` of the resource byte. On a piece of equipment use `0x20` at `+0x1C`. Preserve class bits `0x10` and `0x20` used by transformation rules. A weapon with `0x20` alone does not enter Turn's direct `0x0E` infliction switch.

### Direct hits and recovery
Turn `battle_actor_schedule_damage` schedules `0x0C` for a normal hit, `0x32` with displacement, or `0x10` for mode zero on a nonpetrified target. Displacement occurs before the lethal comparison. Reaction delay is offset plus the length of selector `0x11` in hit mode or `0x19` otherwise. Petrification forces delay 6.

- If amount reaches HP, `battle_actor_schedule_defeat` sets HP zero and `flags = (flags & ~0x3E) | 1`. Otherwise subtract HP. Soldiers losing groups use `((1 << old) - 1) XOR ((1 << new) - 1)` as the child mask for commands `0x13,0x15`. Three groups to one removes mask `0x06`.
- Turn `func_0022A964` can first clear actor `0x04` on a nonzero-mode hit with `0x02,0x08` clear and a passing luck check. Then process incoming bits in priority order. A blocked higher bit does not fall through to a lower one.
- Incoming `0x08` requires actor `0x02` clear and writes `(flags & ~0x1C) | 2`. Incoming `0x04` requires `0x0A` clear and writes `(flags & ~0x14) | 8`. Incoming `0x02` requires `0x0E` clear and writes `(flags & ~0x10) | 4`.
- On its own turn, the actor tries `func_0022EC08` for bit `0x08` first, otherwise `func_0022EDD4` for `0x04`. Both spend the action even on recovery. The test is `raw luck >= mixed % 100` using three draws. Zero luck passes on residue zero. Luck 99 passes every residue. Success clears the tested bit and restores any applicable lower-priority pose.

### Packet checks in execution order
Turn `func_0022D14C` and `battle_try_resolve_combined_row_attack` roll with the per-target numerator, then adjust the outcome before applying protection.

1. Single source with H2 = 4 replaces the amount with `clamp(target.hp div 2,1,9999)`. H3 = 9 zeroes the amount for secondary 45-48. H3 = 3 replaces the hit with the inverse of Roster `battle_actor_has_equipment_category_14_or_15`.
2. Combined H3 = 9 clears both amount and hit for secondary 45-48. H3 = 8 rerolls against `(chance * 3) div 4`. A surviving hit on either route must pass H1 protection.
3. H4 = 8 supplies H5 as the extra effect. H7 = 2 enables its test outright, 4 needs a hit and a fresh roll below `chance div 2`, 5 follows the hit, 6 needs a hit and amount at least target HP, 11 needs a hit and a fresh roll below `chance div 4`. Other values leave the test off. Check H5 protection after a successful test.
4. H1 = 1 applies full amount on hit. On failure apply `clamp(amount div 2,1,9999)`, even for an incoming zero. H1 = 2 adds the capped HP gain without requiring a primary hit. The single-source healing branch passes the current extra byte to `func_0022B06C` even when the secondary test failed. Combined healing checks that test.
5. Successful H1 values 8,10,4 set actor masks `0x08,0x10,0x04` respectively. H1 = 3 can change class instead of setting `0x02`. The status operation, contact result kind and command opcode have different numbers.
6. Single source H4 = 11 uses H5 = 1 to damage the source or 2 to heal it. It calls the single amount routine with secondary set and the target and amount left by the loop. It does not sum the packet.

Turn `func_0022B06C` can reject an extra even after its protection test. It clears the supplied code on rejection. Absent or defeated targets reject all except 7.

| Extra | Operation |
| :- | :- |
| 2,7 | Reject 2. Keep 7 only for secondary 45-48 |
| 3,8,4,10 | Reject on actor mask `0x02,0x0A,0x0E,0x1E` respectively. Otherwise OR the matching actor bit. Code 3 queries results, 10 recalculates stats |
| 5,6 | Add or subtract 0.1f from the accumulated modifier |
| 11 | If `flags & 0x3E` is nonzero, clear that mask and recalculate. Otherwise reject |

### Temporary stats
Stream `battle_actor_apply_stat_modifier` reads the original character by side source squad, using row 0 for member IDs at least 100. `battle_actor_increase_stat_modifier` and `battle_actor_decrease_stat_modifier` pass +0.1f and -0.1f. `func_0021D7CC` passes zero to refresh.

```text
stored_float_at_44 += increment
effective = stored_float_at_44
if flags & 0x10: effective = float(effective - 0.1)
value = s16(trunc(base + base * effective))
stat = clamp(value, 0, 999)
luck = clamp(value_from_base_luck, 0, 100)
```

Read the six main bases as signed halfwords. Stacks add against the original stat. Clearing `0x10` removes only the local penalty. A zero refresh retains the accumulated modifier.

## Timing, commands and contact
### Travel and impact markers
Motion `battle_actor_compute_approach_time` and `battle_actor_compute_return_time` truncate XZ distance divided by the corresponding speed. The target variants `battle_actor_compute_target_approach_time` and `battle_actor_compute_target_return_time` first subtract source and target spacing. Target return accepts saved column then row. There is no local negative distance clamp or zero speed guard.

Art `battle_art_get_movement_speed_0` and `battle_art_get_movement_speed_1` use a byte pair per class at directory offset `0x584`, divided by 16.0f. A related primary's non-`0xFF` byte wins, else use secondary. `battle_art_get_source_distance_adjustment` and `battle_art_get_target_distance_adjustment` read the secondary pair at `0xFA0`, indices 0 and 1 respectively. A related pair with both corresponding bytes `0xFF` gives zero.

Art `battle_art_get_action_pose_selector` follows a class offset at directory entry 7 and searches four-byte rows to key `0xFF`. A match returns byte `mode + 1`, a miss `0x28`. Contact `battle_evaluate_playback_length` measures a copy. Scene `func_001F197C` sums script delays, records command 11 markers at `total div 2`, supplies a zero marker if none and terminates the list with -1. Duration is `total div 2`.

Let O be the caller's requested time, G the stream bound at `+0x828`, S and T the source and target scheduled times, A the approach lead and M the first marker. Roster `func_0020BFE4` tests whether the byte at `0x800E9C12` equals 1 for movement timing.

| Turn path | Timing to check |
| :- | :- |
| Ordinary approach | Start at `max(0,O-A,S,T-A,G)` using travel lead. Damage uses the last marker after approach. With movement off, duration becomes 15 and the first marker becomes 10 after counting markers |
| Kind 1 | With movement, start at `max(0,O-M,S,T-M,G)` and hit at start + M + absolute row difference. Otherwise start at `max(0,O,S,G)` and hit 10 later. Amount is computed even on a miss |
| Paired children | Lead combines child 0's first marker and child 1's travel. Child 1 supplies the impact marker. Without movement, lead is zero, duration 20, marker 15 |
| Single packet | Start at `max(0,O-M-A,S,all target times,G)`. With movement off use M = 5, A = 0, duration 0. Kind 5 can move toward row 5 on side zero or 3 on side one |
| Combined packet | First contributor supplies duration and marker, or 10 and 5 with movement off. Start from O minus marker, respecting participant and target times and the stream bound |

On the movement-enabled ordinary path, secondary 71 or 72 subtracts 15 from travel before start selection and adds 5 later. Movement type other than 1 also appends the length of pose 6 after start selection. Use the updated lead for impact. On a miss the ordinary and paired paths can hold the target until at least `impact + 2*first_reaction_length + second_reaction_length`.

### Command bytes
Stream `func_0021CBC4` inserts by absolute time. Each record begins with opcode, wait tag and delay from the preceding event. Equal-time commands follow existing ones. At times 5 and 20, inserting at 12 stores delay 7 and changes the following delay to 8.

- Each full 255 units of residual delay emits `[0x1E,wait,0xFF]`. Fixed lengths come from `0x801E5C70`. `battle_command_next_offset` uses byte 3 plus four for `0x16` and byte 3 directly for `0x38`.
- `battle_command_offset_at_time` and `battle_command_seek_time` consume delays strictly less than remaining time. At equality the cursor stays on the due record. `battle_command_previous_offset` walks forward from zero.
- `0x16` carries size, effect, source IDs, target IDs and one secondary flag per target. Lists end in `0xFF`. Without delay pads the record uses `8 + source_count + 2*target_count` bytes. A normal packet schedules this at impact and `0x1F` results one unit later. `0x20` closes the group after a `0x200` time allowance.
- `0x1F` bytes 3-9 hold actor index, result kind, high and low amount bytes, parameter, group and extra. `0x1C` spends an action. `0x41` ends the stream. The serializer has no local capacity check for its `0x800` bytes.
- Phases `func_002159D0` interrupts at a wait boundary. It can replace three-byte commands with `0x1E` and longer records with `0x38`. Converting `0x16` adds four to its size byte. The final qualifying run begins with a new terminator.

### Strike contact
Contact `battle_consume_strike_contact` saves actor bytes `+0x20` through `+0x47`, uses the wait limit and reloads the queued payload if requested. Decode `amount = (high << 8) + low`. Dispatch by decimal result kind.

| Kind | Contact behavior |
| :- | :- |
| 0,1 | `func_00224004` schedules damage. Kind 1 receives the already reduced amount and no extra |
| 2 | `battle_actor_schedule_healing_contact` emits `0x18` then `0x19` and handles the extra |
| 3,4,7 | Set actor bits `0x08,0x04,0x10` with `0x1A,0x25,0x27` respectively |
| 6,15 | Miss reaction `0x11,0x12` or alternate command `0x36` |
| 11 | `func_00223514` uses `0x0C` with amount sentinel `0xFFFF` before the petrification sequence |
| 13,14 | Damage or status class replacement. Both preserve `0x2000` in the saved flags |

Seek back to stream time, restore the saved actor block, write back, decrement queued and remaining counts. At zero remaining, the first run of `0x1E` pads followed by `0x20` for this group can have its delays cleared. Actor `0xFF` in mode `0x79` can release waits while preserving elapsed time without consuming an actor. `battle_command_clear_pending_source_effect` separately checks the pending source before releasing it.

## Legion support and class changes
### Legion support
Legion `battle_get_active_side_legion_desc` requires side source flag `0x01`. `battle_find_side_legion_desc` searches ten legion rows with bit 0 set, up to five squad IDs each. A missing active formation returns `0xFF` from `battle_get_active_side_legion_formation`.

Rules `battle_count_legion_support_soldiers` requires the legion's first squad to differ from the fighting squad and `abs(double(source.distance)) < 1.2`. The double is at ROM `0x239FA0`. Count groups in the first squad's five member slots only. Require ID at least 100, positive HP and pool status `0x04` clear. Use the player pool on side zero and scenario pool on side one.

Turn checks support on pass advance outside restricted battles. Rules `battle_choose_legion_support_first_side` favors the sole descriptor or compares the two first squads' first members by INT, with ties to side zero. This ordering uses descriptor presence. A second attempt requires both counts positive and continued action.

Turn `battle_schedule_legion_support_attack` rejects a used side bit in `resolution_byte`, zero support or zero undefeated opponents. Set mask `0x01` for side zero or `0x02` for side one. The temporary member 0 uses kind 0 and class pair (1,1)'s front attack.

```text
Q = support groups
N = opponent count
factor = (N + 5) div (2 * N)
scale = trunc(float(factor) * Q / 12.0f)
amount[i] = clamp(scale * single_amount_against_opponent_i, 1, 9999)
```

Factor is 3 for one opponent and 1 for two through five. With Q = 6, scale falls from 1 to 0 between one and two opponents. The minimum still gives one. Turn then sorts **only the target pointers** with `func_002331AC`, ascending rows on side zero and descending on side one. Computed amounts stay in scan order.

Request 1,2,3,4 temporary slots for Q of 1-3,4-6,7-9,10 or more respectively. Emit `0x3B` for up to three soldiers per slot, `0x3C` 45 ticks later and damage after another `trunc(38 * abs(row - 4) / 15.0)` ticks. Rules `battle_actor_scaled_distance_from_center_row` gives 25 ticks for the temporary row -6 or 14.

### Triggered class changes
Targets `battle_find_triggered_class_change` rejects restricted battles and nonzero `D_801936E0`. It scans five unsigned byte rows at `D_801F6A78`, ROM `0x239D48`. Match current secondary and trigger kind, then require both **raw** stat minima.

| From hex | To hex | STR minimum | VIT minimum | Kind |
| :- | :- | :- | :- | :- |
| 4E | 4F | 104 | 129 | 0 |
| 4F | 50 | 144 | 185 | 1 |
| 2D | 2F | 0 | 0 | 2 |
| 2E | 2F | 0 | 0 | 2 |
| 2F | 30 | 0 | 0 | 1 |

Side zero checks each nonzero default of the pair (new,new). An inventory index at least `0x117` aborts before exemptions. A matching old secondary default or actor slot then suffices. Otherwise total must exceed equipped. Failure returns zero immediately. Repeated IDs reserve no stock.

- Ordinary approach requests kind 2 for weapon element 2. Kind 1 and paired-child attacks also try kind 0 when element differs from 2 and the inflict byte equals 8. Those two paths suppress normal weapon infliction on finding a change.
- Single damage packets prioritize extra code 3 for kind 0 before the secondary success check. Otherwise mapped attack element 10 requests kind 1 and 2 requests kind 2. Combined damage uses the latter two tests. Repeated IDs defer the lookup to the last occurrence. Primary status 3 also tries kind 0.
- Rules `battle_roster_change_actor_secondary_class` changes primary too if the old classes matched. It reloads all four defaults for the resulting pair and recomputes the limit without resetting used actions.
- Rules `battle_schedule_and_apply_secondary_class_change` adds pose lengths `0x11` and `0x12`, schedules `0x39` with the first free slot and `0x3A` 35 ticks later, and applies the change immediately. Legion `battle_roster_init_class_change_replacement` copies the actor's stats and position. Its peer bonus call receives the original actor. Preserve a free scene slot.

## Player commands and opening attacks
Phases `battle_set_result_phase` initializes phase 2 at progress 259.0 and zero charges, or three charges with squad item 31. The meter threshold is 260. Phases `func_00215CF0` implements these main choices.

| Choice | Gate and effect |
| :- | :- |
| 0 | With clash `0x40`, decrement one charge and request phase 6 without a positive balance check. Otherwise require a nonzero balance to open tactics. Changing the stored tactic costs one |
| 1 | Require unsigned charges at least 2. Nonzero `D_801936E0` takes a dialog branch. Otherwise spend two, force mode 1 and rebuild |
| 2 | Require unsigned charges at least 3. Confirming an available option stores `0x8000 OR slot` at scene `+0x6076` and clears charges and progress |

Scene `battle_get_enabled_attack_option` and `battle_count_enabled_attack_options` test a signed event flag and availability bit i of `D_801939CC`. The six rows at ROM `0x211D90` have stride 6. In order, byte 0 is 0-5, byte 1 is hex 07,0F,17,1F,26,2E, byte 2 is attack ID hex 3E,46,4E,56,9C,62 and the final halfword is event flag 5-10. Menu navigation can visit a flag-enabled row whose availability bit is clear.

Turn consumes the bit indexed by byte 0 before `func_00232458` runs. That routine uses byte 1 as effect, byte 2 as action, pattern 10 and a temporary player member 1 at column 1, row 7, kind 3. It passes that actor in all three power slots. An empty expansion clears the temporary record without refunding the bit.

## Persuasion and recruitment
### Trigger versus outcome
Phases `battle_get_class_persuasion_values` and its inline counterpart use the second big-endian word of resource `0x31D32C`. The first word serves `func_00214750`. Both offsets are relative to ROM `0x8B15B0`. A miss reads the payload of the terminating `0xFF` key.

| Payload offset | Row format | Fallback |
| :- | :- | :- |
| `+0x08` | Secondary class, comparison value | 255 |
| `+0xC8` | Primary class, HP target H, trigger T, second roll B | 255,255,255 |

Retail primary-class rows are grouped by identical payload. Class IDs here are hex, the other columns decimal.

| Primary classes | H | T | B |
| :- | :- | :- | :- |
| 27-29 | 1 | 30 | 60 |
| 2F | 1 | 0 | 100 |
| 30 | 1 | 50 | 30 |
| 31,4A | 1 | 50 | 20 |
| 32-34 | 0 | 50 | 10 |
| 35 | 1 | 30 | 10 |
| 38-3E,45-49,4B | 1 | 30 | 30 |
| 3F-43 | 1 | 20 | 30 |
| 44,4C | 1 | 20 | 60 |
| 4E-50 | 0 | 0 | 100 |

Phases `battle_actor_can_trigger_persuasion` requires clash `0x40`, an occupied side one actor and `(flags & 0x0F) == 0`. Test `(hp * 100) div max_hp <= T`. On success Turn exhausts undefeated actors, spends one more action on the trigger and sets scene `+0x6088`. At the ordinary phase 1 exit with menu state below 2, that byte requests phase 11 instead of 9. The manual phase 6 choice is separate.

Phases `battle_roll_persuasion_outcome` returns 0 immediately for nonzero `D_801936E0`. Otherwise take the first side zero leader and first side one actor in roster order with low four flags clear. No qualifying target returns 3. This roll does not recheck clash `0x40` or T.

```text
a = leader secondary class, or 0 if absent
x,y = comparison values for a and target secondary class
base = 0 if a == 0
       else 60 if x == 99
       else 80 if x == y
       else 60 if abs(x-y) == 1
       else 30
ratio = float(hp) / max_hp
adjustment = float(abs(double(H - ratio)) * 50.0)
cutoff = float(base + adjustment)
if first random draw % 100 < cutoff: return 0
if fresh random draw % 100 < B: return 2
return 1
```

The double `D_801E6658` is 50.0 at ROM `0x229928`. No cutoff clamp is present. HP uses a **fraction** here. H = 1 rewards missing HP, H = 0 rewards remaining HP. An unmatched primary row with H = 255 produces a cutoff above all ordinary roll residues for HP fractions 0-1.

**Example.** A leader of secondary `0x09` has comparison value 11. A target with both classes `0x45` has value 10 and H,T,B of 1,30,30. At 25/100 HP the trigger passes if otherwise eligible. Base 60 plus 37.5 gives 97.5. First residues 0-97 recruit. Only 98 and 99 reach the second roll, where 0-29 give outcome 2.

### Outcome and transfer
Outcome 0 enters confirmation, transfers the member and sets forced mode 3. Outcome 1 requests phase 11, whose flee sequence sets forced mode 2. Outcome 2 sets scene `+0x6074` for the side one row priority and takes the 20-tick failure path. Outcome 3 takes the 30-tick failure path.

Phases `battle_recruit_side_one_member` searches again with Roster `battle_roster_find_first_side_one`. This search omits the roll's status filter. The actor used for the odds and the actor copied can differ.

1. Choose the first player slot 1-99 with zero primary class. A full table returns 0 and the transfer has no local fallback guard. Clear the destination, copy the scenario member's `0x34` bytes, assign its roster number and insert it in roster order.
2. Snapshot the actor's four actual equipment IDs. Clear a copied slot to zero when the snapshot equals the corresponding default of (secondary,secondary). Otherwise keep the copied scenario value.
3. Process every nonzero snapshot ID, including defaults and duplicates. For an existing entry increment total only below 99, but increment equipped regardless. A miss takes the first empty entry with both counts 1. A full inventory can omit a new entry.
4. `inventory_find_equipment_index` in `src/engine/inventory_and_roster.c` scans `0x116` rows and returns `0x1FF` on failure. Compare intermediate counts with `inventory_recount_equipped` at exit. A stack at (99,99) can temporarily reach (99,100).

## Battle results, alignment and rewards
Motion `battle_write_back_and_query_result_flags` writes members back, reloads story programs, queries with `0x10` and frees the programs. Turn defeat and petrification paths can exhaust undefeated actors on a nonzero low halfword. Targets `battle_actor_matches_result_selector` and Contact `battle_actor_allows_strike_followup` reject any result with bit `0x8000` set, selector zero or a side mismatch. Side zero needs `0x0400` set, side one clear. Selector `0xFF` requires leader, otherwise compare primary low byte via `class_ids_are_equivalent` in `src/engine/event_flags_and_army_rules.c`. A match can schedule pose `0x24`.

Phases `battle_is_special_encounter` rejects restricted battles. Otherwise test the first side one squad member's scenario primary for `0x87`, squad 31 on stages `0x27,0x2D,0x2E,0x2F,0x34,0x3C`, squads 30-34 on stage `0x3B`, or squad 30 on any stage.

Phases `battle_set_result_phase` resolves phase 9 from side zero's perspective. Codes are 0 win, 1 loss, 2 draw. Apply the first matching rule, then the overrides.

1. Special encounter with a side one leader wins if that leader has zero HP or is petrified, else loses.
2. Count occupied slots with `(flags & 0x1003) == 0`. Both empty draws. Only side one empty wins. Only side zero empty loses.
3. Both squads at `field_18 == 7` draw. Only side zero at 7 wins. Only side one at 7 loses.
4. Lower score wins, equal scores draw. Damage playback charges actual HP lost to the **receiving** side.
5. Result flag `0x0400` forces loss. Then forced mode 1 forces loss and 2 or 3 forces win. Phase 9 requests phase 5 for rewards.

### Alignment
Rules `battle_compute_alignment_delta` returns zero for null inputs, restricted battles, side zero squad at least 30, side one attackers, attacker primary `0x51-0x53` or secondary 1 on either actor. Otherwise use the first matching signed pair. If no threshold matches, keep the raw difference.

| Difference | Test thresholds in order | Values in order | ROM |
| :- | :- | :- | :- |
| Attacker minus target alignment | >= 76,51,26,6,1,0,-5,-25,-50,-75,-100 | 5,4,3,2,1,0,-1,-2,-3,-4,-5 | `0x239CA0` |
| Attacker minus target level | <= -51,-26,-11,-4,-1,0,2,9,24,49,100 | 5,4,3,2,1,0,-1,-2,-3,-4,-5 | `0x239CB8` |
| Side mean minus actor alignment | >= 51,21,6,-5,-20,-50,-100 | 3,2,1,0,-1,-2,-3 | `0x239CD4` |

On an eligible kill add the first two values and the tactic adjustment `[-1,0,1,0]` at ROM `0x239CD0`. Clamp the step to -5 through 5, clamp resulting alignment to 0-100 and return new minus old. Turn emits `0x3F` for a nonzero change. Combined attacks visit each selected participant.

Rules `battle_adjust_side_zero_alignments` uses the third row separately during rewards. With the same restricted and squad gates, take the integer mean over all occupied side zero nonsoldiers, including defeated and petrified members. Skip an empty set. Apply the third adjustment only to undefeated, nonpetrified members of that set using the fixed mean, clamping to 0-100.

### Experience and level thresholds
Phase 5 processes alignment, then XP, then levels. Restricted battles skip awards on a nonwinning result. For a side zero squad below 30, the divisor r counts undefeated, nonpetrified side zero actors including soldiers. Only such nonsoldiers below level 99 receive XP. No recipients means no award.

- Start with the levels saved at scene `+0x608E` using count `+0x608D` and size 1. Append side one rows with zero HP and `0x1000` clear using class size.
- For each entry set `weight = max(opponent_level - member_level + 8,1)`. Compute `weight * weight / float(r)`, then multiply by 0.8 for size 0 or 1.5 for size 2. Sum in float. With squad item 29 multiply the sum by 2. If there are entries, round up and clamp to 1-100.
- Add a base of 0 if restricted, otherwise 2 with item 29 or 1 without. Clamp a nonzero total to 1-100. The level step resets experience at 100 or more to zero before calling `character_apply_level_up` in `src/engine/attack_resolution_and_character_growth.c`. Excess XP does not carry.

### Soldier promotion
A phase 9 win increases a player squad's unity by 5 up to 99. Promotion progress additionally requires an undefeated, nonpetrified side zero leader, unrestricted battle, clash `0x40` clear, and no matching legion whose first squad is the fighting squad. This uses the direct Legion search without the active support gate.

Sum groups on undefeated, nonpetrified side zero soldiers. Add twice that sum to the leader's byte `field_37`, or four times with squad item 24. The addition has no cap. Phase 8 separately calls Phases `battle_can_promote_soldier_to_character` without a fresh win test.

1. Reject missing or defeated leader or progress below 100. Write **99 immediately**. Any later rejection leaves 99.
2. Reject restricted battles, clash `0x40`, at least 94 occupied player slots in 1-99, or stage `0x27` with side one squad `0x1F`.
3. Start with leader gender. Squad item 25 toggles its low bit. Zero gives Fighter class 2, otherwise Amazon class 4. For every nonzero default require inventory index below `0x117` and total above equipped. No quantity is reserved.
4. On failure request phase 7. On success `battle_promote_soldier_to_character` takes the first side zero soldier with `0x1003` clear. It creates the new player at **player record 0's level**, inherits the position and marks both actors with `0x0800`.
5. Replace the squad member, convert remaining groups to reserve using capacity for `old groups - 1`, clear old pool HP and status and invalidate the old member with `0xFF`. Reset leader `field_37` to 0. Add 20 to byte `field_36` then replace values at least 100 with 99. Keep a matching soldier, squad slot and free scene slot available.

### Regeneration
Phases `battle_roster_stage_regenerating_members` can reinsert missing zero-HP secondary classes `0x2D-0x30` as defeated actors at their remapped cells. `battle_roster_check_regeneration_conflicts` tests the same cell and, for a live size 2 neighbor, adjacent columns within one row. A live collision or an already marked defeated collision blocks. An unmarked defeated collision gets a mark of 1 at actor `+0x68`. A second probe can therefore change the answer.

Phase 7 bypasses this sequence in restricted battles. A side zero leader with both classes in `0x51-0x53` also blocks entry if at zero HP or petrified. A special encounter skips regeneration if the side one leader is absent, has zero HP or is petrified.

A candidate must be defeated, nonpetrified, unmarked, free of conflicts and on a side that was nonempty before staging. Eligible regeneration adds `max_hp div 30` per tick on ticks 10-49 up to max HP and sets full HP from tick 50.

## Modder's cookbook
Work from a preserved retail baseline. Keep a separate modified build, inspect changed bytes and layout, then compare equivalent battles at the same starting HP, formation, tactic and random state. Check the packet or command bytes as well as the final roster.

| How to edit | Where to change the rule | A useful test |
| :- | :- | :- |
| Increase physical damage only | Power `battle_compute_physical_attack_power`, lower the divisor 6 on PA + W. Changing Rules `battle_compute_physical_attack_modifier` also affects DEX | Compare kind 0 and kind 4 with the same equipment, then check threat ranking |
| Change variation or the minimum | Amount `battle_compute_attack_amount`, change limit 10 or the final clamp. Review both packet miss branches in Turn separately | Test resistance 100, zero power, selector 9, critical doubling and event `0xB2` |
| Cap ordinary hit chance at 95 | Power `battle_compute_hit_chance`, change both the upper comparison and assignment. For evasion scaling adjust `battle_compute_evasion_power` instead | Compare an ordinary target, a soldier and a petrified target. The last two bypass that clamp |
| Change fire affinity | For fire versus element 4, change signed byte at `0x239CE4 + 2*5 + 4`, initially -4. For a weapon interaction use `0x239D14 + weapon_element*7 + 2` | Hold alignment and terrain fixed. Inspect attack modifier, target defense and resistance separately |
| Improve one terrain matchup | Change `0x239BE0 + 27*movement_index + terrain_index`. Movement type 1 on terrain 19 currently gives -5. For the separate +3 change Rules `battle_compute_target_defense_modifier` and `battle_compute_terrain_defense_bonus` | Toggle side source flag `0x08` and compare terrain 19 with a terrain byte whose high bit is set |
| Favor a different target | Rules `battle_select_candidate_by_targeting_mode` for ordinary choices, `battle_select_highest_threat_candidate` for status threat, Targets `battle_choose_best_pattern_target` for area centers | Use equal HP actors with different remaining actions and include a leader outside the chosen column |
| Soften splash damage | Targets `battle_expand_target_pattern` reads the cross selectors for pattern 4 or 7 at ROM `0x239E04`. Changing a 9 to 1 moves halving before defense | Use high defense and compare the center, outer cells and square variant |
| Change status immunity | Lookup `battle_class_has_status_immunity` reads `0x8ACB32 + class_id - 1`. For armor edit `EquipmentRecord.protect` | Try the same status as a weapon and as a packet, then change just the secondary class |
| Raise the chance of combining | Turn `battle_try_resolve_combined_row_attack` for the unity comparison, Phases `battle_set_result_phase` for the win increment | Test equality and tactic 1, then check the two sorted masks |
| Make a class easier to recruit | In Phases `battle_actor_can_trigger_persuasion` change T for the exit trigger. For the first roll tune `func_00214750` or H in `battle_roll_persuasion_outcome`. B affects only failure routing | Test at T and T + 1 percent, both H values and a missing leader |
| Change graduation speed | Phases `battle_set_result_phase` sets earnings. Change the 100 test and 99 fallback together in `battle_can_promote_soldier_to_character`. Mirror class choices in `battle_promote_soldier_to_character` | Compare 93 and 94 occupied slots, items 24 and 25 and a missing default |
| Change permanent growth | `character_apply_level_up` in `src/engine/attack_resolution_and_character_growth.c` adds secondary class growth and `(draw1 % 2) + (draw2 % 2)` independently for max HP and each main stat. Class 1 gets a fixed 1 instead. Level limit 99, stat cap 999, luck from gear only, clamped 0-100 | Compare with `character_init_stats_to_level` for a newly promoted unit. Empty slots can supply defaults |
| Separate equipment growth from battle bonuses | `src/engine/item_and_equipment_queries.c` has `equipment_get_strength_bonus` for battle and `equipment_get_hp_growth_bonus` for growth. Each growth byte packs four two-bit fields from high to low. Byte 0 holds HP, the field read by `func_00045800`, INT, AGI. Byte 1 holds DEX, VIT, MEN, luck | Use a non-132 item and change one field at a time. Check HP and STR together |
| Connect an event to the calendar or chaos frame | In `src/engine/event_flags_and_army_rules.c`, `calendar_record_event_on_current_date` writes the first free ID `0xFF` among 121 rows. `chaos_frame_adjust` adds a signed byte and clamps to 0-100. A script example is `func_00284288` in `src/overlays/descriptor_14/cutscene_script_vm.c`, opcode `0xB6`, signed byte 7 when `D_8018F1A4` is zero | Check the intended story event separately. `calendar_step_stage_clock` in `src/engine/calendar_and_play_time.c` advances the day on clock rollover. Battle alignment alone establishes no calendar or chaos change |

## Known quirks
- **Growth.** `character_apply_level_up` adds `equipment_get_hp_growth_bonus` to both max HP and STR. Bits 5-4 of growth byte 0 are readable through `func_00045800` but are skipped by that pair of additions.
- **Soldier packets.** Turn `func_0022A7B8` compares two group counts both computed after subtracting damage. With stable inputs they agree. Its lethal soldier branch clears six child pointers and returns before the normal result query.
- **Stream edits.** Stream `func_0021D374` adds the removed record's byte 1 to the next byte 1, even though delay is byte 2. Long gaps before `0x16` can include pad bytes in the encoded length. Test gaps 254, 255 and 510.
- **Room for replacements.** A full scene can pass slot 20 to a class-change command. Recruitment can select player slot 0 on exhaustion. Expansion of roster or party sizes needs capacity checks at each producer and consumer.

## Open Unknowns
- The story meaning of event flag `0xB2`, the mode byte `D_801936E0` and the narrative role of the selector at `0x80197B62` remain unresolved. Their branch effects are documented above.
- The visible operations do not establish player-facing labels for actor masks `0x04,0x08,0x10,0x20`, a single meaning for `0x0800`, or the meaning of leader `field_36`. Keep class, equipment and actor bit domains separate.
- Numeric terrain indices, persuasion comparison groups and art directory entries without a traced consumer retain their numeric identities. Power `func_0023683C` compares two bytes separately. No path shown here ties that score to the amount formula.
- The local arrays do not prove all reachable support, queue and free-slot bounds. Test unusual combinations in a modified build before increasing party size, repeated hits or the number of simultaneous replacements.
