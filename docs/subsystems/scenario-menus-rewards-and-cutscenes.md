# Scenario Command Menus, Rewards and Transformations, Paid Recovery, Campaign Presets and the Cutscene Script VM

This guide follows the US Rev 0 code from a player's selection to the data it changes.
Start with the [file map](#system-architecture-and-file-map) for ownership or the [modding recipes](#modders-cookbook) for an edit and its boundary tests.

[Record layouts](#records-and-flags) | [Stage setup](#stage-setup) | [Menus](#stage-map-menus) | [Squad editors](#squad-and-legion-editors) | [Items and recruitment](#items-and-map-rewards) | [Results](#clear-rewards-and-transformations) | [Presets](#campaign-menu-army-presets) | [Recovery](#paid-recovery-and-church-fees) | [Director VM](#cutscene-script-vm)

The rules and examples come from static analysis of the C. Suggested tests are for modified builds.
IDs are decimal unless prefixed with `0x` or labeled hexadecimal. Offsets are in bytes.
Resolve RAM symbols with the correct overlay loaded. Locate the decoded resource before treating a field offset as a patch location.

## System architecture and file map

Descriptor 07 builds command lists and owns the map update loop. Descriptor 09 presents those lists and returns selections.
The selected action can load a scenario overlay that edits the persistent army, its live map units, or both.
For movement, site ownership, encounter generation and victory predicates, see [Stage map, strongholds and AI](stage-map-strongholds-and-ai.md).

Descriptor 17 can construct a complete preset army. A separate opening sequence scores choices in panels called by descriptor 14.
Descriptor 16 borrows a battle roster for paid recovery. The director in descriptor 14 runs word scripts, with individual actor programs covered by [Cutscene animation VM runtime](cutscene-animation-vm-runtime.md).

Each row points to a translation unit in `config/translation-units.json`. Header names are relative to `include/game/`.

| Live source | Read here for | Key headers |
| :--- | :--- | :--- |
| [`src/overlays/descriptor_09/stage_map_squad_summary.c`](../../src/overlays/descriptor_09/stage_map_squad_summary.c) | Squad and legion summaries, carried capacity | [`army_records.h`](../../include/game/army_records.h), [`ovl09_draw.h`](../../include/game/ovl09_draw.h) |
| [`src/overlays/descriptor_09/stage_map_icons_and_stat_previews.c`](../../src/overlays/descriptor_09/stage_map_icons_and_stat_previews.c) | Equipment bonuses and attack and defense previews | [`character_equipment.h`](../../include/game/character_equipment.h), [`character_record.h`](../../include/game/character_record.h) |
| [`src/overlays/descriptor_09/stage_map_character_detail_draw.c`](../../src/overlays/descriptor_09/stage_map_character_detail_draw.c) | HP, alignment, action counts and stat glyphs | [`ovl09_draw.h`](../../include/game/ovl09_draw.h), [`icon_coordinate.h`](../../include/game/icon_coordinate.h) |
| [`src/overlays/descriptor_09/stage_map_command_menu.c`](../../src/overlays/descriptor_09/stage_map_command_menu.c) | Group transitions, command flags and result bytes | [`ovl09_menu.h`](../../include/game/ovl09_menu.h), [`map_unit.h`](../../include/game/map_unit.h) |
| [`src/overlays/descriptor_09/stage_map_unit_and_site_selection.c`](../../src/overlays/descriptor_09/stage_map_unit_and_site_selection.c) | Unit pools, legion ordering, sites and ordered lists | [`ovl09_legion_list.h`](../../include/game/ovl09_legion_list.h), [`selection_display_rows.h`](../../include/game/selection_display_rows.h) |
| [`src/overlays/descriptor_09/stage_map_character_help.c`](../../src/overlays/descriptor_09/stage_map_character_help.c) | Help marker navigation and text keys | [`ovl09_draw.h`](../../include/game/ovl09_draw.h), [`scenario_loader_draw.h`](../../include/game/scenario_loader_draw.h) |
| [`src/overlays/descriptor_09/stage_map_panel_and_cursor_helpers.c`](../../src/overlays/descriptor_09/stage_map_panel_and_cursor_helpers.c) | List scrolling, prompts, markers and clash cleanup | [`scenario_item_views.h`](../../include/game/scenario_item_views.h), [`panel_constructor.h`](../../include/game/panel_constructor.h) |
| [`src/overlays/scenario/loader_00171ea0/stage_site_panel.c`](../../src/overlays/scenario/loader_00171ea0/stage_site_panel.c) | Site image, label, ownership mode and return path | [`scenario_loader_171ea0.h`](../../include/game/scenario_loader_171ea0.h), [`stage_site.h`](../../include/game/stage_site.h) |
| [`src/overlays/scenario/loader_00171ea0/stage_map_site_overview.c`](../../src/overlays/scenario/loader_00171ea0/stage_map_site_overview.c) | Opening and repeat camera tours, messages and delays | [`stage_map_camera.h`](../../include/game/stage_map_camera.h), [`scenario_loader_171ea0.h`](../../include/game/scenario_loader_171ea0.h) |
| [`src/overlays/scenario/loader_0017f9c0/stage_map_clash_preview.c`](../../src/overlays/scenario/loader_0017f9c0/stage_map_clash_preview.c) | Leader names, direction and portrait selection | [`battle_clash.h`](../../include/game/battle_clash.h), [`scenario_17f9c0.h`](../../include/game/scenario_17f9c0.h) |
| [`src/overlays/scenario/loader_0017f9c0/stage_map_clash_transition.c`](../../src/overlays/scenario/loader_0017f9c0/stage_map_clash_transition.c) | Snapshot fragments, alpha and camera restoration | [`scenario_17f9c0.h`](../../include/game/scenario_17f9c0.h), [`camera_f63_view.h`](../../include/game/camera_f63_view.h) |
| [`src/overlays/scenario/loader_00188b60/stage_map_squad_member_panels.c`](../../src/overlays/scenario/loader_00188b60/stage_map_squad_member_panels.c) | Member visibility, action display and fatigue scaling | [`scenario_188b60.h`](../../include/game/scenario_188b60.h), [`character_display_members.h`](../../include/game/character_display_members.h) |
| [`src/overlays/scenario/loader_00188b60/stage_map_site_legion_editor.c`](../../src/overlays/scenario/loader_00188b60/stage_map_site_legion_editor.c) | Adding, replacing and removing follower squads | [`scenario_188b60.h`](../../include/game/scenario_188b60.h), [`stage_map_command_data.h`](../../include/game/stage_map_command_data.h) |
| [`src/overlays/scenario/loader_0018f100/scenario_squad_formation_editor.c`](../../src/overlays/scenario/loader_0018f100/scenario_squad_formation_editor.c) | Nine cells, size checks and position swaps | [`scenario_18f100_panels.h`](../../include/game/scenario_18f100_panels.h), [`army_records.h`](../../include/game/army_records.h) |
| [`src/overlays/scenario/loader_0018f100/scenario_squad_strategy_menu.c`](../../src/overlays/scenario/loader_0018f100/scenario_squad_strategy_menu.c) | Four strategies and the committed row marker | [`scenario_18f100_panels.h`](../../include/game/scenario_18f100_panels.h), [`dialogue_text.h`](../../include/game/dialogue_text.h) |
| [`src/overlays/scenario/loader_0018f100/scenario_site_item_exchange.c`](../../src/overlays/scenario/loader_0018f100/scenario_site_item_exchange.c) | Partner selection, carried slots and animated swaps | [`scenario_18f100_slots.h`](../../include/game/scenario_18f100_slots.h), [`scenario_item_views.h`](../../include/game/scenario_item_views.h) |
| [`src/overlays/scenario/loader_00195410/scenario_stage_setup.c`](../../src/overlays/scenario/loader_00195410/scenario_stage_setup.c) | Stage sections, placements, template expansion and presets | [`character_template.h`](../../include/game/character_template.h), [`map_unit.h`](../../include/game/map_unit.h) |
| [`src/overlays/scenario/loader_0019c760/scenario_site_member_exchange.c`](../../src/overlays/scenario/loader_0019c760/scenario_site_member_exchange.c) | Two squads, temporary cells and membership changes | [`scenario_19c760.h`](../../include/game/scenario_19c760.h), [`army_records.h`](../../include/game/army_records.h) |
| [`src/overlays/scenario/loader_001a4c10/scenario_options_menu.c`](../../src/overlays/scenario/loader_001a4c10/scenario_options_menu.c) | Setting encodings, reset and marker availability | [`cold_boot_loader_options.h`](../../include/game/cold_boot_loader_options.h), [`scenario_loader_1a4c10.h`](../../include/game/scenario_loader_1a4c10.h) |
| [`src/overlays/scenario/loader_001a4c10/scenario_legion_slot_order.c`](../../src/overlays/scenario/loader_001a4c10/scenario_legion_slot_order.c) | Reordering linked squads within two columns | [`scenario_loader_1a4c10.h`](../../include/game/scenario_loader_1a4c10.h), [`map_unit.h`](../../include/game/map_unit.h) |
| [`src/overlays/scenario/loader_001a4c10/scenario_squad_leader_selection.c`](../../src/overlays/scenario/loader_001a4c10/scenario_squad_leader_selection.c) | Leadership tests, status bits and slot zero | [`class_field_lookups.h`](../../include/game/class_field_lookups.h), [`character_record.h`](../../include/game/character_record.h) |
| [`src/overlays/scenario/loader_001a9290/scenario_item_use_and_map_rewards.c`](../../src/overlays/scenario/loader_001a9290/scenario_item_use_and_map_rewards.c) | Item targeting, payment, pickups and recruits | [`scenario_1a9290.h`](../../include/game/scenario_1a9290.h), [`scenario_item_views.h`](../../include/game/scenario_item_views.h) |
| [`src/overlays/scenario/loader_001a9290/scenario_item_effect_display.c`](../../src/overlays/scenario/loader_001a9290/scenario_item_effect_display.c) | Paired sprite and value animation tracks | [`scenario_item_effect.h`](../../include/game/scenario_item_effect.h), [`scenario_1a9290.h`](../../include/game/scenario_1a9290.h) |
| [`src/overlays/scenario/loader_001b2670/scenario_end_results_and_transformations.c`](../../src/overlays/scenario/loader_001b2670/scenario_end_results_and_transformations.c) | Results clock, undead HP and fallen character rolls | [`scenario_1b_scene.h`](../../include/game/scenario_1b_scene.h), [`character_equipment_preview.h`](../../include/game/character_equipment_preview.h) |
| [`src/overlays/scenario/loader_001b2670/scenario_end_reward_sprites.c`](../../src/overlays/scenario/loader_001b2670/scenario_end_reward_sprites.c) | Soldier sprite pages, frames and draw strips | [`scenario_1b_sprite.h`](../../include/game/scenario_1b_sprite.h), [`scenario_1b_scene.h`](../../include/game/scenario_1b_scene.h) |
| [`src/overlays/descriptor_17/campaign_menu_scene.c`](../../src/overlays/descriptor_17/campaign_menu_scene.c) | Menu resources, saved options and entry selection | [`ovl_17_records.h`](../../include/game/ovl_17_records.h), [`boot_mode_message_fields.h`](../../include/game/boot_mode_message_fields.h) |
| [`src/overlays/descriptor_17/campaign_menu_army_presets.c`](../../src/overlays/descriptor_17/campaign_menu_army_presets.c) | Roster reset, stock, squads and preset legions | [`ovl_17_records.h`](../../include/game/ovl_17_records.h), [`army_records.h`](../../include/game/army_records.h) |
| [`src/overlays/descriptor_16/shop_recovery_scene.c`](../../src/overlays/descriptor_16/shop_recovery_scene.c) | Patient roster, price, debit and treatment | [`ovl16_task.h`](../../include/game/ovl16_task.h), [`ovl16_members.h`](../../include/game/ovl16_members.h) |
| [`src/overlays/descriptor_16/shop_recovery_menu.c`](../../src/overlays/descriptor_16/shop_recovery_menu.c) | Marked slots, affordability and confirmation | [`ovl16_list.h`](../../include/game/ovl16_list.h), [`ovl16_callbacks.h`](../../include/game/ovl16_callbacks.h) |
| [`src/overlays/descriptor_16/shop_recovery_view.c`](../../src/overlays/descriptor_16/shop_recovery_view.c) | Scroll task and scene view timing | [`dispatch_view.h`](../../include/game/dispatch_view.h), [`ovl16_task.h`](../../include/game/ovl16_task.h) |
| [`src/overlays/descriptor_14/cutscene_scene_slots.c`](../../src/overlays/descriptor_14/cutscene_scene_slots.c) | Trailer routing and scene lifecycle callbacks | [`ovl14_scene.h`](../../include/game/ovl14_scene.h), [`ovl14_slot_callbacks.h`](../../include/game/ovl14_slot_callbacks.h) |
| [`src/overlays/descriptor_14/cutscene_audio_and_script_timer.c`](../../src/overlays/descriptor_14/cutscene_audio_and_script_timer.c) | Sound routing, gain ramps and elapsed ticks | [`cutscene_audio_envelope.h`](../../include/game/cutscene_audio_envelope.h), [`sound_channel.h`](../../include/game/sound_channel.h) |
| [`src/overlays/descriptor_14/cutscene_scene_helpers.c`](../../src/overlays/descriptor_14/cutscene_scene_helpers.c) | Panel status, release, actor names and fades | [`cutscene_scene.h`](../../include/game/cutscene_scene.h), [`cutscene_panels.h`](../../include/game/cutscene_panels.h) |
| [`src/overlays/descriptor_14/cutscene_script_vm.c`](../../src/overlays/descriptor_14/cutscene_script_vm.c) | Stream loading, opcode switch, branches and snapshots | [`cutscene_scene.h`](../../include/game/cutscene_scene.h), [`cutscene_dialogue_handlers.h`](../../include/game/cutscene_dialogue_handlers.h) |

## Records and flags

A **slot** is an array index. A **number** is the stored display number. A **cell** is a formation position.
The leader occupies member slot 0 even in cell 7. A legion anchor is a whole squad at legion slot 0.

| Record or view | Stride | Fields used by these overlays |
| :--- | :--- | :--- |
| `SquadRecord` | `0x19` | Number +0, flags +1, five IDs +2, five positions +7, `field_0C` +0x0C, ten carried bytes +0x0D, strategy +0x17, movement +0x18 |
| `LegionRecord` | `0x0B` | Number +0, flags +1, five squad indices +2, formation +8, movement +9, `field_0A` +0x0A |
| `MapUnit` | `0xC0` | Flags +0, squad +4, XYZ +8, destination +0x4C, movement +0x70, location +0x74, requests +0x78, first argument +0x7C, ESET node +0xBA |
| `CharacterRecord` | `0x34` | Primary/secondary +0x11/+0x12, level +0x13, gender +0x14, max/current HP +0x16/+0x18, element/alignment +0x1A/+0x1B |
| Remaining character fields | Same row | STR, VIT, INT, MEN, AGI, DEX halfwords +0x1C to +0x26, luck +0x28, four gear halfwords +0x2A to +0x30, fatigue/status +0x32/+0x33 |
| `CharacterRecord56` | `0x38` | Player row with the same prefix, `field_34` +0x34, experience +0x35 and two more bytes |
| `CharacterClassRecord` | `0x48` | Size +4, leadership +6, movement +0x2C, four defaults +0x2E to +0x34, attack ID/count pairs +0x37 to +0x3C, related class +0x45, capacity +0x47 |
| `BattleSoldierPool` | `0x16C` | Total/reserve +0/+1, common max HP +2, 120 HP halfwords +4, 120 status bytes +0xF4 |
| `InventoryEntry` | 4 | Gear ID halfword +0, equipped +2, total +3. Ordinary stock uses the same offsets for ID, carried and total |
| Full site at `D_801951B0` | `0x24` | Name +0, occupant count +0x15, member pointer +0x18, flags +0x1C, rate +0x1E, base +0x20 |
| `StageSiteRecord` at `0x801951CC` | `0x24` | Same site viewed from flags +0, rate +2, base +4 |
| `ScenarioCursor` | `0x0A` | Signed selection, first visible, window size and inclusive last index at +0/+2/+4/+6, extra halfword +8 |

`D_801971F2` starts at the member array, two bytes into a squad. Its +0x0A is the full row's +0x0C.
Use the full row for item bounds. The shifted `ScenarioGroup` and `DisplayGroupRecord` declarations name only eight item bytes.
Member ID 0 is vacant, 1 to 99 index characters, 100 to 219 select soldier index `id - 100`. Legion vacancy is `0xFF`.

| Owner | Masks or keys | Interpretation in these paths |
| :--- | :--- | :--- |
| Unit flags | `0x01`, `0x02`, `0x08`, `0x10` | Active, route bit, player side, wakeable |
| Unit flags | `0x40`, `0x80` | Legion membership and anchor. The anchor can carry both bits |
| Unit flags | `0x20000`, `0x01000000` | Camp test in command building and clash mark used for visibility and recruiting |
| Squad flags | `0x01`, `0x02`, `0x04`, `0x80` | Enabled, anchor, deployed, scenario side |
| Character status | `0x02`, `0x04` | Squad leader and petrified |
| Site flags | `0x01`, `0x02`, `0x04`, `0x10` | Listed, qualifying player control, opposing control, HQ |
| Stage flags | `D_80197168` | Stage-local conditions, including `0x11` and `0x22` |
| Command blocks | `D_80197AE7` | Set bits prevent flagged rows from confirming |
| Pickup bits | `D_80196A38` | 32 bytes shared by contact pickups and item 22 |
| Campaign flags | `g_event_flags` at `0x80193686` | Story and director tests, including the director's `0xAA` bias |

For a nonnegative bit number `b`, use byte `floor(b / 8)` and mask `1 << (b % 8)` in the appropriate array.
A stage flag, a pickup bit and an event flag with the same number can all have different values.

## Stage setup

In `scenario_stage_setup.c`, `func_001960A8` gets the stage header from the pointer table at `0x800E7A90` indexed by `D_800E7AC6[0]`.
Its first four signed halfwords are offsets from that header. Zero means absent. The loader visits sections 0, 3, 2, then 1.
Use a fresh stage entry for tests. A same-stage restore can bypass this initialization.

| Section | Decoded payload | What changes |
| :--- | :--- | :--- |
| 0 | Seven bytes | Level, victory mode, defeat mode, start hour/minute, deadline hour/minute. Deadline hour 0 becomes `0xFF`. Also triggers the pickup load |
| 3 | Count, then `0x0A` bytes per condition | Count at `D_801F0E18` and rows at `D_801F0E19`. Presence clears `D_801F0EBA` |
| 2 | Count, then `0x12` bytes per node | ESET rows at `D_801F0EBE`. The copy leaves unfilled rows alone |
| 1 | Count, then `0x12` bytes per placement | Template expansion and legion assembly. Stage flag `0x11` forces the placement count to zero |

Missing section 0 sets level 1 in this branch. It does not initialize all the other fields to defaults.
The suspend layout has 16 rows each for nodes and conditions. Keep the copy counts within those limits.
See [ESET and mission outcomes](stage-map-strongholds-and-ai.md#eset-ai-pursuit-and-supplies) for how the map consumes the data.

### Placement and template formats

Offsets below start at the **full placement row**. The local `ScenarioPlacement` pointer starts two bytes later.

| Offset | Data and conversion |
| :--- | :--- |
| +0, +1 | Legion group, formation on the first row. Group 0 means independent |
| +2 | Raw squad byte. Pass it to `func_001957D0` before clearing bit `0x80`. The low seven bits must index 0 to 49 |
| +3, +4 | Big-endian template number, one based. Read `0x021AE74C` bank 0 at `(number - 1) * 0x23` |
| +5, +6 | X, Z. If Z is zero use site selector `X - 1`. Otherwise interpolate each bound as `min + (max - min) * byte / 256` |
| +7 | Facing code. Values 1 to 8 give turns `0.75, 0.875, 0, 0.125, 0.25, 0.375, 0.5, 0.625` |
| +8, +9 | `MapUnit` bytes +0xBA and +0xBB |
| +0x0A, +0x0B | Strategy plus one and initial squad `field_0C`. Encode choices 0 to 3 as 1 to 4 |
| +0x0C to +0x0E | For slots 30 and above, a nonzero tag sets bit 15 of the following big-endian drop ID |
| +0x0F to +0x11 | Three carried item pattern selectors |

The raw slot range 30 to 127 sets squad flags `0x81`. Other raw values give `0x01`.
Character storage still uses the scenario bank for masked indices 30 and above. For example, `0x9E` creates slot 30 with player-side flags.
Four stage/template pairs force the high bit before creation, `(0x15,0x1D6)`, `(0x1B,0x15E)`, `(0x2A,0x174)` and `(4,0x205)`.

`CharacterTemplate` is packed. Each group starts with class, level offset and two big-endian equipment halfwords.
The main group at +0 has one cell at +6. Extra groups at +7 and +0x10 have up to three cells at +0x0D and +0x16 respectively.
Extra class 0 skips that group. A zero cell stops its list. Extra class 1 allocates soldiers. Other entries allocate characters.
Use unique cell bytes 1 to 9. The builder subtracts one and has only five member slots across all groups.
A sixth ID would overwrite position zero. A full character or soldier bank also lacks a safe spare slot.

`func_0019554C` chooses the related class as secondary, falling back to primary when it is zero.
It narrows the base level plus offset to a byte before stat generation. The two equipment overrides follow growth.
`scenario_apply_equipment_category_override` checks nonzero class defaults in slot order, writing the first matching category.
A second override of the same category can replace the first. Main and additional characters receive status `0x82` and `0x80` respectively.

Keep each legion contiguous and within five links. The first row supplies the position for its run and becomes the anchor.
A zero group resets coordinate sharing but does not forget the last nonzero group in the later link pass.
The normal link search uses rows 1 to 9. Group 4 on stages `0x40` and `0x42` goes to row 0.
Stages `0x3F` to `0x42` also clear player army and inventory data during setup and have separate initial stock logic when section 1 exists.
Test those stages separately from a normal campaign army.

### Carried item patterns

`stage_map_calc_squad_item_capacity` adds the class capacity for each character and one for each soldier. Empty slots add zero.
The sum has no clamp to the ten stored bytes. Keep it within 1 to 10 for an interactive exchange.
`scenario_init_squad_items_from_presets` cycles the three phases below, checking capacity after each whole pattern.
Digits denote single item bytes. Zeros occupy space in the pattern before packing.

| Phase | Selector and emitted bytes |
| :--- | :--- |
| 0 | 1 gives `10000`, 2 gives `1100`, 3 gives `112000`, 4 gives `2200`, 5 gives `223000`, 6 gives `3300` |
| 1 | 1 gives `44`, 2 gives `45`, 3 gives `55` |
| 2 | 1 gives `6`, 2 gives `66` |

Only the first capacity bytes participate. Pack nonzero IDs in ascending order and credit player stock in mode 1.
With capacity 8 and `(3,2,2)`, construction stops at `11200045`. The pack begins `1,1,2,4,5`.
Three zeros leave it empty. For positive capacity, a nonzero triple with no recognized selector cannot advance the loop.

## Stage map menus

### From a command template to a callback

The outer builders live in [stage_map_commands_and_routes.c](../../src/overlays/descriptor_07/stage_map_commands_and_routes.c).
`stage_map_update_main_command_menu` uses `D_801E8FC8` on stages `0x3F` to `0x42`.
Otherwise stage flag `0x11` selects `D_801E8FEC` when set or `D_801E8FA4` when clear.
Command `0x29` requires at least one campaign event flag from 5 through 10. The builder renumbers the admitted rows.

`stage_map_update_unit_command_menu` selects by `D_801F0FE1`. Mode 8 uses the main list choice. Mode 7 substitutes a fixed table after building.
Command 10 adds a solo row and tests for a populated route, using the lead for a legion. Command 11 excludes effective squad 0.
The builder omits 12 and 13 and suppresses 18 under unit mask `0x20000`. Template 39 is the insertion point for site actions.

1. Require no route bit, a living first character without petrification, a valid site and no `0x20000`.
   A linked squad takes the anchor's location and needs its route bit clear too.
2. Another active, wakeable, unrouted squad at that effective site can add two exchange rows. An anchor can get another row with a solo or same-legion companion.
   On the restricted stage branch, missing site side bits `0x06` or a missing companion can leave a disabled row. The latter sets stage flag 30.
3. Site mask `0x100` takes priority over `0x200` for the service row. Revisit the saved return position after changing the number of rows.

`stage_map_open_command_menu` passes the rows to descriptor 09. Each `MenuEntry` occupies `0x24` bytes.
The word at +0 is the absolute index named `end`. A value of -1 ends the table.
Group, next, previous and flag are at +8, +0x0C, +0x10 and +0x14. The builder's callback is at +0x18 and the help key at +0x22.

- `stage_map_update_command_menu` fades in, accepts input, then fades out and publishes. Help mask `0x1000` opens panel `0x300`, which blocks ordinary input.
- Confirm `0x8000` checks `func_0005c140`. Flag -1 always passes. Other flags need a clear block bit. A permitted `next` of -1 finishes, otherwise the menu opens a child.
- Back `0x4000` follows the previous group or cancels at the root. The reverse search stops at the first link to the departing group. Keep backlinks unambiguous.
- Read `D_80214EB9` in order. `0xFF` cancels, bit `0x80` means pending, otherwise dispatch the indexed row. With `returning` clear, `D_80214EB8` also supplies the position within the group.
- Entering group 4 selects `legion.formation - 1`. `stage_map_set_legion_formation_and_reopen_menu` stores the chosen position plus one.

`stage_map_count_command_group_entries` counts the terminator if its group matches.
`stage_map_get_command_group_selection` searches by ordinal without testing for the terminator.
Keep it outside visible groups, provide every reachable ordinal and respect `saved[5]` when assigning transitions.

### Choosing a unit or site

`stage_map_open_unit_and_site_list` and `stage_map_open_ordered_selection_list` reject a busy chooser.
After a successful open, wait for `D_80213780` to become nonzero before reading kind `D_80213781` and result `D_80213782`.
Cancel from the main list writes `0xFF` to both. `D_80213783` is a temporary preview, cleared on close.

| Page | Rows and confirmation | Preview |
| :--- | :--- | :--- |
| 0 and 2 | First and second unit pools. Kind 0 returns the map slot | Slot with `0x40` set |
| 1 | Enabled sites. Kind 1 returns the site ordinal. An occupant returns kind 0 and its map slot | Site ordinal with `0x80` set, or unit preview |
| 3 | Caller-ordered squads and optional final site. Unit lookup uses the stored squad number. The final site returns a nonzero kind and result 0 | Unit preview or `D_801F0BA8` with `0x80` set |

`stage_map_build_selection_unit_list` requires all bits of `0x31` and neither bit of `0x1800`.
The name scan looks for an ID below 100 with leader status `0x02`. Keep one valid leader per admitted squad.
Player-side units enter the first pool, including slots 30 and up that read scenario names. The other pool initially starts at row 30.
Sorting uses `g_army_squad_order`. `stage_map_build_selection_legion_list` matches side-tagged squad numbers and groups followers behind their anchor.
A missing anchor flag on a declared lead enters a diagnostic loop.

`stage_map_build_selection_site_list` retains enabled empty sites. Occupants must match a unit row.
The main window holds six rows, the occupant window four. Back from the sublist returns to the site.
`stage_map_update_list_cursor` uses `0x800/0x400` for a step, `0x02/0x01` for a page and `0x08/0x04` to shift the view. Vertical steps stop at the ends.
For page 3, supply a signed word list ending in a negative value. The ordinary unit filter is bypassed.
A `0xFE` separator consumes a row. Navigation skips one at a time. Keep separators isolated and restore onto a real entry.
Confirmation finds the first enabled squad with the matching low seven number bits, ignoring side. A miss reaches index 50.

### What the player sees

`stage_map_update_squad_summary_panels` follows `D_80214E90`. The lower panel is `D_80214EB0` and the optional legion panel is `D_80214EB4`.
`stage_map_draw_squad_member_panel` draws from the player bank below index 30 and the scenario bank above it.
Player-side units get details. For other units the setup samples clash bit `0x01000000` or stage flag `0x1C`.
Hidden detail suppresses numeric HP and action information while the sprite and class label still draw.
Soldier stats use row 0 and soldier HP/status use the individual pool slot.

Cells 0 to 2, 3 to 5 and 6 to 8 select rear, middle and front attack rows 2, 1 and 0.
For a qualifying attack, category 3 selects magic, 4 and 5 dexterity, and the rest physical.
The panel adds one attack for a nonzero member slot when the leader is alive, unpetrified and has secondary class `0x21`.
The member exchange comparison uses its own leader test and omits that health check.

For the three power previews let `B[i]` be the equipment bonus and `A` the corresponding class attack coefficient.
Compute `q = u16((A + b) / 20 * (x + 50) / 50 * (y + 100) / 100)` in single precision, then `u16(q * rowFactor)`.

| Helper | b | x | y | Row table |
| :--- | :--- | :--- | :--- | :--- |
| `stage_map_calc_preview_physical_attack_power` | `B[0]` | STR | `DEX + B[5]` | `D_80214CC4` |
| `stage_map_calc_preview_dexterity_attack_power` | `B[0]` | DEX | `VIT + B[5]` | `D_80214CC4` |
| `stage_map_calc_preview_magic_attack_power` | `B[2]` | INT | `MEN + B[3]` | `D_80214CD0` |

The member panel scales attack and defense after the helper returns. Character fatigue below 70, 70 to 79, 80 to 89 and 90 or more gives factors 1, 0.8, 0.75 and 0.5.
Soldiers use 1. Truncate and cap at 999. A raw 101 at fatigue 80 displays 75. These formulas describe previews.
`stage_map_update_character_help_cursor` follows `D_80213EA0` marker lists. Each `0x0A` byte marker has X/Y halfwords, right/left/down/up indices and flags.
When moving a hotspot, retest links in both directions, including the layout without a leadership icon.

### Sites, overview and clash

- `stage_site_update_panel` uses mode 0 for neither side bit, 1 for `0x02` and 2 otherwise. `stage_site_draw_panel_image` chooses icon 20 for `0x100` ahead of 21 for `0x200`.
  Map state `0x1A` and the six stages listed under [item 22](#item-22-and-buried-treasure) suppress the service icon and numeric rows.
- `stage_map_update_site_overview` moves to the first target and then the first HQ. Supply a site with `0x10`.
  A deadline selects message `0x29`. Without one, stage 4 selects `0x74`. The repeat tour skips the opening lighting change.
  The descriptor 18 table script waits for map state `0x1A` and phases 2 or 4 for operands 0 or 1. Keep those phases reachable.
- `stage_map_init_clash_preview_once` creates two leader panels. On stage `0x26`, side 1 squad 30 uses a substitute label while its clash mark is clear.
  `stage_map_load_clash_leader_portraits` has a special side 1 primary class `0x87` branch, with a 48 by 40 image in place of 32 by 32.
  `stage_map_release_clash_panels` releases the buffers and clears the gate.
- `stage_map_update_clash_transition` saves the camera and uses a snapshot. The alpha step is `-floor(255 / 38)`.
  Alpha reaches zero on update 43. Camera restoration and completion wait for update 50. Check `stage_map_advance_clash_transition` and the inlined path together.

## Squad and legion editors

### Formation, strategy, leader and options

**Formation, state `0x18`.** `scenario_init_squad_formation_editor` projects five IDs into nine cells. Soldiers use size 1.
`func_00191174` tests the signed neighbor list at `D_8021B188 + 9 * cell` up to -1, excluding the held source.
`func_0018F474` sets mask `0x04` for a neighbor of size at least 2 at the target, any occupied neighbor at a size 2 mover's destination, or any occupied neighbor where a displaced size 2 member would return.
The source itself also gets `0x10`. Only a zero mask passes. `func_0018F5B8` writes positions, keeping member order intact.

**Strategy, state `0x17`.** `scenario_update_squad_strategy_menu` separates highlight `D_8021B2C4` from committed row `D_8021B2C0`.
Confirm writes 0 to 3 immediately to `D_80197207[squad][0]` and leaves the panel open. Cancel closes with prior confirmations intact.
Review all four labels, help keys, initial placement encoding and battle readers before adding a fifth choice.

**Leader.** `scenario_update_squad_leader_selection` rejects empty cells and the current leader first. Squad 0 then rejects replacements with `0x4A`.
An anchor needs leadership 2, other squads need nonzero leadership. Require HP above zero and status `0x04` clear.
A healthy class rejection gives `0x49` for an anchor or `0x48` otherwise. Incapacitated regular characters get `0x77`.
`scenario_change_squad_leader` transfers bit `0x02` and swaps IDs and positions with slot 0. Each character keeps the same cell.
Closing after replacing an incapacitated leader can reset the map destination to the current position.

**Options.** `scenario_update_options_menu` writes the physical settings in `D_800E9C0A` as they change.
Row 0 writes the dialogue step at +2 using `D_80219554`. Row 1 writes `(4 - selection) * 128 + 256` at +0.
Row 4 at +9 affects update frequency. Row 5 at +0x0A controls legion markers.
`scenario_is_legion_marker_option_available` requires unit 0 membership bit `0x40` and excludes six IDs in `D_801936A7`, the same numeric set listed for item 22.
Hiding the marker option moves reset from visible row 13 to 12. Keep entry decoding, visible indices, reset encoding and help in sync.

### Two ways to edit a legion

The layout is anchor 0 above columns 1/3 and 2/4. Both editors protect slot 0.
`stage_map_cmd_open_site_legion_editor` counts then fills a list for state `0x27` over map slots 0 to 29.
Exclude the selected squad index, require active bit 1, clear bit 2, `(flags & 0x50) == 0x10` and the selected effective location.
The selected squad can borrow its anchor's location. Candidates use their own location.

1. `stage_map_update_site_legion_editor` rejects anchor edits with `0x44`. To open a vacancy, count soldier IDs across all five anchor slots and subtract occupied followers.
   A nonpositive result gives `0x43`. Otherwise no candidate gives `0x47`. Occupied slots bypass both checks.
2. Slots 3 and 4 need 1 and 2 respectively or give `0x45`. Removing their support gives `0x46`. Replacing it is allowed.
3. `stage_map_apply_legion_slot_edit` exchanges, consumes or appends a candidate list entry. It resets affected unit orders and membership, refreshes movement and stores `11 - occupied` including the anchor.
   The soldier check spends no soldiers. Check [legion support](stage-map-strongholds-and-ai.md#legion-support-and-battle-clashes) before changing that limit.

`scenario_update_legion_slot_order` instead reorders existing followers. A first pick must be occupied and a lower slot needs its support.
Distinct occupied IDs can swap within a column. A vacancy must be in the other column, have support if lower, and leave no dependent behind.
For example, 1 to empty 4 requires 2 occupied and 3 empty. `scenario_swap_legion_squad_slots` swaps only the squad links and updates the cache.

### Site item and member exchange

`scenario_item_exchange_build_partner_list` and `scenario_member_exchange_build_partner_list` each count and fill over slots 0 to 29.
Both require `(flags & 0x13) == 0x11`, another squad index and the same effective site. Bit `0x40` redirects either side through the anchor.
Neither adds a player-bit or candidate HP check. Preserve the final -1 word and the converted `0xFF` byte terminator.
Keep the outer command gate synchronized with both builders. The menus expect a first partner.

**Item exchange, state `0x25`.** For partner capacity `P`, indices below `P` select partner slots. The rest select current slot `index - P`.
The grid has rows of 3, 4 and 3. A first pick can be empty. Two empty endpoints fail and keep the pick.
`scenario_item_exchange_swap_within_squad` writes immediately. `scenario_item_exchange_swap_between_squads` runs after the active transfer counters reach 32.
Swapping carried bytes changes neither total nor carried stock counts. Back releases a pick or returns to the partner list.

**Member exchange, state `0x28`.** Partner cells are 0 to 8, current cells 9 to 17, temporary cells 18 to 21.
`scenario_member_exchange_build_target_messages` tests all destinations at pickup. A zero message permits the move.
The first failure in this order wins, even if multiple checks fail.

| Bit | Message | Restriction |
| :--- | :--- | :--- |
| `0x01` | `0x36` | Size budget. Exclude the held source when summing. An empty real destination rejects size 1 at total 5 or a larger mover at 4 or more |
| `0x02` | `0x37` | Larger member adjacent to an occupied cell, including a displaced member's return position |
| `0x04` | `0x38` | Small member moving into a vacancy next to a larger member |
| `0x08` | `0x39` | Leader restriction across squads or temporary cells. The source status check is in the size 1 branch |
| `0x10` | `0x3A` | Same cell |
| `0x20` | `0x3B` | Removing a required soldier from an anchor |

`scenario_member_exchange_has_neighbor_conflict` includes diagonals within each grid. Temporary cells have no neighbors.
`scenario_member_exchange_check_legion_soldiers` returns 1 for surplus soldiers, 2 when there is no surplus but the other squad has a soldier, otherwise 0.
For a picked anchor soldier leaving its grid for a nonsoldier or vacancy, the source needs result 1.
`scenario_member_exchange_apply_move` writes both caches and the real squads immediately, recalculating squad, unit and linked legion movement.

A temporary occupant blocks completion with `0x3E`. A change to current capacity opens `0x3D`.
Either dismissal runs `func_001A1F84` to exchange the affected tail bytes. Final exit compacts both packs.
`scenario_member_exchange_reduce_field_0c_for_new_members` compares each side to its entry snapshot.
Count new character IDs 1 to 99 in slots 1 to 4 absent from the original four slots on that side.
For `m > 0` the new byte is `floor(old / (2 * m))`. Thus 95 becomes 47 with one newcomer or 23 with two.

## Items and map rewards

### When stock changes

`scenario_update_item_use_menu` returns zero when the wrapper can process its outputs.
Mode 0, entered by `func_001B0F78`, shows a squad pack bounded by capacity. Empty entries fail and IDs 24 or higher give `0x6B`.
Mode 1, entered by `scenario_update_inventory_item_use`, builds a three-byte list of IDs 21, 22 and 23 in order.
It checks for a matching row with nonzero total stock. It does not subtract carried stock. No entries gives `0x50`.

The target mode byte is at `0x8018E6CC + 0x0C * id + 8`. Bit 0 opens target selection. Final group application checks equality to 2.
A squad target is a member ID, the effect uses a member slot, and a recruitment target is a map index.
Prompt acceptance requires dialog result 1 and choice `D_8019EE40 == 0`.

| Use | Debit point | Writes |
| :--- | :--- | :--- |
| Inventory 21 to 23 | At acceptance, before the wrapper runs | Decrement total. A failed roll or empty pickup list still costs one |
| Pack 8 | At acceptance, before withdrawal | Clear carried byte, decrement carried and total |
| Other pack use | After effect completion in state `0x8000` | Clear carried byte, decrement both counts, finish application and reopen list |

`stage_squad_compact_items` closes gaps on pack exit. `scenario_is_item_target_eligible` owns the local tests.
Compare `func_001AD0E4` for preview with `func_00041098` in [inventory_and_roster.c](../../src/engine/inventory_and_roster.c) for effects.
The menu retains the preview amount. In the following table `R` denotes a fresh random draw where used.

| Decimal ID | Gate and effect |
| :--- | :--- |
| 1, 2 | Living, unpetrified, below cap. Heal up to 100 or 300 |
| 3 | Scan occupied members for an item 1 target. Preview up to 150 each. Keep the largest gain for character application, capped again per recipient |
| 4, 5 | Lower character fatigue by 20 or 50, minimum 0. No minimum fatigue gate or soldier fatigue write |
| 6 | Require cached petrification. Clear `0x04` in character or soldier status |
| 7 | Require cached HP 0. Use character max HP as gain, cap at max and clear `0x04`. The engine indexes a character here, so soldier revival is unverified |
| 8 | Withdraw a squad or linked legion. Reject squad 0 or a linked group led by squad 0 |
| 9 | Below level 99, discard one preview draw and apply one level |
| 10 | Below 999 max HP, add `5 + R % 6` to max HP only |
| 11 to 16 | Stored stat below 999. Add `2 + R % 3` to STR, VIT, INT, MEN, AGI or DEX respectively |
| 17, 18 | Alignment below 100 or above 0 respectively. Add `1 + R % 3` or `R % 3 - 3` |
| 19 | Add `R % 3 - 1` to luck. Alignment and luck results stay within 0 to 100 |
| 20 | With target mode 2 the menu adds 1 to 5 to squad `field_0C`, capped at 100 |

IDs 9 to 19 reject soldiers. Group application skips empty, dead and petrified members.
For soldier healing let `q = floor(maxHP / 3)`, with `q > 0`. The surviving segment count is `min(3, ceil(HP / q))`.
Cap at `q * count` plus the division remainder only for three segments. With max HP 101, HP 33 caps at 33 and HP 34 at 66.
`scenario_update_item_withdrawal` clears deployment and releases map entries. It leaves the roster intact.

### Effect completion

`scenario_init_item_effect_pair` writes a sprite and a label at indices `2*i` and `2*i + 1` of `D_80214EC0`.
Each `ScenarioItemEffect` is `0x0E` bytes. Item +0, X/Y +2/+4, frame +6, intensity +8, tick +0x0A, enabled +0x0B and signed value +0x0C.
Mode 2 uses five pairs. Member slot `0xFF` sets both values to `0x7FFF` for a skipped pair.
After 12 initial counts the menu enables the first sprite. `scenario_advance_item_effects` starts labels during sprite ticks 32 to 47.
At label tick 48 it requests the panel transition. At 64 or later it clears `D_80214F68`.
The menu needs that byte clear **and** first label enable `D_80214ED9[0]` set. Prematurely clearing both can stall the debit.
Items 6 and 7 apply at count 12 and again at completion on the single-target path. Healing the leader can also reset movement.

### Item 21 and the stage clock

The inventory wrapper adds 60 to `D_801F105A[0]` below 196, otherwise stores 255.
`stage_map_update_and_draw_timed_indicator` resets divider `D_801EB2D6` to 30 while duration is zero.
It counts down only in map state 0 with `D_801F365D` mask 2 clear. Each expiry reloads 30 and spends one duration unit.
A fresh charge lasts **1,800 eligible updates** from a full divider. Stacking preserves the partially elapsed interval.

While active, the clock loop halves its step count, normally `20 * (D_800E9C13 + 1)` or `2 * (D_800E9C13 + 1)` on the alternate path.
The map loop still updates units each substep but runs fatigue and recovery only on substep zero.
With option row 4 set to zero, there is already only one such call. See [fatigue and the clock](stage-map-strongholds-and-ai.md#fatigue-camp-and-the-stage-clock).

### Item 22 and buried treasure

Section 0 requests `0x021AF9F8`, group 0, selector `D_801E7E16[12 * stage]`. The first byte is the count at `D_801F0FE2`.
Allow at most 16 six-byte rows. The candidate array has 17 words including its -1 terminator.

| Decoded row | Destination | Meaning |
| :--- | :--- | :--- |
| +0 | `D_801F1024[i]` | Bit number in `D_80196A38`. Sharing the number links collection across rows |
| +1, +2 | `D_801F1004[i]`, `D_801F1014[i]` | X and Z bytes |
| +3 | Initial value of `D_801F0FE4[i]` | Exactly 1 starts at `0x8000` for equipment. Other values start at zero |
| +4, +5 | Added to that halfword | Big-endian ID. Keep it below `0x8000` because the loader adds the tag and ID |

Contact and item 22 use the same bits but different selection paths.

- **Contact.** The site and pickup scan requires `(flags & 0x00201011) == 0x11` on entry. The pickup pass needs player bit `0x08`, a zero result from the unit query at `0x801DD2B0` and no pending request at +0x78.
  It uses bounds at `D_801F0D98` and `min + (max - min) * byte / 256`. Each absolute axis difference must be strictly below `D_801F3A38 / 2`.
  The first available hit records the index at +0x7C, sets request `0x00400000` and marks the bit. Camera action `0x2D` awards it through `func_00130E60` in mode 0.
- **Inventory.** The direct prompt rejects stages `0x27`, `0x2F`, `0x30`, `0x33`, `0x3C` and `0x3D` with `0x54`.
  `scenario_select_and_mark_map_pickup` scans unmarked entries in row order. No candidates returns -1. Without equipment it takes the first ordinary item.
  All equipment skips the threshold roll. For mixed stock, `R % 100 < 76` chooses equipment. Pick equipment ordinal `nextR % equipmentCount`. Otherwise take the first ordinary item.
  The selector marks the bit before `scenario_grant_map_pickup_and_start_camera` credits total stock, capped at 99. A full stack still consumes the bit.
  The camera uses bounds at `D_801F0DB8` and divides by **255** for the reward endpoint. A miss grants nothing and can still run the camera sequence.

### Item 23 and scenario recruitment

A visible squad can have no recruitable character. Follow these three stages in `scenario_item_use_and_map_rewards.c`.

1. **Offer.** Both target scans in `scenario_update_item_use_menu` use map indices 30 to 49.
   Exclude player bit `0x08` and require `(flags & 0x01000031) == 0x01000031`. No target gives `0x51`.
   Count player rows 1 to 99 with nonzero primary class. At 94 or more, `0x52` blocks selection even with physical space remaining.
2. **Roll after payment.** `func_001ADD4C` rechecks the roster and remembers the first empty player row.
   Count members with positive HP and no `0x04`, including healthy soldiers and the leader.
   A candidate must be an active regular character in slot 1 to 4 with primary class below `0x51` and unequal to `0x37`.
   Reject zero candidates or one candidate alone as the only active member. One such subordinate plus a healthy soldier can qualify.
   On `R % 100 < 75`, a second draw modulo the candidate count chooses a **slot**. Residues 74 and 75 split success from failure.
3. **Transfer.** Either confirmation or cancel acknowledges the result. `scenario_update_and_draw_recruitment` commits success during phase 2 at counter 7 or above.
   For old capacity `C` and departing capacity `k`, clear pack indices `C - 1` down to `C - k`. Clear the member ID and scenario status bit `0x80`.
   Refresh squad and unit movement, plus movement and link count calculation for a legion. Account for all four primary defaults and four stored overrides, including repeated IDs.
   Copy `0x34` bytes to the free player row. Clear status, experience and +0x36/+0x37, assign +0x34 and rebuild recovery exclusions.
   The recruit enters the roster without an assignment to a player squad.

## Clear rewards and transformations

### What victory pays

`func_001390F0` in [stage_map_events_and_outcomes.c](../../src/overlays/descriptor_07/stage_map_events_and_outcomes.c) computes the grants before map state `0x1B` runs.
A resolved boss site gains `0x02` and loses `0x04` before summing. Only sites with `0x02` qualify.
See [mission outcomes](stage-map-strongholds-and-ai.md#mission-outcomes) for the defeat and victory tests.

| Target | Calculation before the final cap |
| :--- | :--- |
| Goth `0x8021C744` | Let `S` be the qualifying base sum, `C` Chaos Frame and `B` the halfword at `0x801E7E1A + 12 * stage`. Award `B + floor(abs(C - 50) * S / d)` with `d = 25` below 50, otherwise 50 |
| Soldiers `0x8021C748` | For each qualifying site use `p = 50` for rate `0xFF`, otherwise `rate & 0x7F`. Compute `f = base * (p / 100.0f)` in float, then `max(1, trunc(f * 0.01))`. Narrow the sum to a byte |
| Item `0x8021C740` | Prefer nonzero halfword `0x801936B8`, otherwise take `0x801936BA` even if zero. Pass the code to `func_00130E60` in mode 0. Bit `0x8000` selects equipment |

With `S = 600` the Goth bonus is 1,200 at Chaos Frame 0, zero at 50 and 600 at 100. Balance caps at 9,999,999.
`stage_site_calc_bonus_soldiers` gives zero for no sites. A single site with base 600 and rate `0xFF` contributes 3.
At total 199, only one fits in the 200 limit. Total and reserve each rise by one while the panel can show three.
Stage `0x36` computes the targets but skips all three grants, the reward panel and fallen transformations. The primary reward field still clears.

### Results clock and reveal

`scenario_end_update_sequence` starts when `D_8021C74C` is set and `g_scenario_end_active` is clear. It sets the deadline to 900. On the ordinary path the banner starts at tick 64,
the rewards panel and soldier sprites at 236, and Goth counting at 252. The display adds `25 + R % 10` per active update up to its target.
Up to three soldiers move at once and only five arrivals get stationary sprites. `scenario_end_load_soldier_sprite_sets` prepares both sets.
The counter can finish naturally or by input. At tick 237 or later, input with Goth counting inactive and all soldiers arrived can jump to the deadline.
From tick 269, if that shortcut has not latched, input finishes both counters and schedules a 300-tick hold.
Cleanup waits for the counters, deadline, panel closure and particle drain. The active byte stays set while transformations remain.

### Who can transform

`scenario_end_revive_undead_units` refills occupied player rows **1 to 94** with secondary class `0x2D` to `0x30`, including wounded units.
It runs on active updates after initialization, even on stage `0x36`. On ordinary cleanup it falls between the following preparation and scan.

1. `scenario_end_prepare_fallen_transformations` loads resource `0x3188AE`. Count rows 1 to 99 with zero HP, nonzero primary and flag `0x10` on **both** class entries indexed by `classID - 1`.
   This count includes leaders. A zero count skips the scan.
2. `scenario_end_update_fallen_transformations` rechecks eligibility in roster order. Leaders with status `0x02` count as checked but get neither roll.
   A success pauses the scan until the reveal commits. The prepared count and the scan must agree.
3. The nonzero gender branch tries Angel Knight `0x24` first. Require spare defaults, INT at least 60, MEN at least 61, DEX at least 57 and alignment 50 to 100 inclusive.
   Only then test `R % 400 < luck`. At luck 80, residues 0 to 79 pass.
4. A failed or unavailable Angel Knight attempt, or a male nonleader, gets the Zombie test `R % 10 < 3`.
   Mastaba's Barrier vetoes Zombie after the roll. The class is `0x2D + gender` for gender codes 0 and 1.

`scenario_end_has_spare_angel_knight_equipment` checks four default getters for the class pair `(36,36)`.
Each nonzero ID must resolve below `0x117` with `total_count > equipped_count`. The table has `0x116` rows. The miss sentinel is `0x1FF`.
No copy is reserved between duplicate defaults. Earlier transformations can use the last spare before a later candidate reaches the check.

Protection uses **squad item 30** in the first containing squad among 30, scanning all five member slots.
The two mask words use `member / 64`. The target shifts a 32-bit 1 by the low five index bits and sign extends the result.
Indices 1 and 33 can therefore share protection. Preserve that behavior explicitly when modeling it on a host.

| Phase | Transition and writes |
| :--- | :--- |
| 0, 1 | Idle, then scan. A successful roll loads original primary and replacement portraits |
| 2 | Hold alpha 255 for ticks 0 to 23. Decrease by 4 toward zero through tick 87. Enter input wait at 88 |
| 3, 4 | Confirm or cancel proceeds to panel closure. Neither declines the transformation |
| 5 | At timer 13 or above, write class, equipment and movement changes. Resume scanning or finish |

Always replace secondary and refill HP. Replace primary only if **both old classes** have flag `0x20`.
Angel Knight assigns existing defaults. Zombie adds and assigns defaults. Release old primary defaults and explicit gear afterward.
Each release reduces assigned count. Rank zero also loses one total. Clear all four overrides.
Refresh movement for the first containing squad, its map unit and any linked legion. This path does not replay level growth.

## Campaign menu army presets

`campaign_menu_init_scene` backs up the options and probes three keys. `D_8019C8E4` latches if an applied probe exposes `D_80196AE9`.
Follow the mapped menu result through `D_8019C918`. State 9 offers five rows with the latch or four without it. State 31 also checks it.

| Route | Roster and starting cash | Squad and legion data |
| :--- | :--- | :--- |
| State 16, results 0, 1 or 3, `campaign_menu_build_nine_squad_army` | 34 pairs at `D_8019C624` after row 0, level offset plus 20, 10,000 Goth | Nine squads at `D_8019C668`, two legions at `D_8019C8C4`, 50 soldiers before placements |
| State 18, match in 12 `D_8019C3A4` pairs, `campaign_menu_build_five_squad_army` | 40 pairs at `D_8019C6C4` after row 0, level offset plus 7, 10,000 Goth | Five squads at `D_8019C714`, no legion construction, 30 soldiers before placements |
| States 31 or 33, `func_0006df34` | Reset, copy name, 1,000 Goth | Empty army, legion menu flag clear |

State 20 routes the populated presets to mode 2, scene 6 and event flag 11. State 36 independently sets 10,000 Goth without either populated builder.
`campaign_menu_reset_army_and_campaign_data` clears the army, orders, stock and campaign fields. Both populated builders use class 1 level 5 for row 0.
Each later pair supplies primary class and signed level adjustment. Secondary takes the related class or primary fallback.
After growth the five-squad builder overwrites element, alignment and six stats for three indices from `D_8019C774` using `D_8019C748`.

- `campaign_menu_init_equipment_inventory` copies 62 four-byte records from `D_8019C520`. Source +2 becomes live total +3.
  All occupied rows including row 0 then add and assign nonzero defaults without a 99 clamp. Six ordinary item pairs come from `D_8019C618`.
- `campaign_menu_init_squads` copies five `(member, position)` pairs per squad. Positions are already zero based.
  Each soldier ID subtracts **three** from reserve with no floor. All 120 HP slots start at row 0 max HP regardless of total.
- The nine-squad builder sets legion `field_0A` to `11 - vacancies`. The stage editor uses `11 - occupied`. With three occupied links these give 9 and 8.

## Paid recovery and Church fees

`shop_recovery_build_scene_roster` adds a class `0x4D` actor before the five side-zero squad slots.
`D_8022D134` indexes patient actors. `D_8022D150` points to persistent records or the soldier pool.
`shop_recovery_init_member_list` marks actors with battle flag `0x02` or zero HP, giving zero HP priority.
Selection is the original squad slot. `shop_recovery_get_treatment_kind` and `shop_recovery_calculate_fee` read persistent data.

| Patient | Kind | Coefficient index and surcharge | `shop_recovery_apply_treatment` |
| :--- | :--- | :--- | :--- |
| Character with zero HP | 1 | `max(0, primaryClass - 1)`, add 27 | Set persistent and actor HP to 1. Also clear petrification if present |
| Living petrified character | 2 | Same index, add 4 | Clear status `0x04` and actor flag `0x02` |
| Petrified soldier | 2 | Index 0, player row 0 level, add 4 | Clear pool status `0x04` and actor flag `0x02`. HP stays unchanged |
| Healthy or absent | 0 or -1 | Fee 0 or -1 respectively | No HP or status change |

In `shop_recovery_scene.c` compute `raw = D_8022C5CC[index] * (level + surcharge)`.
For nonnegative values the fee is `10 * floor((raw + 5) / 10)`. The 97 coefficients cover primary classes 1 to `0x61` without an upper index check.
The local named `level` reads class at +0x11. `amount` reads level at +0x13.
For class 2 at level 10 the coefficient is 5. Revival costs 190 from raw 185. Petrification costs 70. A level 5 soldier costs 10.

1. `shop_recovery_run_menu_task` reports `0x10A` for affordable, `0x10B` for cancel or no list and `0x10C` for insufficient funds. Exact funds suffice.
2. `shop_recovery_run_dialogue_task` formats a signed 16-bit quote at `0x11A`. Accepting leads to `0x122`, which recomputes and subtracts the full fee without a second funds check.
3. Treatment follows the effect at `0x12E`. The scroll task signals readiness at `0x105`. Exit state `0x107` sets stage flag 19 even without payment.

## Cutscene script VM

### Scene routing and word streams

`func_00282F58` passes the low 12 request bits to `cutscene_dispatch_scene_request` with scene -5.
For scenes below -2, `func_00283E14` examines the final complete decoded word. High byte `0xFF` enables the low-byte trailer code.
Codes 1 through 8 map in order to scenes `-3, -6, -5, -4, -7, -8, -9, -10`. A missing tag leaves the requested scene in place.
Before dispatch, `cutscene_read_launch_config` scans raw words. For `0x80000006` and `0x80000007` it takes the low 16 bits of the next word. `0x80000008` enables a `0x25800` byte buffer.

- Codes 1 and 8 use battle slots. Codes 2 and 7 use battle variants 1 and 2. Codes 4 and 5 use actor scenes.
- Code 6 selects the panel scene for resource 0 and chapter cards otherwise. Code 3 resolves to -5, which has no registration arm here.
- Scene -2 installs a fade directly. Codes 1, 3, 4, 5 and 6 write clash hour `0x18`. The director's hour test uses the stage clock.

`cutscene_script_load` decodes a resource indexed through directory `0x019A8804` for primary scripts and `0x0189099E` for continuations.
Every complete word matching `0x08880000` under mask `0xFFFFFF00` becomes the zero-extended halfword `D_80196F60[lowByte]`, including operands.
There is one saved stream and cursor. A second continuation can replace the current continuation while preserving the original save.
`cutscene_script_save_panel_context` separately stores the cursor and panel data at `D_80197778`, sets `D_8018F1A4` and loads continuation 3.
`cutscene_script_restore_panel_context` restores that state, clears the pointer and loads continuation 4.

### Operand reference for all 154 director opcodes

`func_00284288` starts at `g_cutscene_script_cursor` in `g_cutscene_script_stream`. Each opcode and each operand occupies one signed 32-bit word.
The index groups **hexadecimal opcodes** by decimal operand count. Q and Q3 are conditional formats. `59` and `80000003` read one argument before control transfers. Exclude the trailer.

```text
Words  Opcodes
0      00 01 02 12 20 55 56 6D 73 75 7D 7E 82 84 85 86 97 9A A9 AF B0 B2 B3 B7 B8 BB C3
0      80000000 80000001 80000002
1      05 06 13 1A 29 39 3D 3F 59 5C 66 6B 6C 7C 80 83 88 8B 8C 8D 94 96 99 9B A4 A7 AA B6
1      80000003 80000004 80000005 80000006 80000007
2      1C 1D 45 48 4B 60 61 62 6F 70 8E 92 95 9C 9D A6 AB AE C2 80000008
3      08 21 47 4A 50 5D 5E 69 6E
4      22 26 64 71 7B B4 80000009
5      15 2C 8000000A
6      1B 2A 3B 5F
7      07 35 36 76
8      03 28 33 3A
9      14 1E 46 49 4D
10     63
13     BF
Q      0D 0E 2D 30 3C 3E 40 4E 54 77 7F 87 A5 B1 B5 BC BD BE
Q3     0F 10 11 16 1F 25 27 2B 4C 57 65 6A 8F 90 A1
```

Unknown commands advance one word. The VM has no decoded-length guard in its dispatch loop. Bound any editor's parser by the decoded resource size.
For the actor's instruction stream behind director queries `0x0F` and `0x11`, see [Cutscene animation VM runtime](cutscene-animation-vm-runtime.md).

### Branches, yields and exits

Let `c` be the opcode index and `a1` to `a3` the next words. Q reads comparison and target. Q3 also consumes a third operand on success.
`func_002861C8` compares a signed result to the target. Operators 0 to 5 are `==`, `!=`, `>=`, `<=`, `>` and `<` in that order.
Each comparison increases depth. A match continues at `c + 3` or `c + 4` and retains the depth.

- A miss scans from `c + 2` to the next `0x80000000`, then counts `0x80000002` markers backward above the starting index to the current depth.
  After `0x56` the scan instead takes the first forward `0x80000002` from that start for the rest of the invocation.
  A miss reduces depth and resumes after the marker. A returned -1 restarts at word 0 after the loop increment. Both scans see operand words.
- Result -100 bypasses comparison. Mode-disabled `0x0D`, `0x2B` and `0x2D` likewise leave following words for dispatch. `0x2B` uses `a1` as both slot and operator.
- `0x00` arms a cursor save. At boundary `0x80000000` an armed save publishes the following word. Without it a yield can repeat a block and its side effects.
  `0x99` selects a continuation by low byte at that boundary. `0xFF` leaves the stream alone. `0xFE` or command `0x9A` requests a pop.
- `0x59` writes the cursor from a lookup using `a1` and returns immediately. `0x80000005` consumes a label word. Label `0x70` decrements `D_8022A99A` only while it is at least 3.
- `0x80000001` returns -1. `0x7D` explicitly stops the fade and requests scene exit. `0x80000003` loads a fresh primary script.
  `0xBB` resumes story dispatch and uses 14 request bits to load the next script. It does not repeat slot registration.

### Campaign gates and waits

| Opcode | Exact result or side effect |
| :--- | :--- |
| `0xBE` | Q on `min(2, floor(cf / 34))`. Chaos Frame 0 to 33 gives 0, 34 to 67 gives 1 and 68 to 100 gives 2 |
| `0xB6` | With no panel snapshot, `chaos_frame_adjust` adds the signed low byte of `a1` and clamps to 0 to 100. `0xFC` subtracts 4 |
| `0x8F` | Q3 on `event_flag_test` of `s16(a3 + 0xAA)`. A negative flag inverts the test of its magnitude |
| `0xBC`, `0xBD` | Q for stage hour 6 through 17 inclusive, or snapshot pointer present, respectively |
| `0x01`, `0x02` | Start timer at 1 or clear to 0. Elapsed is counter minus one, so inactive gives -1 |
| `0x0E`, `0xB5` | Q on elapsed. A new `0x8000` press with `0xB5` first sets the counter to target plus one |

For example, `[0x8F, 0, 1, 9]` tests whether flag `0xB3` is set. Place `[0x0E, 2, 30]` in a poll after starting the timer once to wait for at least 30 ticks.
Keep a grant or `0xB6` out of a repeating poll unless repeated application is intended.

### Opening choices, equipment and squads

`0x62(slot, preset)` routes presets below 4 and 25 through 34 to `func_002A6150` in [cutscene_opening_choices_and_equipment.c](../../src/lib/loader_0029a4c0/cutscene_opening_choices_and_equipment.c).
Others use `cutscene_panel_open`. The manager has 14 slots at +0x19B8. `0x6A` queries status via `a3`.
`cutscene_panel_get_status` returns -5 for a missing slot and -6 for no matching live key. The panel scene runs the VM before updating active panels.

1. Presets `0x19` to `0x1E` offer six rows each. `func_002A68C0` adds bytes +0x24 to +0x28 of `D_80238AA0[6 * (preset - 25) + row]` to five byte totals modulo 256.
   Each option spans `0x29` bytes. The score pointer is at manager +0x19F4. Preset `0x20` separately writes element 1 to 4 to player row 1 at `0x80193C12`.
2. Opening `0x1F` calls `func_002A4B44` with the accumulated scores. Rebuild signed ranks each round in order `(ID, score index) = (3,2), (2,3), (1,1), (0,0)`.
   Subtract 32 per previous win of the same ID. Stable ascending sort takes the final entry, so lower IDs win ties. Winners can repeat. Score index 4 is unused here.
3. Pack winners as `r0 + 4*r1 + 16*r2 + 64*r3` at `D_801936A6`. For rounds `j = 0,1,2` take four equipment halfwords at byte offset `8 * (3*rj + j)` from `D_80239084`.
   Append the halfwords at `D_802390E4` and `D_802390E6` plus `4*r0` bytes each. Combine duplicates, sort IDs and grant each retained ID with its multiplicity. Free the score buffer.
4. In [story_event_interpreter.c](../../src/engine/story_event_interpreter.c), **story** opcode `0x16` with operand 5 to 8 uses `j = operand - 5` and queues template `0x1AE + j + 4*rj`.
   Each instruction makes one request. Equal scores yield winners 0, 1, 2, 3 and packed `0xE4`. The four requests would be `0x1AE`, `0x1B3`, `0x1B8` and `0x1BD`.
5. `army_remove_class_or_queue_roster_request` writes mode 1 at `D_8018F320`, option 1 at +1 and the template index at +2.
   The loader uses a **zero-based** offset of `index * 0x23` in archive record 0 under `0x021AE74C`. Class 1 creates soldiers. Character level is `u8(D_801936AC + signedOffset + 1)`.
   The builder seeks a free squad among 30, subtracts one from positions and marks the first character as leader. The caller runs `inventory_recount_equipped`.

### Dialogue and audio

`0xBF` opens a tracked window. Preserve all 13 words, including unused `a7`.
`a1` is the byte ID, `a2/a3` supply halfwords at +0x96/+0x88, `a4` selects the actor and `a5/a6` supply X/Y.
A nonzero low byte of `a8` sets flag 4. Exact ones in `a9/a10` add flags `0x20/0x08`.
`a11 = -1` requests actor lookup. `a12 = 1` negates the resolved value. `a13 = 1` selects explicit positioning.
`0x10` queries a window, `0x06` resumes it and `0x05` closes it. The six window records are separate from the 14 panel slots.

- `0x6E(channel, command, soundID)` calls `cutscene_sound_handle_request`. Command 0 on busy channels 0 to 2 defers a low-byte ID at manager +0x1CB2 plus channel.
  A later request overwrites it. Zero means none. Selector 7 handles only command 1 through a shared service.
- `0x70` can skip its channel command when the flag query for `0xB5` returns 1. `0x71` uses -1 to skip individual parameters and truncates the last one after division by 128. Selector 7 addresses all seven channels for these two commands.
- `0xB4(route, gainIndex, step, duration)` starts or retargets one envelope. `cutscene_audio_envelope_start` stores `trunc(step / 2)`.
  Fresh routes 2 to 6 start at `0x7FFF`. Other routes use `D_800EB2E0`. A positive step subtracts the scaled step times duration on initialization.
  Retargeting preserves current gain. `cutscene_audio_envelope_update` clamps each step to 0 through `0x7FFF` while remaining time is positive.

## Modder's cookbook

Keep an exact US Rev 0 baseline. In a separate modified build, change one rule, inspect the changed bytes and layout, then test both sides of the branch. Resource edits refer to decoded fields.

| How to edit | Change | Boundary test |
| :--- | :--- | :--- |
| A site command | In `stage_map_commands_and_routes.c` adjust `stage_map_update_unit_command_menu` at template 39. In `stage_map_command_menu.c` check `stage_map_update_command_menu` for the flag and return group | Try no partner, one partner and a follower whose site comes from its anchor. Back out and reopen |
| A buried reward | In `scenario_stage_setup.c` follow `func_001960A8` to the selected pickup row. Change +3 to 1 for equipment, then encode its ID at +4/+5. For selection odds edit `scenario_select_and_mark_map_pickup` in `scenario_item_use_and_map_rewards.c` | Use separate fresh states for contact and item 22. Check the same bit, stock at 98 and 99, and mixed residues 75 and 76 |
| Timed duration | In `scenario_item_use_and_map_rewards.c` change both constants in `scenario_update_inventory_item_use` case 21. For a grant of 90 use `old < 166` before adding, else store 255 | From zero expect 2,700 eligible calls. Test stacking at 165 and 166 and pausing mid-divider |
| Recruitment | In `scenario_item_use_and_map_rewards.c` change both `scenario_update_item_use_menu` scans for unit eligibility. Edit `func_001ADD4C` for class filters or the roll. Check the transfer in `scenario_update_and_draw_recruitment` | Compare roster counts 93 and 94, one candidate alone and with a soldier, and success acknowledged by cancel |
| Angel Knight | In `scenario_end_results_and_transformations.c` edit `ANGEL_KNIGHT_MIN_INTELLIGENCE` or the other thresholds beside `scenario_end_update_fallen_transformations`. To require alignment 60 to 100 set minimum 60 and span 41 | Try 59 and 60 with one free copy of each default, then exhaust one. Keep the Zombie fallback visible |
| Clear rewards | Edit `func_001390F0` in `stage_map_events_and_outcomes.c` for Goth and item priority. For per-site soldiers edit `stage_site_calc_bonus_soldiers` in `stage_site_records_and_unit_pursuit.c` | Compare Chaos Frame 49, 50 and 51, a nearly full soldier pool and stage `0x36` |
| Church prices | In `shop_recovery_scene.c` edit `D_8022C5CC` for one class or the surcharges in `shop_recovery_calculate_fee` for all classes | Compare quote and debit at exact funds and one below. Include a patient with both conditions and a petrified soldier |
| Starting army | In `campaign_menu_army_presets.c` pick `campaign_menu_build_nine_squad_army` or `campaign_menu_build_five_squad_army`. Change its class pair and corresponding placement, then check postgrowth overrides and default stock | Verify leader ID, unique cells, reserve after each soldier and valid nonvacant legion links |
| Opening choices | In `cutscene_opening_choices_and_equipment.c` follow `func_002A68C0` to a weight byte. Change `func_002A4B44` for the repeat penalty or edit only the equipment tables to preserve ranks | Reproduce the `0xE4` tie, then favor one score by more than 32. Check packed ranks, equipment quantities and each story request |
| A Chaos Frame gate | In `cutscene_script_vm.c` inspect `func_00284288` case `0xBE`. For one scene edit the decoded comparison, such as `[0xBE, 0, 2]` for the upper band. Changing divisor 34 affects every such query | Test 33, 34, 67 and 68. Verify both marker paths and count how often nearby `0xB6` runs |

## Known quirks

- `stage_map_build_selection_site_list` fills `out[cnt]` but reads `out[i].count`. Gaps between enabled sites can affect both occupant counts and the returned ordinal.
- Enabling leadership for class 1 would need a review of soldier HP access. The leader acceptance path can index a player character by soldier ID.
- The recovery list can mark a zero-HP soldier from the battle actor while the persistent classifier returns 0 without petrification. The treatment routine never revives soldiers.
- Results animation and transformation rolls both consume random draws. Changing the counting animation can change the subsequent draw sequence.
- The director scans raw words for markers and translation tags. An operand that resembles one can change execution.

## Open Unknowns

- The service names for site bits `0x100` and `0x200`, the stage `0x26` substitute identity and the exact text behind numeric dialog keys need independent evidence.
- The external row multiplier values, single-squad neighbor bytes, clash direction thresholds and the stage template base-level symbol's address remain unresolved here.
- The full mapping of transformation flag rows to named classes, save probe keys to progression requirements, and the recovery actor to a particular building or character remains open.
- The opening answer and equipment tables establish indices and calculations. Card artwork, narrative meanings of individual scores and the full set of story flag identities remain open.
- A Chaos Frame band, event number, trailer or the stage `0x36` exception alone cannot identify an ending. Verify a specific route with its script, branch inputs and runtime trace.
