# Army and Legion Organization

This guide covers the US Rev 0 organization menu, its formation and class rules, equipment previews and trade. It follows the live C, shared record layouts and normalized ROM data. The worked examples are calculations from those sources. The cookbook's test cases
have not been run in an emulator.

A dim entry, a failed confirmation and a value that changes after leaving the menu can have separate causes.

| Question | First place to look |
| :--- | :--- |
| Why did Back keep an edit? | [Workspace lifecycle](#workspace-lifecycle) |
| Why is a cell blocked when the squad has points left? | [Squad formation](#squad-formation) |
| Which member sets movement? How many items fit? | [Movement and pack capacity](#movement-and-pack-capacity) |
| Why did a legion lose a squad? | [Legion organization](#legion-organization) |
| Why is a class missing, disabled or expensive? | [Class changes](#class-changes) and [retail thresholds](#retail-thresholds-and-set-prices) |
| Why does an item appear but fail to equip or sell? | [Inventory and reservations](#inventory-and-reservations) and [shop and trade](#shop-and-trade) |
| Why did the projected defense change? | [Equipment previews and live changes](#equipment-previews-and-live-changes) |
| Which checks must change together? | [Modder's cookbook](#modders-cookbook) |

## System architecture and file map

The controller owns a single workspace. Action handlers interpret its current mode, phase and step. List builders map cursor positions to IDs or stock indices. Validators decide which edits can proceed. The drawing code reads the same memory and can temporarily
substitute a candidate for comparison. Squad and legion edits go through working rows. Gear, stock, Soldier HP and Goth can change before the editor closes.

The first column gives the hexadecimal suffix of the unit ID in `config/translation-units.json`. Files are under `src/ui/dma_00087200/`. The last column links one relevant direct include under `include/game/` for each file.

| Unit | Live source | Responsibility | Key header |
| :--- | :--- | :--- | :--- |
| `00087200` | [army_org_panel_primitives_and_attack_previews.c](../../src/ui/dma_00087200/army_org_panel_primitives_and_attack_previews.c) | Panel textures, digits, defense and row attack comparisons | [army_org_formation_rows.h](../../include/game/army_org_formation_rows.h) |
| `0008ACF0` | [army_org_roster_rows_and_panel_widgets.c](../../src/ui/dma_00087200/army_org_roster_rows_and_panel_widgets.c) | Roster rows, member totals, movement icons and item icons | [army_org_panel_draw.h](../../include/game/army_org_panel_draw.h) |
| `000912F4` | [army_org_message_pack_and_class_panels.c](../../src/ui/dma_00087200/army_org_message_pack_and_class_panels.c) | Portrait messages, pack rows, class preview and set price | [army_org_class_panel_draw.h](../../include/game/army_org_class_panel_draw.h) |
| `000943A0` | [army_org_inventory_trade_and_squad_panels.c](../../src/ui/dma_00087200/army_org_inventory_trade_and_squad_panels.c) | Inventory, sale quotes, class costs and squad comparisons | [army_org_inventory_menu.h](../../include/game/army_org_inventory_menu.h) |
| `0009B0F0` | [army_org_class_equipment_and_roster_panels.c](../../src/ui/dma_00087200/army_org_class_equipment_and_roster_panels.c) | Class counts, equipment differences and sale balance | [character_equipment_preview.h](../../include/game/character_equipment_preview.h) |
| `000A00F0` | [army_org_selection_summary_panels.c](../../src/ui/dma_00087200/army_org_selection_summary_panels.c) | Window Goth balance, class heading and selection summary | [army_org_menu_panel.h](../../include/game/army_org_menu_panel.h) |
| `000A118C` | [army_org_member_inspection_panels.c](../../src/ui/dma_00087200/army_org_member_inspection_panels.c) | Legion slot, member and formation target details | [army_org_squad_panel.h](../../include/game/army_org_squad_panel.h) |
| `000A4A00` | [army_org_roster_render.c](../../src/ui/dma_00087200/army_org_roster_render.c) | Roster and window draw passes | [army_org_legion_projection.h](../../include/game/army_org_legion_projection.h) |
| `000A8370` | [army_org_squad_formation_draw.c](../../src/ui/dma_00087200/army_org_squad_formation_draw.c) | Formation sprites, highlights, effects and movement icons | [army_org_draw_calls.h](../../include/game/army_org_draw_calls.h) |
| `000AB330` | [army_org_window_text_and_menu_pages.c](../../src/ui/dma_00087200/army_org_window_text_and_menu_pages.c) | Window text, point cursors and menu page layouts | [army_org_window.h](../../include/game/army_org_window.h) |
| `000AE2A0` | [army_org_menu_state_stack.c](../../src/ui/dma_00087200/army_org_menu_state_stack.c) | Save and restore menu mode, phase and step | [menu_cursor_stack.h](../../include/game/menu_cursor_stack.h) |
| `000AE3F0` | [army_org_menu_controller.c](../../src/ui/dma_00087200/army_org_menu_controller.c) | Allocate, initialize, dispatch and tear down the menu | [army_org.h](../../include/game/army_org.h) |
| `000B1F00` | [army_org_selection_camera.c](../../src/ui/dma_00087200/army_org_selection_camera.c) | Resolve selections, camera motion, draw masks and order | [army_org_selection_list.h](../../include/game/army_org_selection_list.h) |
| `000B3830` | [army_org_roster_layout.c](../../src/ui/dma_00087200/army_org_roster_layout.c) | Project roster, legion and squad positions to the screen | [army_org_legion_projection.h](../../include/game/army_org_legion_projection.h) |
| `000B48F0` | [army_org_roster_menu_actions.c](../../src/ui/dma_00087200/army_org_roster_menu_actions.c) | Action dispatch, messages, sort, leader and reserve menus | [army_org_menu_list.h](../../include/game/army_org_menu_list.h) |
| `000B6B70` | [army_org_squad_workspace.c](../../src/ui/dma_00087200/army_org_squad_workspace.c) | Edit and commit squads, manage Soldier groups and detach squads | [army_org.h](../../include/game/army_org.h) |
| `000B8DE0` | [army_org_window_transitions.c](../../src/ui/dma_00087200/army_org_window_transitions.c) | Allocate windows, animate bounds and switch callbacks | [army_org_window_calls.h](../../include/game/army_org_window_calls.h) |
| `000BA2C0` | [army_org_selection_and_roster_order.c](../../src/ui/dma_00087200/army_org_selection_and_roster_order.c) | Resolve ownership, build index lists and renumber by order | [army_records.h](../../include/game/army_records.h) |
| `000BAFA0` | [army_org_roster_and_equipment.c](../../src/ui/dma_00087200/army_org_roster_and_equipment.c) | Compact orders, resolve gear, count squad cost and refill Soldiers | [character_equipment.h](../../include/game/character_equipment.h) |
| `000BBD50` | [army_org_lists_and_squad_properties.c](../../src/ui/dma_00087200/army_org_lists_and_squad_properties.c) | Build stock and class lists, calculate capacity and movement | [class_field_lookups.h](../../include/game/class_field_lookups.h) |
| `000BD3D0` | [army_org_equipment_stat_previews.c](../../src/ui/dma_00087200/army_org_equipment_stat_previews.c) | Sum equipment adjustments and calculate preview power | [character_equipment_preview.h](../../include/game/character_equipment_preview.h) |
| `000BE820` | [army_org_class_change_and_selection_rules.c](../../src/ui/dma_00087200/army_org_class_change_and_selection_rules.c) | Qualify changes, price gear, check selections and total row attacks | [army_org_list_checks.h](../../include/game/army_org_list_checks.h) |
| `000C132C` | [army_org_member_selection.c](../../src/ui/dma_00087200/army_org_member_selection.c) | Restore selection and read grid or holding positions | [army_org_selection_list.h](../../include/game/army_org_selection_list.h) |
| `000C15F0` | [army_org_workspace_transfer.c](../../src/ui/dma_00087200/army_org_workspace_transfer.c) | Translate packed army records and sort settings both ways | [army_records.h](../../include/game/army_records.h) |
| `000C2330` | [army_org_formation_and_class_checks.c](../../src/ui/dma_00087200/army_org_formation_and_class_checks.c) | Check placement, paired transfers, class compatibility and unlocks | [character_record.h](../../include/game/character_record.h) |
| `000C3F50` | [army_org_selection_flags.c](../../src/ui/dma_00087200/army_org_selection_flags.c) | Mark leader, legion, release and item target candidates | [scenario_item_effect.h](../../include/game/scenario_item_effect.h) |
| `000C54C0` | [army_org_sound_and_window_input.c](../../src/ui/dma_00087200/army_org_sound_and_window_input.c) | Play menu sounds and test window confirmation | [army_org_window.h](../../include/game/army_org_window.h) |
| `000C5540` | [army_org_menu_sort_and_preview.c](../../src/ui/dma_00087200/army_org_menu_sort_and_preview.c) | Sort orders and inventory, choose help text and prepare sprites | [army_org_sprite_preview.h](../../include/game/army_org_sprite_preview.h) |
| `000C7D00` | [army_org_formation_cursor.c](../../src/ui/dma_00087200/army_org_formation_cursor.c) | Move formation cursors and calculate blocked markers | [army_org_list_cursor.h](../../include/game/army_org_list_cursor.h) |
| `000C8C60` | [army_org_menu_input_and_inventory.c](../../src/ui/dma_00087200/army_org_menu_input_and_inventory.c) | Handle lists, quantities, item use, unequip, swap and sale | [army_org_sale_quantity.h](../../include/game/army_org_sale_quantity.h) |
| `000CF62C` | [army_org_class_change_preview.c](../../src/ui/dma_00087200/army_org_class_change_preview.c) | Build the radial requirements chart and restore class focus | [character_record.h](../../include/game/character_record.h) |
| `000D110C` | [army_org_member_rename_and_equipment.c](../../src/ui/dma_00087200/army_org_member_rename_and_equipment.c) | Hand off a rename and apply individual equipment changes | [army_org_inventory_menu.h](../../include/game/army_org_inventory_menu.h) |
| `000D21C0` | [army_org_squad_formation_menus.c](../../src/ui/dma_00087200/army_org_squad_formation_menus.c) | Create and edit a squad, choose cells and swap positions | [army_org_selection_list.h](../../include/game/army_org_selection_list.h) |
| `000D7A90` | [army_org_legion_organization_menus.c](../../src/ui/dma_00087200/army_org_legion_organization_menus.c) | Create legions, assign squads, detach, swap and choose formation | [army_org_list_checks.h](../../include/game/army_org_list_checks.h) |

### Following a menu action

1. `army_org_init_menu` allocates and clears `0x2528` bytes, initializes empty cells and links, then calls `army_org_unpack_workspace`. It rebuilds formation masks, compacts the orders and creates the free member, independent squad and legion lists.
2. `army_org_update_menu` advances the frame counter and any active countdown. Mode 0 loads resources and runs the class discovery scan. Mode 1 tests roster excess. Modes 2 and 3 handle entry and roster interaction. Mode 4 selects menus and actions.
3. A leaf stores the action at `+0x1BD4`. Mode 6 calls `army_org_dispatch_menu_action`, which uses the handler table `D_801EF1E0`. Inspect the active phase before treating a confirmation as a write.
4. `army_org_push_menu_state` and `army_org_pop_menu_state` save and restore three halfwords. Windows can temporarily suspend an action. `army_org_reset_menu_after_action` clears menu state and returns through a window wait. Popping does not restore army data.
5. `army_org_draw_roster_and_windows` renders the roster and windows. For a bad preview, compare the selected ID and preview flags with the values passed to the validator before changing the draw code.

### Action IDs for tracing writes

Read the word at W `+0x1BD4` and index `D_801EF1E0`, a pointer table at ROM `0x000DBC40`. These are selected action IDs in hex. A handler outside the file map is identified by its ROM entry.

| Actions | Handlers or operations in order |
| :--- | :--- |
| `01`, `03`, `06`, `07` | Create squad, create legion, replenish Soldiers, sort roster |
| `09`, `0A`, `0E` | Edit squad, remove member (`0x000D4400`), edit pack (`0x000D70A0`) |
| `0F`, `10`, `11`, `12` | Assign legion squad, remove squad, select legion formation, swap slots |
| `13`, `14`, `17` | Change equipment, change class (`0x000CDDF0`), rename |
| `18`, `19`, `1A` | Use item, release reservations, buy class set (`0x000CD3E8`) |
| `1B`, `1C`, `1D`, `20` | Swap inventory rows, sort inventory, sell, exchange squad members (`0x000D60BC`) |

### Address conventions

`W` means the pointer in `g_army_org_workspace`. Unless a row is named, offsets beginning with `+` are relative to W. ROM offsets refer to big-endian normalized `.z64` bytes. RAM addresses refer to the loaded image. The translations below use the load ranges in
`config/phase7/conventional-build.json`.

| Data | Loaded address | ROM offset | Layout |
| :--- | :--- | :--- | :--- |
| Movement priority | `0x80186FBC` | `0x0005CEBC` | Seven bytes |
| Class records | `0x80187C14` | `0x0005DB14` | `0x48` bytes per class |
| Equipment | `0x8018C40C` | `0x0006230C` | `0x20` bytes per ID |
| Items | `0x8018E6CC` | `0x000645CC` | `0x0C` bytes per ID |
| Gear adjustment callbacks | `0x801EF270` | `0x000DBCD0` | 24 pointer words, including a null final word |
| Class family, category and purchase bits | `0x801EF2CC` | `0x000DBD2C` | Halfword per ID, then `0xFFFF` |
| Formation row selectors and maps | `0x801EF378` | `0x000DBDD8` | Three pointers, then four nine-byte maps |
| Primary class overrides | `0x801EF3B8` | `0x000DBE18` | One byte per primary ID |
| Neighbor masks and signed offsets | `0x801EF474`, `0x801EF480` | `0x000DBED4`, `0x000DBEE0` | Nine masks and eight deltas |
| Attack row factors | `0x801EFBA0` | `0x000DC600` | Two groups of three floats |
| Legion cursor and quantity steps | `0x801EFF58`, `0x801EFF6C` | `0x000DC9B8`, `0x000DC9CC` | Five rows of four signed bytes, then six words |

For the resident rows above, subtract `0x8012A100` from the RAM address. For the organization image, subtract `0x801135A0`. The compressed class requirements use an archive key and a different calculation.

## Workspace lifecycle

### From global records to the editor

`army_org_unpack_workspace` converts `g_squad_records` and `g_legion_records` into the larger working rows. It inverts the 30 saved squad ranks to an ordered ID list. For duplicate valid ranks the first ID wins. It clears 220 member flag bytes and counts
primary-present player rows 0 through 99, initially treating them as free.

- Import a packed row only when `(flags & 0x81) == 1`. Translate packed lock `0x04` to workspace `0x10`. After import the packed flags are masked with `0x7E`. Reading active packed rows mid-session can therefore miss the army being edited.
- For each of 30 squad rows, expand up to five member and position pairs into nine cells, skipping zero member IDs. Pair 0 supplies the leader cell when occupied. An ordinary assigned member reduces the free count. A Soldier group receives `0x48`. Propagate the
  squad lock to these members. Widen the ten item bytes, then replace the initial nonzero tally with computed capacity.
- For each of ten legion rows, preserve the five squad positions, link each present squad and decrement the independent count. The legion pass replaces each linked squad's flags with `0x08` plus the legion lock, marks its members with `0x20` and derives capacity.
- The final Soldier cleanup visits IDs 100 through 120. A positive group count without member bit `0x40` clears that group's HP and status. The allocator searches a wider range. Do not infer a 21-group pool from the cleanup loop.

`army_org_get_roster_excess_counts` reports excess above 29 squads and 95 members. The first triggers are 30 and 96. The creation menu stops at 29 squads. These limits differ from the number of working rows and the length of the packed allocation search.

### What Back can undo

| Context | What is still pending | What survives |
| :--- | :--- | :--- |
| New squad | Back before leader placement can leave without creating a squad. Back on the cell picker drops that pick. | Back in phase 6 commits a populated draft via `army_org_commit_squad`. |
| Existing squad | Cancel the current cell choice before applying it. | Accepted edits change the chosen row. Switching squads or leaving can finalize it. |
| Two squads | The editor can reload both original rows into drafts 30 and 31. | Phase 16 copies both drafts to their originals and refreshes them. |
| New legion | Back before the commander choice exits. Back from slot selection returns to the list. | Back on the squad list after placing the commander advances to phase 98 and commits. |
| Existing legion | A tentative swap or formation selection can be abandoned. | Accepted assignments already update the real working row. The preview is refreshed from it. |
| Stock, gear and money | A pending quantity or highlighted candidate can be canceled. | Confirmed slot writes and processed transaction batches update global data. |

### Repacking and ordering

Modes 14, 999 and 1000 call `func_000ae908`. It calls `func_000c1d68` before releasing the workspace. This writes the in-memory army records. A physical save is a separate operation.

1. Clear character leader bit `0x02` across the 100 player rows. For each led squad reuse its source index. If the source is `0xFF`, search packed indices 0 through 49 for a clear active bit and clear the selected record.
2. Replace references to that workspace squad in its linked legion with the packed source index. Write the leader at pair 0, set its character leader bit and write the other occupied cells in ascending cell order. Pack nonzero item IDs to the left as bytes. Restore
   mapped fields and OR the saved flags with 1, or 5 when locked.
3. For each populated legion reuse its source or find an inactive packed row among ten. The allocator excludes source indices reserved by populated workspace legions 0 through 5. Write all five squad links, set packed squad flag `0x02` on the commander and restore
   the legion fields and active or locked flags.
4. Rebuild the packed squad ranks from the ordered source IDs, suppressing duplicates. `army_org_compact_squad_order` and `army_org_compact_legion_order` retain the first occurrence of each live ID, append missing live IDs in ascending order and write a trailing
   `0xFF` when the new length is below 30 or 6 respectively.

`army_org_sort_roster_orders` rearranges order IDs. `army_org_sort_inventory_entries` exchanges actual stock rows. `army_org_renumber_from_list_order` is a separate action. A displayed rank, a working index and a packed source can all differ. For sort settings,
each of three roster lists has six bytes with a low-nibble key and direction `0x80`. Each of eight inventory lists uses three bytes for six keys, even positions low, odd positions high. Each nibble holds a three-bit key and a direction bit. A nibble of `0xF` stops
unpacking.

## Key workspace buffers, structs and flags

The size check in `include/game/army_org.h` covers the `0x1DF0` byte `ArmyOrgWorkspace` view. Other views extend into the larger allocation and reuse the same bytes. Read these fields in the active menu's context.

| W offset | Layout and use |
| :--- | :--- |
| `+0x7C`, `+0x7D`, `+0x7E`, `+0x80` | Requirement shortfall byte, lower and upper alignment bytes, pointer to decoded requirements |
| `+0x9A`, `+0x9B`, `+0x9D` | Action substate, dialog result and inventory tab or sort group |
| `+0xA4`, `+0xA6`, `+0xA8` | Context flags, stack depth and 20 saved triples of halfwords |
| `+0x120`, `+0x122`, `+0x124` | Current mode, phase and step |
| `+0x12C`, `+0x12E`, `+0x130` | Frame, countdown and display control halfwords |
| `+0x134`, `+0x154` | Two `ArmyOrgSelectionCursor` records of `0x20` bytes |
| `+0x174` to `+0x17A` | `Spin5FC` halfwords for minimum, maximum, quantity and step index |
| `+0x182`, `+0x18A`, `+0x18C`, `+0x18E` | Operation or page, member ID, squad ID and legion ID |
| `+0x190`, `+0x192`, `+0x194`, `+0x197` | Paired editor source draft, two original squad IDs and picked member byte |
| `+0x198`, `+0x19A`, `+0x19C`, `+0x19E` | Legion slot, formation cell, prior cell and saved legion slot |
| `+0x2C0`, `+0x2C4`, `+0x5D4`, `+0x5D8`, `+0x5DC` | Signed words for independent squads, total squads, free members, total members and legions |
| `+0x5E8`, `+0x5EA`, `+0x5EC`, `+0x5ED` | Selected class and position halfwords, current class and error bytes |
| `+0x650`, `+0x10B8` | Ten windows and the separate blocked preview marker |
| `+0x10D4` | 12 legion rows. Row 10 is the draft or preview. |
| `+0x117C` | 33 squad rows. Rows 30 and 31 start at `+0x17D0` and `+0x1806`. |
| `+0x1872` | Member rows of two bytes each, flags then kind. Populated characters unpack as kind 3 for size 2, otherwise 1. |
| `+0x1A2A`, `+0x1A2E`, `+0x1A92`, `+0x1AB0` | Four holding bytes, then 100 member, 30 squad and six legion indices |
| `+0x1BD4`, `+0x1BDA`, `+0x1BE2`, `+0x1BEE` | Action word, signed list position, saved position and 255 two-byte entries |
| `+0x1BF6` to `+0x1BFC`, `+0x1BFE`, `+0x1C0E` | Class view overlays the list with three totals, list length, four effective gear IDs and class choices |
| `+0x1DEC`, `+0x1DED` | Replenishment count and shortage, or inventory row count in the second byte |
| `+0x1DFF`, `+0x1E00`, `+0x1E20`, `+0x1ED0` | Category count, category codes, equipment slot halfword and chart vertex pointer |

**Overlap hazard.** The declared 256 member rows extend past `+0x1A2A`, exactly where row 220 would begin. The holding cells and selection arrays use that space. Raising the initialized count can overwrite live selections.

### Working and packed rows

| Working row | Fields relative to that row | Packed counterpart |
| :--- | :--- | :--- |
| `ArmyOrgSquad`, `0x36` bytes | `+0` number, `+1` flags, `+2` legion, `+3` leader cell, `+4` nine member IDs | `SquadRecord`, `0x19` bytes. Five IDs at `+2`, five positions at `+7`. |
| Squad | `+0x0D` source, `+0x0E` fifteen draw bytes, `+0x1D` movement, `+0x1E` option, `+0x1F` preserved value | Last three map to `+0x18`, `+0x17` and `+0x0C` respectively. |
| Squad | `+0x20` capacity byte, `+0x22` ten halfword item IDs | Ten byte IDs at `+0x0D`. Capacity is recomputed. |
| `ArmyOrgLegion`, `0x0E` bytes | `+0` number, `+1` flags, `+2` five squad IDs, `+7` formation, `+8` count, `+9` capacity | `LegionRecord`, `0x0B` bytes. Same first seven bytes by role, formation at `+8`. |
| Legion | `+0x0A` movement, `+0x0B` derived value, `+0x0C` preserved byte, `+0x0D` source | First three map to `+9`, `+0x0A` and `+7` respectively. |

### Flags by owner

| Owner | Mask | Effect in this menu |
| :--- | :--- | :--- |
| Packed squad or legion | `0x01`, `0x04`, `0x80` | Active, lock, excluded from import when the high bit is set |
| Packed squad | `0x02` | Set on legion commander's squad during packing |
| Character status at `+0x33` | `0x02`, `0x04` | Squad leader and petrification |
| Working member or squad | `0x02`, `0x08` | Pending selection and assigned membership in the next larger group |
| Working member, squad or legion | `0x10`, `0x80` | Lock and contextual mark. The mark can disable a candidate or highlight a selection. |
| Working member | `0x20`, `0x40` | In a legion and Soldier group. `0x48` is an assigned Soldier. |
| Working member or squad | `0x82` | Pending plus marked. A newly allocated Soldier group gets `0xC2`. |
| W `+0xA4` | `0x08` | Paired editor has changes |
| W `+0xA4` | `0x10`, `0x40` | Request inventory or class gear comparison |
| W `+0xA4` | `0x20`, `0x80` | Apply inventory substitution or class defaults while computing a preview |
| W `+0xA4` | `0x100`, `0x400` | Trial leader from selected cell or selected member for attack totals |

## Squad formation

### Grid, cost and clearance

A squad has nine addressable cells and a budget of **five points**. Each occupied cell stores one member ID. `0xFF` means empty. ID 0 on the member list requests a new Soldier group. Packed empty member IDs and empty item IDs use zero.

Read the grid in increasing storage order. The second grid shows each cell's neighbor mask in hex. The attack row can change with the formation view, so these indices describe storage rather than facing.

```text
cell indices      masks
0  1  2           0B  1F  16
3  4  5           6B  FF  D6
6  7  8           68  F8  D0
```

`army_org_get_squad_slot_cost` scans all nine cells. Size 2 costs two points. Every other occupied size costs one. Soldier IDs use player row 0 for this sum. A large member still takes one stored ID and position. For a replacement the projected cost is the old cost
plus the entrant's weight minus the occupied target's weight. A result of 5 passes the cost test. A result of 6 or more fails.

For each set bit from 0 to 7 in `D_801EF474[cell]`, add the corresponding signed delta from `D_801EF480`. The deltas are `+4, +3, +2, +1, -1, -2, -3, -4`. Skip empty cells and the excluded member ID. `army_org_formation_slot_has_neighbor` tests any remaining
occupant. `army_org_formation_slot_has_large_neighbor` tests only size 2.

- A large entrant needs every adjacent cell clear, including diagonals. An entrant of any size cannot go next to an existing large member.
- A large member in cell 0 excludes 1, 3 and 4. A large member in cell 4 excludes all eight other cells.
- A large member at 0 and ordinary members at 2, 6 and 8 use five points and pass spacing. Moving the member at 2 to 1 keeps five points but fails spacing.
- `army_org_rebuild_formation_draw_masks` updates the separate drawing bytes. Changing those alone leaves the placement tests intact.

### Leaders and member selection

`army_org_is_character_available` requires a primary class, nonzero HP and clear petrification status. `army_org_is_protected_member` recognizes IDs 1 through 99 with primary class `0x51`, `0x52`, `0x53` or `0xA3`. The protection check only applies where the caller
invokes it.

`army_org_check_member_selection` returns -1 on success. It always checks for a primary class after the optional empty-ID test. The check mask and the working member flags are separate inputs.

| Check mask | Rejection or extra test |
| :--- | :--- |
| `0x01`, `0x02` | Workspace lock, then unavailability. Soldier availability here tests status mask `0x04`. |
| `0x04` | Restricted primary and related class combination described under class changes |
| `0x08`, `0x10` | Protected character, then current squad leader |
| `0x20`, `0x40`, `0x80` | ID zero, Soldier ID and empty ID respectively. The empty test runs first. |
| `0x100` | Apply the mode-specific filter, including leadership, changeable equipment or class restrictions |

`army_org_count_available_squad_leaders` scans characters 1 through 99 for a secondary class, clear member bits `0x0A`, nonzero leadership and availability. Creation uses mask `0x160` and mode 3 at selection and again at placement. The leader's ID goes in the cell
and the cell index goes in `leader`. The draft marks the chosen member `0x82`.

For an existing squad, `army_org_count_squad_leader_candidates` marks Soldiers and zero-leadership members with `0x80`. That scan has no HP test. `army_org_update_squad_leader_menu` rejects an empty cell, a protected current leader or a marked candidate. A
commander squad needs leadership **2** to keep command. If the candidate falls short, response 0 to `0x6002A` sets the new leader and disbands the legion. Declining keeps the original leader. Accepted changes call `army_org_set_squad_leader_slot` to set the
occupied leader cell and refresh movement.

### One squad at a time

`army_org_update_squad_creation_menu` uses row 30. `army_org_update_squad_edit_menu` uses the selected row and a preview copy. `func_000c7d6c` calculates the single-squad cursor restriction. `army_org_update_squad_slot_marker` writes the blocked marker.
`army_org_check_formation_action` separately returns a result and a message byte. Check both.

| Operation at `+0x182` | Confirmation behavior |
| :--- | :--- |
| 0, remove | Empty fails silently. Protected fails with `0x25`. A commander Soldier at the capacity boundary can return 1 with `0x80`. |
| 1, swap | Test entrant clearance. On the second pick also check the return cell for a displaced large character. Cost is unchanged. |
| 2, add or replace | Test duplicate, reserve, spacing, occupant protection, leader eligibility, legion effects and cost. |
| 6, leader | The action helper tests member mark `0x80`. The dedicated leader handler performs the other checks. |

For mode 2 the first applicable branch matters. In particular, the commander leadership case precedes cost.

| Message byte | Condition |
| :--- | :--- |
| `0x52`, `0x73` | Entrant already in any of the nine cells, or Soldier request with empty reserve |
| `0x22`, `0x21` | Large entrant has a neighbor, or the target has a large neighbor |
| `0x25` | Protected occupant would be replaced |
| `0x24`, `0x78` | Replacement leader has zero leadership, or fails availability when the old leader is a character |
| `0x81` | Replacing the legion commander's leader with leadership other than 2. Returns 2. |
| `0x55`, `0x23` | Cost reaches 6 with a large or other entrant respectively |
| `0x80` | Nonzero entrant would replace a commander Soldier with legion count equal to capacity. Returns 2. |

The squad menus translate `0x80` and `0x81` to `0x59` and `0x75` before displaying the message. A nonzero result with a high message bit does not automatically authorize the write. The dedicated removal action at ROM `0x000D4400` asks `0x40054` before a Soldier
removal at the commander limit. On acceptance it can trim the legion. `army_org_apply_squad_member_edit` releases the old member and applies the accepted edit. Removing the leader in mode 0 disbands the squad and can detach it or disband its legion.
`army_org_commit_squad` allocates a row and number for draft 30, links new members, updates free counts and refreshes the pack and lists.

### Moving between two squads

The paired editor at ROM `0x000D60BC` copies the chosen squads into rows 30 and 31. Positions 9 through 12 address the four holding bytes. `army_org_validate_member_move` uses the original squads for commander identity and the drafts for cost and Soldier counts. It
returns 0 for success, including a move entirely within holding. `army_org_check_member_move_message` converts a failure to `D_801EF487[code]` and returns 1 only for success. The message bytes below come from the Rev 0 table.

| Code | Message | First failing condition |
| :--- | :--- | :--- |
| 1 | `0x22` | Moving large member has another neighbor at the destination |
| 2 | `0x22` | Displaced large member has another neighbor at the source |
| 3 | `0x21` | Destination has a large neighbor other than the moving member |
| 4 | `0x25` | Protected moving member would leave its grid |
| 5, 6 | `0x69` | Selected leader would leave the source grid, or displaced leader would leave the destination grid |
| 7, 8 | `0x59` | Source or destination commander would lose a required Soldier cell |
| 9 | `0x23` | Either projected squad cost reaches 6 |

A transfer out means leaving for holding or for the other grid. Code 7 tests a moving Soldier against a character or gap. Code 8 tests a displaced Soldier against an incoming ID below 100. Each requires `draft Soldier cells + 1 == legion count`. A move within one
grid skips cost recomputation. Between grids subtract each departing occupant's weight and add the incoming weight. Holding itself has no squad cost. The paired size helper uses class pair `(1, 1)` for Soldier IDs.

`army_org_swap_workspace_member_slots` performs the accepted exchange and follows the leader cell within a grid. Leaving with occupied holding positions brings up `0x4006A`. The reset path reloads both originals and clears holding. With changes and no held members,
phase 15 after `0x50022` interprets 0 as proceed, 1 as resume and 2 as reload then resume. Only phase 16 copies both rows back and calls `army_org_refresh_squad` on each.

### Soldier headcount

A Soldier group contributes one occupied cell even when it contains three Soldiers. For positive `q = floor(maximum HP / 3)`, the replenishment count is zero at zero HP and otherwise `min(3, ceil(HP / q))` for positive HP. With maximum HP 101, a group at 34 HP
counts as two.

- A new group takes up to three from reserve. Three give full HP. One or two give `q` times the number taken. Allocation scans 120 slots starting at member ID 100, sets member flags `0xC2` and clears group status.
- `army_org_build_soldier_replenishment_list` walks led, unlocked squads in index order and cells in grid order. Include groups of one or two with status bit `0x04` clear. Demand is the sum of three minus each group's count.
- `army_org_replenish_soldiers_from_reserve` sets full HP when reserve covers the shortage. Otherwise it adds `q` times the remaining reserve and exhausts it. The return value counts Soldiers spent.

## Movement and pack capacity

For unit size, movement, leadership, item capacity, slot locks, defaults and preview coefficients, use the class pair rule. Let P and S be the character's primary and secondary class IDs. Use class row P when its related ID at `+0x45` equals S. Otherwise use row S.
The menu's effective class ID for promotion has a separate mapping.

### Movement priority

`army_org_get_squad_movement_type` takes the first five occupied cells in increasing order, using player record 0 for Soldier IDs. It reads class `+0x2C` once per member and zero-fills unused inputs. Large members contribute one value. The shared resolver at
`0x8016B088` compares each successive priority against all five inputs, returning the first match.

**Highest to lowest priority is 7, 2, 6, 3, 5, 4, 1. The fallback is 7.**

- The seven bytes of `D_80186FBC` contain no zero. A padded slot cannot win under the retail table.
- A Knight (2), Amazon (3) and Griffin (1) resolve to 2. Removing the Knight gives 3. A single 7 beats four 2s. Neither leader position nor majority changes the result.
- Squad `+0x1D` caches the result. `func_000bd26c` passes five squad movement bytes in legion slot order to the same address, supplying zero for each gap. Legion `+0x0A` caches that result.
- `army_org_refresh_squad` updates squad movement, linked legion values, commander capacity where applicable, member legion flags, pack capacity and formation draw masks. Use it as the reference for dependent writes.

### Item capacity and placement

`army_org_get_squad_item_capacity` sums class byte `+0x47` over **all nine positions**, skipping `0xFF`. For member 0 or an ID of at least 100, the calculation uses class pair `(1, 1)`. A Soldier group contributes one. A Knight contributes two and a Griffin
contributes three. Together with a Soldier group they give six pack positions. Size gives no extra multiplier.

`army_org_update_squad_item_capacity` recomputes that sum, copies nonzero IDs toward the front in encounter order, then clears positions from the new capacity through index 9. Each nonzero ID discarded releases one assignment. It stores the capacity in `item_count`
even for an empty pack. There is no explicit cap at ten in this calculation. The copy loop leaves moved sources intact. See [known quirks](#known-quirks) before changing pack compaction.

`army_org_build_squad_pack_item_list` scans 40 item rows for a nonzero ID, positive total and zero exclusion byte at item `+5`. The pack editor at ROM `0x000D70A0` uses the stock count as a final removal row and capacity minus one as the last pack index. A real
item needs a free copy both on selection and placement. Replacing an item releases one old assignment and adds one new assignment. Removal clears the slot and releases one assignment. Neither operation changes total stock.

## Legion organization

### Five slots and a variable capacity

`army_org_update_legion_creation_menu` rejects a seventh legion. `army_org_count_available_legion_commanders` requires a led, independent, unlocked squad whose leader is available and has leadership 2. `army_org_count_legion_commander_candidates` marks locked
squads, unavailable leaders and leaders without rating 2. The first choice goes into slot 0 of draft legion 10.

**Capacity includes the commander.** Add 1 to `army_org_count_squad_soldier_slots` for the squad in slot 0. Count one for each of its nine cells with ID at least 100 and different from `0xFF`. Neither HP nor reserve count enters the formula.
`army_org_count_legion_squads` separately counts nonempty links. Two Soldier cells permit three squads including the commander.

| Slot | Placement constraint | Consequence of removal |
| :--- | :--- | :--- |
| 0 | Occupied commander with leadership 2 | Dedicated removal asks to disband the legion |
| 1, 2 | Either can be filled independently | Pull slot 3 into 1 or slot 4 into 2, then clear the old slot |
| 3, 4 | Slot 3 requires 1. Slot 4 requires 2. | Leave a gap at the released position |

`army_org_move_legion_slot_cursor` uses `D_801EFF58`. A negative destination keeps the current slot. The cursor does no capacity checking. For slots 3 and 4 the assignment checks read the legion byte at the slot number. Since the squad array starts at byte 2, this
tests the required squad two positions earlier.

### Assigning, swapping and disbanding

1. In creation, `army_org_check_squad_selection` with mask `0x19` and mode 1 checks the index, leader, lock, pending bit `0x02` and availability. It returns -1 on success. The optional index test rejects IDs starting at 129. The slot picker repeats the check
   because navigation can change the candidate.
2. At a nonzero slot, reject an incoming protected leader. Filling a gap at capacity gives `0x40007`. Replacing an occupant can succeed at capacity. Missing support gives `0x40008`.
3. At slot 0, require `army_org_squad_leader_has_legion_leadership` and reject a protected outgoing commander. `army_org_update_legion_assignment_menu` also rejects a protected incoming leader before checking the slot. Creation checks the incoming protection only
   in its nonzero slot branch.
4. `army_org_assign_squad_to_legion_slot` unlinks any displaced squad, clears its members' legion marks and reduces the count. It restores an independent squad if the old assignment was live. It then links the incoming squad, increments the count, sets flags `0x82`
   on that squad and recomputes capacity for slot 0.
5. Creation phase 98 calls `army_org_commit_legion` for the first empty row among ten. It links the squads, subtracts newly assigned squads from the independent count, sets squad `0x08` and member `0x20`, increments legion count, assigns the first unused number
   from 1 through 6 and starts formation at 1. Existing assignments finalize through `func_000da964` without adding a legion or allocating a number.

If a replacement commander would leave the count above capacity, response 0 to `0x6001B` accepts the change and trims. `army_org_trim_legion_to_commander_capacity` recomputes capacity and drops occupied slots in order **4, 3, 2, 1** until count fits. For example, a
full legion reduced to three retains 0, 1 and 2. With slots 0, 1 and 3 filled, a reduction to two removes 3.

`army_org_update_legion_slot_swap_menu` requires an occupied source and a different destination. A protected commander cannot be swapped out. The trial must leave a qualified commander and both support relationships intact. A noncommand destination may be empty.
The shrink question here uses `0x4001B`. `army_org_update_legion_formation_menu` stores the confirmed zero-based position plus one. Back leaves the old formation intact.

`army_org_update_legion_removal_menu` rejects a locked legion. `army_org_detach_legion_squad` clears the squad link, flags and member `0x20`, restores one independent squad and performs the shifts above. Removing slot 0 checks protection and asks `0x6001C`.
Response 0 calls `army_org_disband_legion`. The squads keep their members. Their legion links are released and the legion order is compacted. `army_org_calc_legion_field_0b` computes `11 - occupied slots` separately from movement and capacity.

## Class changes

A class can be **undiscovered**, **absent from this family**, **visible but disabled**, or **blocked for the selected member**. Check the four decisions separately. The class preview and confirmation share data but do different work.

### IDs, unlocks and the visible list

1. Read P and S at player offsets `+0x11` and `+0x12`. Let M be `D_801EF3B8[P]` and R be M when nonzero, otherwise class P's related ID. The effective current class is M only when M is nonzero and P's related ID equals S. Otherwise it is S. `func_000d0150`
   initializes the current and selected classes and rebuilds the chart, list and counts.
2. `func_000c3dac` first visits primary-present player IDs 1 through 99. It marks M when nonzero, otherwise S, if that ID is below `0x51`. This first pass does **not** require a related-ID match. The second pass tests still-locked classes against characters 1
   through 98 using `func_000c3900`. Unlock bits use byte `floor(ID / 8)` and mask `1 << (ID % 8)`. Both mask tables use ascending powers of two.
3. Discovery requires a populated row and compatible masks. For an effective current ID at least `0x2A`, R must be 1 through `0x29`. The target's body code at class `+5` must equal the character's gender at `+0x14`, except for Lich (`0x26`). Apply the stat,
   alignment and Centurion gates below. For targets 2 through `0x50`, each nonzero default needs a stock row with a positive **total**. Even a fully reserved copy satisfies this discovery check.
4. `army_org_get_class_change_family` returns bits 8 through 11 of the class halfword. `army_org_get_class_category_mask` returns its low byte. Both return zero for IDs from `0x51` after byte narrowing. Bit `0x8000` controls sale of a whole set.
5. `army_org_build_class_change_list` normally lists unlocked IDs in the selected family up to the `0xFFFF` table terminator. Family 1 also admits `0x26` and `0x2B`. Family 2 also admits `0x26`. Family 0 shows only the selected ID, disabled. Mark `0x80` on the
   current ID, on choices outside active source families 1, 2 and 5, or on failure of `army_org_can_change_class`. Disabled entries count toward list length. `army_org_handle_class_grid_input` reads the low seven bits of the selected ID.

These are the nonzero mapping bytes between `0x801EF3B8` and the neighbor masks, with indices and values in hex.

| P | 5A | 5B | 5E | 75 | 76 | 77 | 78 | 79 | 7A | 7B | 7C |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| M | 18 | 20 | 23 | 08 | 06 | 12 | 0D | 27 | 1F | 19 | 15 |

### Member and destination checks

The class action uses `army_org_check_member_selection` with mask `0x1F7` and mode 6. It excludes empty or primary-absent records, ID zero, Soldiers, locked or unavailable members and current squad leaders. For P at least `0x51`, mask `0x04` rejects S in
`0x24-0x26` or R outside `1-0x29`. Mode 6 rejects S in `0x24-0x26` or `0x2A-0x30`, and S at least `0x2A` when R lies outside `1-0x29`. `army_org_mark_class_change_candidates` is a list marking pass. Confirmation repeats the member check.

`army_org_class_change_masks_compatible` is directional. Discovery has a separate inline copy.

| Source category mask | Required relationship |
| :--- | :--- |
| 1 or 2 | Source and target share a mask bit, and either IDs are equal or the source family is nonzero |
| 8 | Source and target both have family 5 |
| Anything else | Reject |

`army_org_can_change_class` resets `+0x5ED`, checks compatibility, then compares **stored** stats and alignment. The six minima use STR, VIT, INT, MEN, AGI and DEX, in that order. Both alignment endpoints are inclusive. A byte equal to `0xFF` skips just that test.
The decoded retail rows use numeric limits, including zero. Equipment bonuses do not help meet the minima. There is no direct level threshold or second gender comparison in this qualifier.

For a different class, inspect all four target slots and test each nonzero default independently.

- `func_000bec90` accepts an ID found in any stored override or any current class default, including a covered default.
- Otherwise a missing stock row fails. A free copy passes. If all copies are reserved, `army_org_is_class_change_purchase_blocked` tests equipment byte `+0x1A` bit `0x80`. A set bit blocks buying the missing copy. A clear bit counts a needed purchase.
- Only a still valid change with purchases tests the parent state and funds. A nonnull parent with halfword value 3 at `+4` blocks it. Otherwise Goth must cover the shortfall price. Equal funds pass.
- Finally both Centurion rows (`0x22` and `0x23`) require event flag 3 set **and** player `field_36 == 99`. Discovery uses the same pair of conditions. Level is byte `+0x13`, experience is `+0x35` and this extra byte is `+0x36`.

There is no separate consumable-item test in those two qualification routines. Item-specific restrictions enter through default **equipment**. For example, Lich requires gear ID 271, Ring of the Dead. Vampire `0x2B` includes IDs 217 and 270, Count's Garment and
Bloody Emblem. Those three equipment records block purchases. Each must already be covered by a held ID or a free copy.

| Error byte | Confirmation message | Meaning |
| :--- | :--- | :--- |
| 0 | `0x40039` on ordinary failure | Stat or alignment shortfall, or a stock miss that did not write a later reason |
| 1 | `0x40037` | Incompatible classes |
| 2 | `0x4006B` | Centurion condition failed |
| 3 | `0x40005` | Equipment failure |
| 4 | `0x4003B` | Insufficient Goth |
| 5 | `0x4007B` | Parent state blocks purchase |

Read this byte immediately after a failed call. The list and count builders reset it by calling the qualifier again. The caller separately rejects the same effective class with `0x40038`. It requests extra confirmation `0x4006C` for `0x26`, `0x2B`, `0x2C` or
failure to qualify for the previous effective class. A nonzero cost prompts `0x4003C`.

### Retail thresholds and set prices

Resource key `0x01E39C4E` plus archive base `0x00594280` gives ROM `0x023CDECE`. The four-byte length is `0x17C`. The following compressed stream begins with decoded length `0x288`. After decompression, read eight bytes at `8 * target ID` from the buffer pointed to
by W `+0x80`. The table below includes destination families 1, 2 and 5 and the two extra family exceptions. Names come from the class records. Values are decimal except the class ID. The last column sums the four defaults for rows with `0x8000` set. An unlock is
still required. `n/a` means the whole set lacks that listing bit.

| Class | Family / mask | STR | VIT | INT | MEN | AGI | DEX | Alignment | Set Goth |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| `0x02` Fighter | 1 / 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0-100 | 190 |
| `0x04` Amazon | 2 / 2 | 0 | 0 | 0 | 0 | 0 | 0 | 0-100 | 110 |
| `0x05` Knight | 1 / 1 | 72 | 67 | 0 | 0 | 0 | 0 | 40-100 | 570 |
| `0x06` Berserker | 1 / 1 | 72 | 67 | 0 | 0 | 0 | 0 | 0-60 | 220 |
| `0x07` Fencer | 1 / 1 | 72 | 0 | 0 | 0 | 0 | 62 | 30-100 | 250 |
| `0x08` Phalanx | 1 / 1 | 76 | 70 | 0 | 0 | 0 | 0 | 20-80 | 570 |
| `0x09` Beast Tamer | 1 / 1 | 72 | 67 | 0 | 0 | 0 | 0 | 0-60 | 120 |
| `0x0A` Doll Master | 1 / 1 | 0 | 0 | 60 | 66 | 0 | 65 | 20-80 | 210 |
| `0x0B` Ninja | 1 / 1 | 0 | 0 | 0 | 0 | 52 | 59 | 0-60 | 260 |
| `0x0C` Wizard | 1 / 1 | 0 | 0 | 57 | 63 | 0 | 0 | 0-60 | 190 |
| `0x0D` Archer | 2 / 2 | 72 | 0 | 0 | 0 | 0 | 69 | 20-80 | 190 |
| `0x0E` Dragon Tamer | 2 / 2 | 72 | 57 | 0 | 0 | 0 | 69 | 30-90 | 200 |
| `0x0F` Valkyrie | 2 / 2 | 72 | 57 | 62 | 0 | 0 | 0 | 40-100 | 410 |
| `0x10` Witch | 2 / 2 | 0 | 0 | 65 | 68 | 0 | 72 | 0-60 | 300 |
| `0x11` Sorceress | 2 / 2 | 0 | 0 | 62 | 65 | 0 | 0 | 0-60 | 240 |
| `0x12` Cleric | 2 / 2 | 0 | 0 | 59 | 62 | 0 | 0 | 45-100 | 130 |
| `0x13` Paladin | 1 / 1 | 117 | 103 | 0 | 0 | 0 | 89 | 60-100 | 1060 |
| `0x14` Dragoon | 1 / 1 | 127 | 111 | 0 | 0 | 0 | 95 | 0-100 | n/a |
| `0x15` Black Knight | 1 / 1 | 117 | 112 | 0 | 0 | 0 | 0 | 0-40 | n/a |
| `0x16` Sword Master | 1 / 1 | 127 | 0 | 0 | 0 | 0 | 117 | 40-100 | 420 |
| `0x17` Cataphract | 1 / 1 | 124 | 130 | 0 | 0 | 0 | 0 | 30-80 | 1350 |
| `0x18` Beast Master | 1 / 1 | 117 | 103 | 0 | 0 | 0 | 0 | 0-45 | 270 |
| `0x19` Enchanter | 1 / 1 | 0 | 0 | 110 | 106 | 0 | 115 | 25-75 | 500 |
| `0x1A` Ninja Master | 1 / 1 | 0 | 0 | 94 | 0 | 102 | 99 | 0-40 | 510 |
| `0x1B` Archmage | 1 / 1 | 0 | 0 | 123 | 107 | 0 | 0 | 0-40 | 410 |
| `0x1C` Diana | 2 / 2 | 116 | 0 | 0 | 0 | 0 | 124 | 20-70 | 480 |
| `0x1D` Dragon Master | 2 / 2 | 127 | 112 | 0 | 0 | 0 | 113 | 50-90 | 510 |
| `0x1E` Freya | 2 / 2 | 116 | 101 | 106 | 0 | 0 | 0 | 60-100 | 730 |
| `0x1F` Siren | 2 / 2 | 0 | 0 | 125 | 128 | 0 | 0 | 0-45 | 540 |
| `0x20` Priest | 2 / 2 | 0 | 0 | 109 | 112 | 0 | 0 | 65-100 | 530 |
| `0x21` Princess | 2 / 2 | 0 | 0 | 0 | 0 | 0 | 0 | 70-100 | n/a |
| `0x22` Centurion | 1 / 1 | 0 | 52 | 62 | 52 | 0 | 54 | 0-100 | 570 |
| `0x23` Centurion | 2 / 2 | 0 | 50 | 68 | 55 | 0 | 52 | 0-100 | 590 |
| `0x26` Lich | 0 / 3 | 0 | 0 | 44 | 51 | 0 | 0 | 0-30 | n/a |
| `0x27` Hawkman | 5 / 8 | 0 | 0 | 0 | 0 | 0 | 0 | 0-100 | 190 |
| `0x28` Vultan | 5 / 8 | 103 | 0 | 0 | 0 | 97 | 80 | 40-100 | 410 |
| `0x29` Raven | 5 / 8 | 99 | 0 | 0 | 0 | 93 | 77 | 0-60 | 570 |
| `0x2B` Vampire | 0 / 1 | 0 | 0 | 52 | 63 | 54 | 0 | 0-50 | n/a |

### Chart, availability and live commit

`army_org_build_class_requirement_chart` uses a maximum of 135 for a current size 2 member, otherwise 185. It clips both values, raises the target to at least the base and exaggerates a remaining gap of 1 through 15 by adding 16, capped at the maximum. A stat of 80
against 85 plots 80 against 101. The qualification threshold stays 85. Bits 0 through 5 at `+0x7C` record raw stat shortfalls. Bit `0x40` records alignment outside the bounds. The base and requirement radii use 24 and 24.5 respectively. The graph does not test
gear, funds or the event flag.

`army_org_count_class_change_availability` counts current holders C and other qualifiers Q among primary-present IDs 1 through 99. The three halfwords at `+0x1BF6`, `+0x1BF8` and `+0x1BFA` are `C`, `C + min(Q, free copies of each nonzero default)` and `C + Q`. With
no defaults the middle result is C + Q. The count loop does not apply the complete member selection mask.

`army_org_calc_class_change_equipment_cost` builds four stored and four effective gear IDs, zeroing duplicate pairs. For each nonzero target default, add its full price only if it has no free copy and no match in that buffer. A covered default can therefore pass
the held-gear test and still contribute to the price. No temporary copy is consumed during either check.

The class action at ROM `0x000CDDF0` recalculates and subtracts the cost at step 3. A later animation step applies the change.

1. Release reservations for the old stored overrides and old defaults separately, then clear the four stored slots.
2. If P has no related class, set both IDs to the target. Otherwise keep P and set S to the target, except that a target equal to M restores P's related ID as S.
3. Resolve defaults with the target as both class arguments. Initialize missing inventory rows. Increment the reserved count for each default. When no free copy exists, increment total as well.
4. For an assigned member, update squad pack capacity and movement. The immediate legion comparison samples movement twice after the class write. Check the later squad refresh as well when tracing a stale legion icon.

## Inventory and reservations

`InventoryEntry` and `ScenarioInventory` have the same four-byte layout. Keep three numbers separate.

| Value | Equipment | Pack item |
| :--- | :--- | :--- |
| ID at `+0`, halfword | `equipment_id` | `field00` |
| Reserved at `+2`, byte | `equipped_count` | `field02`, copies assigned to squad packs |
| Total at `+3`, byte | `total_count` | `field03` |
| Available | Total minus equipped | Total minus assigned |

There are `0x116` equipment rows and `0x28` item rows. The lookup miss is `0x1FF`. `army_org_build_class_equipment_indices` uses `0xFFFF` for an empty default. Stock index zero is valid. For the highlighted inventory row, read the signed position at `+0x1BDA`, then
the halfword at `+0x1BEE + 2 * position`, then the ID from that stock record. Using the position as an ID gives wrong results after sorting.

`army_org_build_filtered_inventory_list` requires a nonzero ID and positive total. Fully reserved rows can appear. Subtract one from the tab code to obtain the filter. Tabs 1 through 6 select equipment categories 21-22, weapons (1-13 or 24), 23, 14-15, 16-20 and 25
respectively. Tab 7 excludes item categories 3 and 4. Tab 8 keeps just those two.

The equipment recount reserves both class defaults and stored overrides for occupied player rows 1 through 99. It also counts each nonzero item in the ten positions of active packed squads. Equal stored and default IDs would count twice. For example, seven copies
with five reserved leave two for sale. Moving one free copy to a pack leaves one available and seven total.

- `army_org_count_or_remove_squad_items` visits all ten slots of led, unlocked squads. `army_org_count_or_remove_equipment_overrides` visits unlocked characters with a secondary class and skips default gear. A nonzero removal argument clears matches and reduces
  reservations without reducing totals.
- `army_org_update_item_use_menu` requires mask `0x01` set at item `+9` and an unassigned copy. Failure gives `0x40018` or `0x40017` respectively. Target confirmation spends one copy, including for a group.
- Treat 99 as the normal stack ceiling for trade planning. The set buyer enforces it against **total** equipment stock. The item and equipment counts are bytes. Some award paths clamp at 99, while the class change writer increments directly. A field's width alone
  does not establish the allowed purchase quantity.

## Equipment previews and live changes

### Resolving a slot

Player records have stride `0x38` and scenario records `0x34`. Table mode low byte zero selects players. Menu slots 1 through 4 address stored halfwords `+0x2A`, `+0x2C`, `+0x2E` and `+0x30`. `army_org_get_character_equipment` uses a nonzero stored ID, otherwise
the class default from `+0x2E` through `+0x34`. Class `+0x36` masks slots 1 through 4 with `0x01`, `0x02`, `0x04` and `0x08`. Set means locked.

`func_000d16d0` uses member mask `0x1E3` and mode 1, which requires at least one nonzero unlocked default. `army_org_build_matching_equipment_list` lists positive-total gear with the same category result as the effective item. A slot must have an effective item and
be unlocked to open. At phase 8, confirm checks the current item, candidate rank, slot lock, changed ID and stock. Rank zero gives `0x40062` even for a default. Empty or locked gives `0x4000C`.

A new override needs spare stock. Returning to the default uses the existing reservation. Release the outgoing override if present, call `army_org_set_stored_equipment_slot` with zero for the default or the new ID, then reserve only a new override. Totals and raw
character stats remain unchanged. Back before confirmation clears the preview.

### Signed bonuses and resistances

`army_org_draw_defense_preview` translates request bits `0x10` and `0x40` to temporary calculation bits `0x20` and `0x80`. Inventory wins if both are set. Under `0x20` substitute the highlighted inventory ID only for the selected nonempty effective slot. Under
`0x80` use all class defaults. With neither, use the four effective IDs.

| Routine | Sum |
| :--- | :--- |
| `army_org_sum_class_equipment_stat_bonus` | Signed contributions from nonzero defaults |
| `army_org_sum_preview_stat_bonus` | Signed contributions from nonzero preview IDs |
| `army_org_sum_preview_resistance_bonus` | Signed alternate callback for all four preview IDs, including zero |

The returns are signed halfwords. The pointer words of `table_000dbcd0` resolve to the following signed byte adjustments.

| Indices | Meaning in order | Equipment offsets in order |
| :--- | :--- | :--- |
| Stat 0 through 5 | STR, VIT, INT, MEN, AGI, DEX | `0x0A`, `0x0E`, `0x0B`, `0x0F`, `0x0C`, `0x0D` |
| Alternate 0 through 6 | Physical, air, fire, earth, water, virtue, bane | `0x11` through `0x17` |
| Alternate 7 | Null pointer in Rev 0 | No callable eighth adjustment |

Equipment ID `0x84` substitutes player row 1's corresponding raw stat divided by 20 and narrowed to a signed byte for each stat bonus. `army_org_draw_equipment_stat_comparison` compares raw plus current bonuses with a separate candidate sum before capping display
at 999. Two values displayed as 999 can still produce an increase arrow.

### Attack and defense math

Let `B0` through `B5` be the stat sums and `R0` the physical resistance sum. Unprefixed stats are raw. PA, MA, PD and MD are class coefficients at `+0x3D` through `+0x40`. Use single precision in the written order. `U` denotes conversion to an unsigned halfword,
truncating ordinary in-range positive values.

```text
A(c,x,y) = c / 20 * (x + 50) / 50 * (y + 100) / 100
D(c,x,y) = c / 20 * (x + 25) / 25 * (y + 100) / 100
Z = secondary class physical resistance at +0x25 + R0

Physical attack  = U(U(A(PA + B0, STR, DEX + B5)) * physical row factor)
Dexterity attack = U(U(A(PA + B0, DEX, VIT + B5)) * physical row factor)
Magic attack     = U(U(A(MA + B2, INT, MEN + B3)) * magic row factor)
Physical defense = U(D(PD, VIT + B1, STR + B0) * (Z + 50) / 75)
Magic defense    = U(D(MD, MEN + B3, INT + B2) * (Z + 50) / 75)
```

`data_000dc600` gives physical factors `1.05, 1.00, 0.95` and magic factors `0.95, 1.00, 1.05` for rows 0, 1 and 2. `army_org_calc_preview_physical_attack_power` and `army_org_calc_preview_magic_attack_power` truncate before and after applying those factors.
`army_org_calc_preview_dexterity_attack_power` does the same and adds the DEX bonus to **VIT**. `army_org_calc_preview_physical_defense` and `army_org_calc_preview_magic_defense` both use physical resistance. An elemental resistance bonus alone does not enter
either displayed defense formula.

The four maps in `data_000dbdd8.rows` assign attack rows to cells. In grid order their triples are `222 111 000`, `000 111 222`, `210 210 210` and `012 012 012`. A triple gives the row index for each of three consecutive cells.

`army_org_calc_member_row_attack_total` resolves the row attack and requires attack byte `+7` to be 1 or 2 for nonzero power. Category 3 uses magic, 4 and 5 use dexterity and the remainder use physical power. Multiply by the row attack count. Add one to that count
first if the reference leader is a different member with secondary class `0x21`, nonzero HP and clear status `0x04`. At W `+0xA4`, `0x100` takes precedence over `0x400`. Both fall back to the actual leader if the selected cell is empty. These are menu estimates.
Use the battle calculation separately when tuning actual damage.

## Shop and trade

This menu sells spare inventory and buys complete class equipment sets. A class change charges a third price, the member's shortfall.

| Action | Per-unit price | Quantity limit | Global write |
| :--- | :--- | :--- | :--- |
| Sell | `floor(table price / 4)` | Total minus reserved | Reduce total, credit Goth up to 9,999,999 |
| Buy a class set | Sum of every nonzero default's full price | Minimum of 99, room in each stack and affordable sets | Add total for each slot, subtract Goth |
| Change class | Sum of uncovered target defaults | One member per confirmation | Debit cost, replace reservations and add missing copies |

### Buying a set

`army_org_build_purchasable_class_list` requires the unlock bit and class table flag `0x8000`. It marks `0x80` for insufficient funds or any existing required stack at 99 or above. `army_org_get_class_equipment_set_price` counts every nonzero default slot,
including repeats and gear already owned.

With positive price P and valid stock rows, `army_org_get_class_equipment_set_purchase_limit` computes `min(99, floor(Goth / P), 99 - total for each required slot)`. Confirmation checks funds (`0x4004E`) before the maximum (`0x4004F`). The purchase action at ROM
`0x000CD3E8` adds each batch to each required total and subtracts `P * batch` in phase 5. It can initialize a missing row with `army_org_find_empty_equipment_inventory_slot`. Buying alone reserves nothing.

**Knight example.** Baldr Sword, Plate Armor, Kite Shield and Armet cost 150, 230, 70 and 120 Goth. A complete set costs 570. With 1,200 Goth and 98 Plate Armors, room for one armor limits the order to one set. For a qualifying class change missing only the Armet,
a purchasable stock row with no free copy instead adds 120 Goth.

### Selling and quantity input

`army_org_update_inventory_sale_menu` reads the equipment price halfword at `+8` for tab codes below 7 or item price at `+6` otherwise. Equal reserved and total counts give `0x40014`. Phase 2 can cancel back to quantity 1. Phase 3 writes the sale.
`army_org_draw_sale_quantity_and_total` multiplies the truncated unit price by quantity before any balance cap.

`army_org_adjust_transaction_quantity` starts from the caller's minimum 1 and step index 0. Directions 0 and 1 add and subtract the step. Direction 2 advances when the maximum covers the next step. Direction 3 backs down. The table is
`1, 10, 100, 1000, 10000, 100000`. For a maximum of 99, only 1 and 10 are reachable. Both transaction writers process batches when `frame % 3 == 0`. Take 10 when at least 11 remain, otherwise take 1. A quantity of 10 takes ten single updates. A quantity of 11 takes
two updates.

At a listed price of 103, twelve copies give `12 * 25 = 300` Goth in batches 10, 1 and 1. Starting at 9,999,900, only 99 Goth fit. All twelve copies still leave total stock. Reservations stay fixed. Selling the last copy rebuilds the filtered list. The sale path
does not explicitly clear the zero-total row's ID.

## Modder's cookbook

These recipes are for a modified game. Keep the exact Rev 0 build as a comparison point. Record the expected changed bytes and any layout changes. Test the edit, cancel path, menu exit and re-entry on a copy of a save. Use the [file
map](#system-architecture-and-file-map) to locate each edit.

### How to change the five-point budget or large-unit spacing

1. In `army_org_roster_and_equipment.c`, change `army_org_get_squad_slot_cost` only if the weight of an occupant changes. To change the ceiling, replace the three rejection thresholds in `army_org_check_formation_action`, `army_org_validate_member_move` and
   `func_000c7d6c` in `army_org_formation_and_class_checks.c` and `army_org_formation_cursor.c`. For a four-point maximum reject projected costs of 5 or more. Apply any new weights to the entrant and displaced terms too.
2. Raising the ceiling to six can admit six ordinary members. The packer has just five pairs and movement has five inputs. Either preserve a separate five-occupant check or redesign the packed record, conversion, movement and comparison buffers together.
3. To allow diagonal proximity only, keep the eight offsets and clear diagonal bits `0xA5` from each neighbor mask. The center mask becomes `0x5A`. Check the reverse move as well as the destination and compare the resulting draw masks.
4. Exercise a corner, edge and center, a displaced large unit, a Soldier replacement and a two-grid swap at the exact limit.

### How to change leadership or give a legion more capacity

- Change class `+6` for a specific leader. Compare `army_org_count_available_squad_leaders`, `army_org_count_squad_leader_candidates` and `army_org_count_available_legion_commanders`. Test leadership 0, 1 and 2, including replacing the commander.
- For a bonus squad without changing the five links, use a bounded rule such as `min(5, 2 + Soldier cells)`. Keep `army_org_count_squad_soldier_slots` a literal count. Apply the new formula in `army_org_legion_organization_menus.c` to assignment and all commander
  trial checks, and in `army_org_squad_workspace.c` to commit, refresh and trim. Update `army_org_unpack_workspace`, both formation validators, the cursor boundary and the removal action at ROM `0x000D4400`. For a capped bonus, compare **capacity after removal**
  with occupied count. Equality before removal alone can give a false warning.
- A sixth link also needs wider rows, support rules, cursor data, projections and movement inputs. More than six legions instead affects `func_000da69c`, the six selection indices, list scans and packed source reservations. Test a full legion, a commander
  replacement, a gap at 3 and removal of the last required Soldier.

### How to change movement priority or pack size

- For movement, reorder the seven bytes at ROM `0x0005CEBC`. Moving 1 ahead of 2 makes 1 win that pair. Retain each desired ID once. The resolver is shared. Compare `army_org_get_squad_movement_type` and `func_000bd26c` in `army_org_lists_and_squad_properties.c`
  before and after `army_org_refresh_squad`, then verify the packed values.
- For a single class, change `+0x47` at `0x0005DB14 + 0x48 * class ID + 0x47`. For a global rule, align `army_org_get_squad_item_capacity` and `army_org_update_squad_item_capacity` with the projected total at ROM `0x000C0EDC`. Check a full pack when a member leaves
  or changes class.
- Above ten items, widen both row formats and update packing, recount, removal, the pack action at ROM `0x000D70A0`, `army_org_draw_squad_item_icons` and `army_org_draw_squad_pack_list`. Verify that assigned plus available still equals total.

### How to relax a promotion or allow any supported class change

1. For one threshold, edit the **decoded** row. Knight's STR is at decoded offset `0x28`. Lower 72 to 70, preserve the other seven bytes, then recompress and check the archive length and following resource placement. Test STR 69 and 70 with VIT 67, alignment 40 and
   the same gear. Changing the chart alone cannot qualify a member.
2. For free choice among supported destinations, explicitly decide which populated classes can be targets. In `army_org_class_change_and_selection_rules.c`, adjust `army_org_build_class_change_list` to enumerate them regardless of family and unlock state. Keep a
   count, terminator, valid IDs and same-class handling. Review `func_000d0150` in `army_org_class_change_preview.c`.
3. Align `army_org_check_member_selection` mode 6, `army_org_mark_class_change_candidates` and `army_org_can_change_class`. Change the matching discovery conditions in `func_000c3900` and `func_000c3dac` if other lists should reflect the same access. Preserve
   bounds, occupied-character checks and the leader invariant unless you also implement a replacement leader path.
4. For free gear, change the quoted cost, purchase checks and actual debit together. Decide how to supply each missing default. Do not return success for arbitrary IDs. The live writer still indexes class rows and stock and reserves every default. Test a locked
   class, an already unlocked class, a mapped character, both Centurions, a blocked item and a missing stock row.

### How to change equipment comparisons or trade prices

- For a slot lock, edit class `+0x36` and check `func_000d16d0` in `army_org_member_rename_and_equipment.c`. For compatibility, coordinate `army_org_build_matching_equipment_list` with phase 8. Try a reserved default and a fully reserved override.
- For a preview coefficient, check `army_org_equipment_stat_previews.c` and `army_org_calc_member_row_attack_total`. Compare the highlight, confirmed gear and reopened screen. A change to a shared class coefficient can affect battle too.
- For half-price resale, change both `price >> 2` branches to `price >> 1` in `army_org_update_inventory_sale_menu` in `army_org_menu_input_and_inventory.c`. Match the unit-price calculation used by `army_org_draw_sale_quantity_and_total` in
  `army_org_inventory_trade_and_squad_panels.c`. A price of 103 should then give 51 per copy.
- Change the 9,999,999 clamp in sale phase 3. If raising it past seven digits, inspect `army_org_draw_sale_goth_balance`, `army_org_draw_window_goth_balance` and the order display. Test a balance one below the cap and a sale while already capped.
- For a different set limit, align `army_org_get_class_equipment_set_purchase_limit`, `func_000bf88c` and `army_org_draw_class_set_stock`. For set discounts, align the price getter, affordability division, order display, `army_org_draw_class_set_price_and_counts`
  and the actual batch debit. Try quantities 1, 10, 11 and the last available space.

## Known quirks

- **Stock override on entry.** After discovery, mode 0 of `army_org_update_menu` sets totals below 99 to exactly 98 for nonzero item and equipment IDs if both calls with argument `0x20` succeed and input mask `0x08` is set. It leaves reservations and Goth alone.
- **Gapped packs.** A prefix `[0, X, 0]` becomes `[X, X, 0]` before trimming because the move leaves its source intact. Capacity 2 can retain both IDs. Capacity 1 clears the second and releases a reservation. This describes the loop for that input.
- **Stock indexing.** `army_org_count_class_change_availability` narrows a lookup to one byte. Index 256 becomes 0 and a miss becomes 255. The set limit uses the full lookup without checking a miss and divides by price without checking zero. The free-row helper
  returns `0x116` on exhaustion. Keep enough valid rows for new gear.
- **Repeated defaults.** Cost and qualification can reuse one held or free copy. Whole-set room is checked per slot against the same initial total. The writer increments for every slot. Test duplicate IDs explicitly when designing a set.
- **Soldier edge cases.** `army_org_count_soldiers_from_hp` counts at least one for a refund even at zero HP. `func_000b86c4` returns 220 if its scan finds no free slot. The holding buffer starts at that member index.
- **Two placement checks.** Single-squad target weight subtraction indexes the occupant directly even for a Soldier. The whole-squad sum substitutes player row 0. The removal marker tests secondary IDs `0x51-0x53`, while protection uses primary IDs.
- **Formation comparison.** The projected pass reuses five movement inputs after the current pass. A shorter trial can leave old trailing values. Removing a leader zeros projected attack, combined defense, movement and capacity.
- **Legion cleanup.** The trim helper clears member `0x20` in the commander squad during its scan. Its drop loop clears squad links and flags without clearing the dropped squads' member bits there. Inspect the subsequent refresh.
  `army_org_find_squad_slot_in_legion` scans nine bytes from a five-slot array, so a stale link can match a later field.

## Open Unknowns

- Player `+0x36` must equal 99 for Centurion. Its full gameplay meaning and the story interpretation of event flag 3 remain unresolved here.
- Working member bit `0x04` is cleared during edits. Its general purpose is unresolved. The character status byte uses a separate bit for petrification.
- The menus preserve squad `+0x1F` and legion `+0x0C`. Item 20 can raise the former. The full gameplay roles of those fields and legion `+0x0B` need traces.
- The numeric movement priority is known. Terrain names for every movement ID, all category mask labels and the story names of parent states are outside the established mapping.
- Controlled input traces are still needed to show which ordinary play sequences expose the stock and preview edge cases above.
