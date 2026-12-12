# World Map, Campaign and Save Systems

This guide describes the checks and writes visible in US Rev 0 C. The cookbook tests are for a modified build.
Keep a known-exact baseline and use copies of save data when testing changes.

## System Architecture and File Map

The map controls travel and campaign commands. The name and Pak loader handles editing and transfers.
Descriptor 15 presents start, load and summary scenes. The dispatchers build panels and battle scenes.

Headers are relative to `include/game/`. Several menu structures are local to their source file.
Offsets are in bytes from the named base. Timings count calls to the indicated update unless stated otherwise.

| Source | Responsibility | Key headers |
| :--- | :--- | :--- |
| `src/lib/loader_00079730/world_map_controller.c` | Map entry, navigation, travel and command phases | `cold_boot_loader_79730.h`, `story_event_entry.h` |
| `src/lib/loader_00079730/world_map_routes_and_menu_helpers.c` | Packed path changes, weighted search, command gates and recovery | `cold_boot_loader_79730.h`, `character_record.h` |
| `src/lib/loader_00079730/world_map_menu_panels.c` | Command strip, options, save previews and squad prices | `cold_boot_loader_options.h`, `cold_boot_loader_panels.h` |
| `src/lib/loader_00079730/world_map_markers_and_date.c` | Calendar strip, traveler, node tiles and route dots | `cold_boot_loader_79730.h` |
| `src/lib/loader_00079730/campaign_class_default_equipment.c` | Default item replacement and inventory counts | `character_equipment_preview.h`, `character_record.h` |
| `src/lib/loader_00079730/world_map_formation_and_font.c` | Formation masks, sprite palettes and map font | `scenario_formation_display.h`, `member_sprite_count.h` |
| `src/lib/loader_00071280/campaign_name_date_and_pak_menus.c` | Name and date editors, Pak directory and transfers | `cold_boot_071280.h`, `nu_cont_pak_file.h` |
| `src/lib/loader_00071280/campaign_name_date_and_pak_panels.c` | Keyboard, converted date, note previews and recovery prompts | `cold_boot_071280.h`, `cutscene_panels.h` |
| `src/overlays/descriptor_15/campaign_start_menu_and_scene_resources.c` | Start choices, archive access, image and framebuffer setup | `boot_mode_message_fields.h`, `descriptor_15_image_scene.h` |
| `src/overlays/descriptor_15/campaign_intro_scene.c` | Intro animation slots, progression and skip handling | `descriptor_15_animation_calls.h`, `descriptor_15_frame.h` |
| `src/overlays/descriptor_15/campaign_music_menu.c` | Music list, playback and cursor feedback | `army_org_list_cursor.h`, `panel_constructor.h` |
| `src/overlays/descriptor_15/save_menu_load_scene.c` | Slot images, selection, result application and cleanup | `descriptor_15_archive.h`, `descriptor_15_image_slots.h` |
| `src/overlays/descriptor_15/cutscene_caption_tasks.c` | Task allocation, stepping and fades | `descriptor_15_tasks.h` |
| `src/overlays/descriptor_15/cutscene_caption_sequence.c` | Caption records, slide requests and scene updates | `descriptor_15_tasks.h`, `descriptor_15_image_slots.h` |
| `src/overlays/descriptor_15/cutscene_slide_renderer.c` | Slide layers, pose drawing, sorting and blending | `descriptor_15_draw_entry.h`, `descriptor_15_scene_record.h` |
| `src/overlays/descriptor_15/cutscene_slide_art.c` | Image unpacking, unit and object tables, color interpolation | `descriptor_15_indexed_pixels.h` |
| `src/overlays/descriptor_15/campaign_summary.c` | Campaign statistics, reveal timing and glyphs | `descriptor_15_frame.h`, `descriptor_15_palette.h` |
| `src/overlays/descriptor_15/cutscene_background_decode.c` | Background task submission, buffers and decode completion | `boot_memory_copy.h`, `combat_draw_commands.h` |
| `src/lib/dispatcher_00286bd0/cutscene_chapter_and_mission_cards.c` | Card image setup, reveal and fade | `chapter_card.h`, `cutscene_scene.h` |
| `src/lib/dispatcher_00286bd0/cutscene_panel_scene_and_subject_grid.c` | Visibility, timestamps, subject data and grid connections | `cutscene_panel_timestamp.h`, `cutscene_sprite_subject.h` |
| `src/lib/dispatcher_00286bd0/cutscene_panel_grid_cursor_and_bounds.c` | Grid movement, clipping, hit tests and bounds | `cutscene_panels.h`, `cutscene_sprite_rect.h` |
| `src/lib/dispatcher_00286bd0/cutscene_panel_graphics.c` | Panel resources, sprites, borders and scrollbar | `cutscene_panel_resource.h`, `cutscene_sprite_subject.h` |
| `src/lib/dispatcher_00286bd0/cutscene_panel_text.c` | Filtered titles, date grouping, substitutions and wrapping | `cutscene_panels.h`, `clock420.h` |
| `src/lib/dispatcher_00286bd0/cutscene_panel_draw.c` | Visible list rows, subject names, text and choices | `cutscene_panels.h`, `ovl14_names.h` |
| `src/lib/dispatcher_00286bd0/cutscene_panel_presets_and_input.c` | Panel presets, selection results and closing | `cutscene_panels.h`, `cutscene_scene.h` |
| `src/lib/dispatcher_002a8d20/cutscene_battle_camera_and_actor_poses.c` | Scene manager, actor slots, pose requests and camera | `resource_dispatcher_types.h`, `battle_scene.h` |
| `src/lib/dispatcher_002a8d20/cutscene_battle_roster_and_draw.c` | Roster filters, placement, motion, swaps and scene drawing | `battle_roster_record.h`, `battle_clash.h` |
| `src/lib/dispatcher_002a8d20/cutscene_scissor.c` | Animated clipping rectangle | `resource_dispatcher_types.h` |
| `src/lib/dispatcher_002a8d20/cutscene_battle_fade_and_actor_helpers.c` | Battle fade, actor tint and context release | `battle_scene.h`, `resource_dispatcher.h` |
| `src/battle/loader_00213b10/battle_overlay_callbacks.c` | Overlay callback installation | `battle_callbacks.h` |
| `src/battle/loader_00213b10/battle_effect_pool_and_animations.c` | Effect allocation, animation, image rendering and attack labels | `battle_effect_updates.h`, `battle_image_record.h` |
| `src/battle/loader_00213b10/battle_effect_draw_and_updates.c` | Draw traversal, motion callbacks, digit colors and image pairs | `battle_effect_updates.h`, `battle_roster_types.h` |

## World map navigation and campaign commands

### Which node is current?

`world_map_init` clears the clash descriptor, allocates a zeroed `0x470` byte `Loader79730State` and runs story entry
`(0x43, 3)` with saved context. It builds commands before normalizing the selector. Opening the strip rebuilds the list.

- `D_80196A9A` holds the selector. A nonzero incoming value with bit `0x80` set clears scenario records.
- Zero instead seeds `0xA4` temporarily. Masking with `0x3F` gives node 36 for the reference coordinates.
  The initializer then restores a zero selector. Replacing the temporary value alone will not set the persistent node.
- The high bit sets `D_80196AA5`. A set latch arms the first confirmation via `fieldE6`.
- `nodes` starts as the identity mapping with one substitution, `nodes[D_80196AEA] = D_80196AEB`.
  Labels, help and the saved location can use that substitution. Movement uses the physical coordinates.

| Base | Offset or index | Meaning |
| :--- | :--- | :--- |
| `D_80196A9C` | Four halfwords | Map x and y, then cursor x and y |
| `D_80197AF8` points to map state | `+0x40`, `+0x44`, `+0x52`, `+0x54` | View x and y, then cursor offsets |
| Map state | `+0x5C`, `+0x5E`, `+0x60`, `+0x80` | Traveler reference x and y, then two 16-element coordinate arrays |
| Map state | `+0xA1`, `+0xE1` through `+0xE4` | 64 route bytes, then signed pair stored as a byte, edge index, motion tick and point index |
| Map state | `+0x1C4`, `+0x1C6` | Phase and phase-dependent substage or radius |
| Map state | `+0x1CC`, `+0x1CE`, `+0x1D0` | Command count, selection and seven command bytes |
| Map state | `+0x1DA`, `+0x1DD` | Signed highlight index and 40 remap bytes |
| Map state | `+0x312`, `+0x324`, `+0x420` | `Loader79730Path`, 30 squad price rows and two save preview pointers |

In phase 3 of `world_map_update`, input priority is help `0x1000`, confirm `0x8000`, pan `0x02`, then commands `0x10`.
Help and confirm consume the press even when `pathIndex` is negative. Convert a valid highlight to a node by adding one.
`func_0007cc68` tests 40 rows with nonzero x and kind. It keeps the nearest point strictly within 18 pixels.
A tie keeps the earlier row. Screen coordinates are node coordinates plus 32 minus the map origin on each axis.
The alternate pan in phase 9 moves the map four pixels per step and eases the cursor toward (160, 120).

### Node kind, marker and path bits

Use one-based IDs. In each row below `i` is the relevant ID minus one. Integer division selects the byte.

| Store | Byte | Bit position | Rule |
| :--- | :--- | :--- | :--- |
| `D_80196A81` | `i / 8` | `i & 7` | One path enable bit, read for routing and ordinary dot drawing |
| `D_80196A86` | `i / 4` | `2 * (i & 3)` | Two bits read by `world_map_get_node_kind` |
| `D_80196A93` | `i / 8` | `i & 7` | One independent marker bit per node |

`world_map_draw_nodes_and_markers` skips rows with zero x. Kind 0 has no base icon and fails selection.
Kind 1 draws an ordinary icon. Kind 2 has a different icon and can raise transit costs.
Kind 3 passes the nonzero tests but draws neither a base icon nor a marker.
Tile 21 can therefore mark a kind 0 node that the cursor cannot select.
The ten IDs in `D_801A8218` select alternate art or placement. The bit writers assume values fit their fields.

### From story commands to a usable edge

The story interpreter uses opcode `0x18` for a pending destination, `0x19` for the remap pair and `0x1A` for the view origin.
Opcode `0x1B` appends one byte to `D_80197B20` and exposes the stream via `D_80193A8C`.
Keep the complete stream within the `0x40` byte area. The append path increments its index without a local limit check.

1. `world_map_read_path_command` reads an endpoint and a signed mode. Modes 0, 1 and 2 write the node kind.
   Modes 5 and 6 clear and set the marker respectively. Modes 3 and 4 leave both stores alone.
   The kind test is actually `mode < 3`, so high bytes interpreted as negative are unsafe.
2. An immediately following `0xFF` is a consumed separator. Otherwise the next endpoint remains for the next call.
   For a known pair, visibility requires current mode nonzero, current mode other than 4 and next mode nonzero.
3. Phase `0x1E` steps through the path in the indicated direction and commits via `world_map_write_path_visibility`.
   A leading `0xFF` on a new call ends the stream. For adjacent nodes A and B, `A 01 B 01 FF FF` sets both to
   kind 1 and requests the connecting path. The first `0xFF` is a separator and the second ends the stream.
4. Phase 2 consumes `D_801939D7` even on route failure. Only a nonempty scripted route enters phase 7.
   Confirming the current node manually bypasses route search and tests entry directly.

### Route cost versus days spent

`world_map_find_weighted_route` reads 31 rows of `D_801A6890`, each a source and up to four neighbors ending at `0xFF`.
Both node kinds must be nonzero. `world_map_find_signed_path` scans 40 pairs in `D_801A6954`.
The first match returns its one-based index, negated for reverse travel. Its magnitude selects the enable bit.

- Edges are symmetric. An edge costs 40 if either endpoint is kind 2 and is neither the start nor the destination.
  Otherwise it costs 1. Crossing an intermediate kind 2 node can cost 80 over two edges.
- Search starts at distance 1, with 255 meaning unreachable. It scans indices 1 through 39 and only accepts strict improvements.
  A combined edge cost of 254 cannot beat the sentinel. Equal alternatives keep the first predecessor.
- The output includes both endpoints followed by zero. Unreachable routes contain just zero.
  Supply distinct endpoints and a real pair for every adjacency. Reconstruction reads a predecessor before testing for the start,
  and a missing pair returns zero to a bit reader that subtracts one. The 40 drawn rows do not make node ID 40 safe.

Phase 7 uses the pair's magnitude minus one to index `D_801A70B0`. Each row has seven x,y pairs of halfwords.
Positive pairs run forward, negative pairs in reverse. Join both ends through every nonzero x. Each segment takes six updates.
At tick 6 the controller requests a day advance on `g_calendar_date` and runs story entry `(0x43, 3)` even if the date stalls.
An uninterrupted edge with three intermediate points therefore takes 24 motion updates and four daily calls, whatever its search cost.

Entry checks can interrupt the trip. The current node and edge departure use request 1 and a mask 1 dispatch.
Later edges also check request -1. At the final node the code issues request -1 and tests mask 1 twice.
The second call can normalize and copy the scenario selector and set the high bit. Preserve both calls when editing.
A gated first entry opens prompt `0x10002`. Answer zero accepts and selects result 10. A pending answer is -1.

`world_map_draw_calendar_date` uses `D_80196A32` to index month text and its x offset. It displays `D_80196A33`
as a two-digit day with the leading zero suppressed. The calendar uses 15 months and gives month 3 the leap day.
The traveler tile changes on a separate `frame / 6` cadence in `world_map_draw_traveler`.

### Command strip and paid squad battle

`world_map_build_command_list` fills unused bytes with `0xFF` and tries to preserve the selected command by ID.
Phase 4 handles the following entries in build order. A command ID, panel key and outgoing result are separate values.

| ID | Inclusion test | Selection |
| :--- | :--- | :--- |
| 0 | Always | Clear `D_8018F320` and request result 2 |
| 3 | Always | Request result 3 |
| 6 | Script query `0x80` succeeds | Dispatch `0x40`, copy remapped node text and ask `0x1000D`. Acceptance gives result 9 |
| 2 | Event flag 1 and nonzero first regional value | Require a nonempty squad list and enter the paid encounter flow |
| 7 | Local switch fixed at zero | No substantive handler here. ID 5 is also absent from the built list |
| 1 | Always | Open options. `world_map_draw_options` skips disabled rows and treats flag `0x80` as a slider |
| 4 | Always | Open two internal save rows |

`func_0007cdd4` follows army order and accepts squads with `(flags & 0x81) == 1`.
Let L be the highest level among living member IDs 1 through 99, or zero if none qualify.
For `r = (selector & 0x3F) - 1`, factor F comes from `D_801A7AE2[24*r + 4*variant]`.
The cached price is `2*L*F` through level 20, `(L+20)*F` through 40 and `3*(L-20)*F` thereafter.
At levels 20, 21, 40 and 41 the multipliers are 40, 41, 60 and 63.

The normal variant is `D_80196AA6`. Both exceptions below require variant 4 and leader class `0x51` through `0x53`.
Let q be `D_801A7AF4[r][0]`.
Pricing uses variant 5 if q is nonzero and the flag test for `q - 0x1D8` is false.
Opponent selection instead requires q at least 1000 and tests the element-specific value from
`D_801A69A2[4*(q % 1000) + leader.element]` minus `0x1D8`. A false test selects that value minus one as the template.
The ordinary template is `D_801A7AE0[r][variant].value - 1`. Check both branches when changing the last offer.

A zero HP leader blocks confirmation. Exact funds suffice. On acceptance the controller sets clash flags `0x08` or
`0x88` for the alternate, debits the cached price, rotates modulo five and returns result 11.
`world_map_build_formation_masks` uses `8 - position` for the map preview. Size 2 changes the neighboring display masks.

### Returning army and class defaults

At the end of map initialization, `func_0007e2e4` retains only bit 0 of legion flags and bits 0 and 1 of squad flags.
Occupied character rows with primary class 44 get both class IDs set to 43. Living characters refill HP, zero HP stays zero,
fatigue clears and status retains only the squad leader bit. Occupied rows count toward the average even at zero HP.
The routine rescales soldier HP separately, clears soldier status and recounts equipped items.

`func_000834f8` handles a separate default equipment pass. It requires matching primary and secondary class IDs.
Mode 3 accepts `0x52`, `0x55` and `0x57`. Mode 4 accepts only `0x53`.
`func_00083080` removes the equipped counts for explicit items and clears all four slots.
For primary ID p it compares the four defaults in `D_80187BCC[p]` and `D_80187BCC[p + 1]` without writing a class ID.
Equal pairs stop there. For a changed pair it decrements the old equipped count and looks up or creates the new entry.
Total count grows only below 99. Equipped count grows even at that cap.
See [character classes and equipment](character-class-and-equipment.md) for the shared record and inventory rules.

## Campaign entry, names and birthdays

### Start menu and intro

`campaign_start_menu_init` allocates 17 scene slots. It probes three IDs from `D_801B80C4` and frees each available preview.
The cursor starts at x 110. Its y value determines the row by `(y - 140) / 14`.

| Probes | Last index | Initial y | Selectable results before the final option |
| :--- | :--- | :--- | :--- |
| All empty | 2 | 140 | 1, 3 |
| Any preview | 3 | 154 | 1, 2, 3 |

`func_001D1DAC` wraps vertically. On the last row mask `0x8300` toggles bit 0 of the option byte at `D_800E9C0A + 7`.
On other rows `0x9000` confirms. `campaign_start_menu_update` handles input in phase 14.
In phases 2 through 16 the first skip to 14 needs mask `0x1000` unless ROM bit `0x20` allows any press.
At `D_801BA540 >= 2000`, phase 14 sets it to 2001 and enters phase 15 if the old phase timer is at least 201.
A separate increment of `D_801BA540` at the end of the update forces phase 16 on equality with 2001.

`boot_scene_route_story_and_state_requests` interprets the result returned on the fourth visit to phase 18.

- **1** runs `func_001D207C` before return. It clears rosters, squads, legions, soldier pools, inventories and order arrays,
  then restores the option defaults while preserving byte 9 of `D_800E9C08`. The caller starts story dispatch with mask 1.
- **2** requests `0x8012`, replacing the current state with 18. This is the missing action when all probes fail.
- **3** requests child `0x17`.
- **4** substitutes for no selection. Selector `D_8018FB34` values 0 and 1 request children 11 and 12, then rotate modulo two.

The intro has its own skip test. `campaign_intro_update` holds the first images for 91 and 181 updates in phases 2 and 7.
Phase 11 requests music ID 52 when the incremented animation frame reaches 50. A new press with ROM mask `0x02`
enabled skips to phase 14 only if the phase after processing is 11 through 13. This leaves both earlier holds intact.

### Name editor

`campaign_init_name_and_date_entry` allocates `NameMenu` at `D_801951AC`. The default, backup and working buffers
are 20 bytes each at `+0x34`, `+0x48` and `+0x5C`. Caret and editable length are bytes at `+0x75` and `+0x76`.

| `D_801939D1` | Initial data | What `campaign_finish_name_and_date_entry` copies back |
| :--- | :--- | :--- |
| 0 | Campaign text at `D_80196A58` | 12 editable bytes plus terminator |
| 1 | Selected character, forced to index 1 when `D_801936AB` is zero | 11 editable bytes plus terminator |
| 2 | Date editor in phase 10 | No name write |
| 3 | Character indexed by `D_801939D4` | 11 editable bytes plus terminator |

`campaign_read_name_and_pak_input` prioritizes repeated directions over new confirm, cancel and help presses.
The editor begins at page index 2, header row -1, column 5. Five keyboard rows are visible.
In phase 2 of `campaign_update_name_and_date_entry`, the six header actions move the caret left or right,
insert a space, delete backward, delete at the caret, or start confirmation. A normal key overwrites one byte from
`D_801A18D0[row][column]`. `campaign_draw_name_keyboard` uses a separate glyph display, so edit both sides together.
Confirmation saves the padded name, removes outer spaces and restores the default on blank input.

For variant 1 with `D_801936AB == 0`, two comparisons of eight bytes each use `D_801A1910`.
The first match gives result 2, which boot menu mode 3 maps to `0x8010`. The second takes a different path.
**Use disposable saves for special-name tests.** Phase 101 displays "Reset Control Deck." and calls
`boot_resource_probe_finalize` on records 0, 1, 15 and 14. Variant 3 has separate full-string checks under ROM mask `0x20`.

### Birthday conversion

Variant 2 starts at month 7, day 25. The three input columns select month, day tens and day units.
Left and right wrap. Month clamps to 1 through 12. The day clamps to 1 through `D_801A18C0[month]`,
including after a change to a shorter month. `campaign_draw_date_input_panel` shows the input.
`campaign_draw_converted_date_panel` shows the game date.

`calendar_gregorian_to_game_date` preserves the ordinal within the year, moves the leap day into game month 3
and subtracts 1748 from the year. Phase 11 confirms the existing converted value before refreshing the preview.
It forces year 234 before game month 4 day 2 and 233 from that date onward, then copies four bytes to `D_80196A72`.
The input date at `NameMenu + 0xA8`, converted preview at `+0xAC` and live campaign calendar are separate.

### Music test

`campaign_music_menu_init` sets an eight-row window. With `D_80187030` set, it copies 61 entries from `D_801B863C`.
With the flag clear it allocates 59 and skips IDs 13 and 14. The filter assumes exactly two exclusions.
`campaign_music_menu_draw_list` independently adds two to displayed indices from 11 onward in the shorter list.
`func_001DB800` starts the selected ID on `0x8000` when inactive and ready. While active, `0xC000` requests a
five-step stop and sets the playing index to -6. It advances toward -1 before input, allowing restart on the fifth call.
Changing the selection during playback leaves the playing index alone. `campaign_music_menu_update` returns zero.

## Internal saves, load scene and Controller Pak

### Internal records and previews

The map's command 4 uses phases 5 and 6. Even an empty row gets prompt `0x46048`.
On acceptance `world_map_update` temporarily puts the remapped node in `D_801936AA` while saving the chosen row.
It restores the byte, updates `D_80187031`, saves record 14 and refreshes the preview. The controller does not test a save status here.

| ID | Start S | Record size | Checked bytes from `+0x0C` | Purpose or presence test |
| :--- | :--- | :--- | :--- | :--- |
| 0 | `0x0010` | `0x1850` | `0x1844` | First ordinary slot, nonzero word at `+0x0C` |
| 1 | `0x1860` | `0x1850` | `0x1844` | Second ordinary slot, same test |
| 14 | `0x0000` | `0x10` | 4 | Settings, including a one-bit flag and four-bit mode |
| 15 | `0x30B0` | `0x4AE8` | `0x4ADC` | Large record, nonzero first word for a preview |

The first two halfwords are `(S + sum of payload bytes) & 0xFFFF` and `(S + count of set payload bits) & 0xFFFF`.
Eight signature bytes at `+4` must match `D_800A8240`. Record 15 skips both sums for a zero first word,
but that word also suppresses its preview. Recompute the seeded checks when moving a record between ordinary slots.

`boot_resource_probe_dispatch_result_build` validates the record, checks presence and copies `0x1A` bytes from
`record + 0x0C + *(s32 *)D_800A8258`. A preview is a small copy. Applying the selected record is a later operation.
Label, number and location are bytes at `+0`, `+1` and `+2` within the preview. Hours occupy a halfword at `+4`,
minutes and seconds are at `+6` and `+7`, and text starts at `+8`.
`world_map_draw_save_slots` treats null as empty and caps times of 100 hours or more at 99 hours, 59 minutes, 59 seconds.
`save_menu_draw_save_header` uses a first byte of `0xFF` for empty and formats the stored time directly.
Both advance the label index for location `0x35`. `save_menu_draw_progress_summary` also suppresses the scene number there.

### Load scene decisions

`save_menu_init_load_scene` obtains previews for `D_801B8BD0 = {0, 1, 15}` and applies settings record 14.
At animation frame 96, `save_menu_update_load_scene` bounds the preferred ordinary slot, flips it if absent
and selects index 2 in preference to either ordinary slot when its preview exists. Missing destinations have value -1.
Confirm on index 2 opens `0x46079`. Answer 0 proceeds and 1 returns to selection after the panel closes.
The cancel test runs after the phase switch and only accepts resulting phases 2 through 5.

| Path through `save_menu_apply_load_result` | Effect |
| :--- | :--- |
| Cancelled | Skip application and request `0x8004` |
| Accepted index 2 | Apply ID 15, finalize it if a source exists and ROM mask `0x80` is clear, set current state 5 and request child 3 |
| Ordinary, restored `D_801936AA == 0x35` | Remember the slot, set state 5, dispatch story mask 1 and request child 2 |
| Other ordinary | Remember the slot and request `0x8005` |

`save_menu_cleanup_load_scene` prepares record 14 even after cancellation. Inspect settings as well as the roster in cancel tests.

### Pak directory and operations

`save_menu_init_pak_menu` allocates `0x47C` bytes at `D_8019780C`. `save_menu_update_pak_menu` runs the operation
switch inside outer phase 2. The directory has 16 entries, four visible lines, four export positions and two internal slots.

| `PakMenu` offset | Contents |
| :--- | :--- |
| `+0x3C`, `+0x44`, `+0x48`, `+0x50` | Operation mode, directory index, internal slot and export row |
| `+0x54` | 16 `NoteRecord` rows of `0x20` bytes, size at row start and occupancy marker at `+8` |
| `+0x254`, `+0x264`, `+0x298` | `NUContPakFile`, two slot headers and 16 cached note headers |
| `+0x438`, `+0x449`, `+0x450` | Status, variable name byte and four signed directory indices, -1 for unused |
| `+0x478` | Free bytes, displayed as 256-byte pages |

`save_menu_refresh_pak_directory` probes controller zero. The scan filters on game and company codes.
It maps a matching record to `menu + 0x40C + 4 * record.field1B`. Values `0x11` through `0x14` land in the four row slots.
There is no local range check. A later duplicate can replace an earlier mapping.

- **Export** selects an occupied internal slot in mode 2, then a row in mode 3. An occupied row requires confirmation in 5.
  Empty rows pass through 7. Both set the name byte to 17 plus the row and enter 6.
  `func_00074f90` rejects a new note with mode 118 when all 16 markers are occupied.
- **Import** requires an occupied entry with matching codes in mode 8. Mode 9 selects the destination.
  Mode 10 sends an occupied slot to confirmation in 11. Mode 12 runs `save_menu_import_pak_note_to_slot`.
- **Delete** accepts any nonzero marker in mode 13, confirms in 14 and runs in 15.
  **Other games' notes can be selected.** This branch lacks the import code filter.
- **Recovery** uses mode 100. The choices retry, enter confirmation 116 or exit. Cancel retries.
  Only confirming choice zero in 116 sends request `0x208`.

### Transfer envelope

An export occupies `0x1900` bytes or 25 pages. Offsets below are relative to the note.

| Inclusive range | Data |
| :--- | :--- |
| `0x0000` through `0x0019` | Preview header, outside the payload checks |
| `0x001A` through `0x001F` | Gap before the slot copy |
| `0x0020` through `0x0023` | Two unseeded 16-bit checks |
| `0x0024` through `0x002B` | Copied signature |
| `0x002C` through `0x186F` | Checked `0x1844` byte payload |
| `0x1870` through `0x18FF` | Outside the slot copy |

Import reads the reported note size, compares both unseeded checks and adds the destination S to each on equality.
Only then does it write `0x1850` bytes from note offset `0x20`. This branch has no explicit minimum size or signature check.
A checksum mismatch skips the write without assigning a new error. Status zero can still select message mode 103.
Verify by reopening the destination with the internal reader and comparing its data, especially when the slot was already occupied.

## End-of-campaign summary and slides

### What the two numbers measure

`campaign_summary_init` starts the caption. `campaign_summary_update` checks held input, advances the caption,
then advances the statistics. `func_001EB608` samples both numbers once in its state 0.
`D_801B989C` points to `DisplayState`. Its seven `DisplaySlot` records start at `+0x18`, stride `0x28`. Each number is at slot `+0x10`.

| Slots | Contents | Anchor | Delay before fade |
| :--- | :--- | :--- | :--- |
| 0, 1 | First two labels | (96, 37), (150, 133) | 150, 240 |
| 2, 4 | Label and Chaos Frame | (208, 77) | 180 |
| 3, 5 | Label and elapsed days | (224, 173) | 270 |
| 6 | Title | (16, 80) | 0 |

**Chaos Frame** uses `g_chaos_frame & 0x7F`. Raw `0x80` displays 0 and `0xFF` displays 127.
The mask only affects the sampled number. `func_001EC948` draws its digits at 16-pixel intervals.
`func_001ECC28` uses `D_801B990C` for day digit spacing. Both use signed 16-bit temporaries and tile 9 for zero.

**Elapsed days** come from the search used to fill slot 5. It saves the year, month and day, then overwrites
`g_calendar_date` with year 251, month 4, day 1. For indices 0 through 9998 it calls `calendar_increment_day`
on that global and compares all three fields with the saved target. The first match returns the index.

| Saved target relative to the baseline | Display | Live calendar after the search |
| :--- | :--- | :--- |
| One day later | 0 | Saved target |
| Two days later | 1 | Saved target |
| 9999 steps later | 9998 | Saved target |
| Baseline itself, earlier or otherwise unreachable in the window | 9999 | Baseline advanced 9999 times |

**The search has no final restore.** A successful match restores the date by reaching it. Exhaustion changes game state.
`D_801BA6C0` bit `0x01` enables the caption, `0x02` the statistics and `0x04` the hold after all seven fades complete.
Held input `0x8000` clears the hold and sets `0x08`. An early tap can be lost because the input check comes first.
The statistics wait 91 visits before counting down slot delays. Fade divisors are 60 for labels and numbers and 90 for the title.

### Caption task and slide timing

The longer caption sequence uses its own pool of three `0x58` byte `Descriptor15Task` slots.
`cutscene_caption_start_task` pops an index and invokes state `0x10` immediately. Head `0xFFFF` means no free slot.
`cutscene_caption_update_tasks` scans upward. A later slot can run again in that scan. State zero counts down to
a restored resume state, which runs on another scan. Delay -1 parks the task.

`cutscene_caption_scene_update` requests music 16 and starts `cutscene_caption_sequence_task`.
The scene waits for both the sequence and `cutscene_slide_fade_task` to release their pointers before returning -1.
`D_801B8D00` holds `0x0C` byte cues with text pointer at zero, kind at `+4` and signed delay at `+8`.

1. The first two cues occupy slots 18 and 19 of 20. After a 60-scan pause, slot 18 fades in and slides 0 through 3 render.
   A 10-scan pause precedes slot 19's fade. The secondary task then starts while the primary pauses for 80 scans.
2. In state `0x103`, non-null cues of kinds 1, 2 and 5 start at x 75, 95 and 63 respectively, y 240.
   The first free slot wins. A full set overwrites slot 0. Scroll moves up one pixel before testing y.
   Alpha rises by 5 at y 40 through 219 and falls by 7 below 40, clamped to 0 through 255. Below -16 the slot clears.
3. A null kind 7 cue introduces two held rows in slots 18 and 19. Slot 19 reaching full opacity triggers the next slide.
   Null kind 0 starts the closing delay of 68. Keep the following five-entry block and its null terminator together.
   Once slot 12 passes above y 90, the final delay is 102 before slots 12 through 14 fade out.
4. The secondary task uses `D_801B94A8` for slide delays. The blend needs 128 steps to reach 255 and can be cut short.
   `cutscene_slide_draw_blend` takes alpha 200. Single slides use a separate level that peaks at 155.

`cutscene_slide_render_to_buffer` reads `D_801B9520[index]`. Bit `0x8000` selects the alternate art directory,
and the low byte selects the art. Five 320 by 240 buffers hold seven slides. Indices 5 and 6 reuse buffers 0 and 1.
`cutscene_slide_load_art_tables` resolves resource `0x315736`. Directory 9 uses 11-halfword unit rows and
directory 10 uses 13-halfword object rows. Both readers return -1 at a terminating first halfword.
For HU and B5 base layers, `cutscene_background_begin_decode` starts the job and `cutscene_background_finish_decode`
waits for output. The block count uses width and height divided by 16 with truncation. Use whole blocks.
The multipart finalizer has room for 64 part headers. The output copy reads a fixed `0x280` byte source stride.

## Chronicle, Warren Report and subject panels

For script and scene flow, see [scenario menus, rewards and cutscenes](scenario-menus-rewards-and-cutscenes.md).

### Panel data and archive entries

`cutscene_panel_open` builds a preset in a panel slot. `cutscene_panel_update_active` saves choices and controls the transition
to detail. `cutscene_panel_draw_list` displays the current window.

| Base | Offsets | Role in a list |
| :--- | :--- | :--- |
| `g_cutscene_panel_params` | `+0x18`, `+0x1A`, `+0x20` | Visible menu choice, month or filtered selection, first visible row |
| Same parameters | `+0x1C`, `+0x22` | Selected dated line and top dated line, including headings |
| Same parameters | `+0x24`, `+0x64`, `+0x67` | 64-byte selected text, extra page action flag, original title row |
| `PanelContent` | `+0x00`, `+0x5F1`, `+0x5F4`, `+0x5F5`, `+0x5FC` | Text, window start, visible count, total and selection |
| `PanelPositionState` | `+0x23C`, `+0x23D`, `+0x23E` | Cursor hit state, focused slot and candidate slot |

| Entry in `0x018855FE` | Index convention | Consumer |
| :--- | :--- | :--- |
| 0 | One-based sections separated by double CRLF | Choice panels and replacement text |
| 1 | Zero-based event ID, unfiltered | Dated titles in presets 16 and 23 |
| 2 | One-based paragraph | Subject detail in preset 9 |
| 3 and 6 | Physical title rows with filtering | Preset 11 |
| 4 and 7 | Original zero-based title row | Preset 12, paired with 3 and 6 respectively |
| 5 | Zero-based event ID | Dated detail in preset 18 |

### Filtered lists

When event flag 1 is clear, presets 4 and 7 hide the first physical choice. Confirmation for key 4 adds one to the visible index.
`cutscene_panel_apply_first_row_gate` and the constructor both contain this adjustment to row visibility.
Let m be the saved visible choice and f the result of testing flag 1.

1. Preset 11 fills eight bytes at `D_8023E5FF` with `0xFF`. If `m == f + 1`, it runs story entry `(0x43, 4)`
   for title bank 6 and detail bank 7. Otherwise it runs `(0x43, 5)` for banks 3 and 4.
2. Story opcodes `0x1C` and `0x1D` set and clear a bit via `cutscene_panel_set_line_visibility`.
   The setter takes `i = (u8)(n - 1)`, byte `i / 8`, mask `1 << (i % 8)`. Only n from 1 through 64 is covered by the reset.
   Passing zero wraps to bit 255. `cutscene_panel_test_line_visibility` takes the zero-based bit index directly.
3. `cutscene_panel_load_filtered_titles` keeps physical row 0 unconditionally. Each single CRLF introduces another row.
   Row r above zero needs bit `r - 1`, except in entry 1. Double CRLF ends the list.
4. `PanelSlot.field04` holds compact pointers. `field10` maps each back to the physical row.
   Selection saves that original row in `field67` and copies exactly `0x3F` bytes into the cleared title buffer.

Clearing bit 1 hides physical row 2. If all others remain, visible row 2 now opens paragraph 3. Keep the hidden paragraph.
`cutscene_panel_init_list_content` reads seven pointers and copies `0x500` bytes even for a short filtered list.

### Dated events

`D_80197810` holds 121 six-byte records. Each `TimeStamp` uses byte 0 for ID, halfword `+2` for year,
byte `+4` for month and byte `+5` for day. ID `0xFF` marks a free record. Keep occupied records contiguous.
The following writers and the panel view treat dates differently.

- `calendar_record_event_on_current_date` fills the first free row and permits duplicate IDs. A full list stays unchanged.
- Story opcode `0x15` skips an existing ID and compares `600*year + 40*month + day` before narrowing month and day.
  It inserts at the first free or strictly later row. Equal dates stay ahead. Inserting before a later row in a full table drops the last row.
- `func_0028aa4c` copies the date from `D_80193678` into an extra record at `D_8023DF10`.
  With nonzero ID and year it looks for a later physical row using `600*year + 30*month + day`.
  A hit stores an insertion index at `D_8023DF16`. A miss leaves that index alone.
  `cutscene_panel_get_event_timestamp` substitutes the extra record at that index and shifts subsequent lookups back one.
  Zero extra year disables insertion. The backing array does not move.

Each change of year or month adds a heading. Preset 6 formats up to five groups. Preset 16 starts on the first event
of the chosen group. Preset 23 restores the previous view. `cutscene_panel_format_event_lines` formats up to eight rows,
suppressing repeated day numbers. `cutscene_panel_is_event_heading` lets movement skip headings.
`cutscene_panel_event_index_for_line` maps a heading and its following event to the same logical timestamp.
A miss returns a count, which is unsafe to dereference as an event.

For dates 251/4/1, 251/4/1 and 251/5/2, the headings occupy lines 0 and 3. Selectable lines are 1, 2 and 4.
Lines 3 and 4 both resolve to logical event 2. Its ID supplies the title for preset 17 and the detail paragraph for 18.

### Subject availability and focus

Story opcode `0x1E` calls `cutscene_panel_set_subject_text_variant` with the low byte of word 0 and the operand.
The first matching ID before `0xFF` in `D_8023DF18` selects the variant byte in `D_8023E5D0`.
Opcode `0x1F` sets the scene ID. Cutscene command `0x82` initializes the grid and `0x86` frees it.

`cutscene_panel_init_subject_grid` uses directory `0x01A8E8FE`. Entry 0 supplies 47 bases stored in `D_8023E5A0`.
The scene starts at the offset in halfword `scene_id + 1` masked with `0xFFFE`.
Subjects, paths, areas and marker groups end at `0xFFFE`, `0xFFFD`, `0xFFFA` and `0xFFFC` respectively.

`cutscene_panel_get_subject_paragraph` returns zero for unknown IDs or variant zero.
Otherwise it returns `(base + variant - 1) & 0xFF`. A usable paragraph must remain nonzero after narrowing.
`func_0028C014` marks unavailable subjects first, then removes marked slots and paths owned by or pointing to them.
The filter compares low ID bytes. Zero doubles as the unmarked value, so a low byte of zero cannot mark a slot for removal.

`func_0028FCE8` subtracts (52, 54) from the cursor and tests 50 slots in order.
Cells start at (60 times column, 72 times row) and include both far edges. Earlier slots win a shared edge.
Presets 8 and 10 copy the candidate to focus. `cutscene_panel_set_grid_focus_mode` uses intensity 255 for focus,
150 for related subjects and 60 for unrelated ones, with an exception for a matching self-link.
Only paths listed by the focus become opaque. These links describe the grid. They do not enable world travel.
`cutscene_panel_poll_subject_selection` commits immediately at hit state zero. Otherwise it waits for alpha at least
`0xDF` before checking confirm, cancel or a changed candidate.

### Substitution and wrapping

`cutscene_panel_expand_and_wrap_text` reads two-byte codes high byte first. Inserted text is scanned again.

| Code | Wrapped detail behavior |
| :--- | :--- |
| `0x0000` | Stop |
| `0x8197` or `0x0D0A` | Start a new row |
| `0x83C4` | Try character classes `0x51`, `0x52`, `0x53` in order. If all miss, the cursor cannot advance |
| `0x83C3` | Insert the campaign string at `D_80196A58` |
| `0x81E3` | Insert calculated age, capped at 99 on the high side |
| `0x814F` | Pad to a multiple of seven rows, replace the last row even on a full page, set `field64` and stop |

`cutscene_panel_calculate_subject_age` uses the entered birthday for IDs below `0x54` and other date sources from `0x54` up.
It adds one to the year difference when `30*referenceMonth + referenceDay <= 30*currentMonth + currentDay`.
The wrapper tests widths of 198 for the first three subject rows and 253 generally. Equality fits.
Allow room for expanded text in `0x500` bytes and 48 row pointers. Before `0x814F`, 43 through 47 rows pad to 49.
Keep that marker at 42 rows or fewer. Close every brace directive.

`cutscene_panel_load_section` has its own substitutions. `0x878D` inserts the focused subject name.
Both `0x878E` and `0x878F` insert the saved selection text. In `cutscene_panel_load_content`, `0x818F` marks a
choice and resets selection. It does not terminate the entire scan.

### Chapter and mission cards

`cutscene_chapter_card_scene_init` runs a script pass before allocating the `0x5C` byte `ChapterCard` at `D_8023DE20`.
Delay card commands until the card exists. Directory `0x01890C90` entry 0 is the mask.
Requests `0x431` through `0x434` select consecutive triples starting at entries 1, 4, 7 and 10.
`0x435` selects entries 13 through 16. Only initialization masks the request to 12 bits.

- Command `0xAF` calls `cutscene_chapter_card_start_fade`. Slot 1 starts at alpha 0 and adds 3 for 85 updates without saturation.
- `0xB0` calls `cutscene_chapter_card_prepare_reveal`. Slots 2 through 4 start with image width plus mask width.
  `cutscene_chapter_card_update_reveal` reduces the first active countdown by two toward zero per call.
  A full image copy occurs at exactly 2 after subtraction. Odd totals skip it. `0xB1` tests for remaining reveal ticks.
- Raw `0x436` selects the mission branch. Mission setup increments `D_801936AB` before selecting digit keys.
  For new value n the keys are `20 + n % 10` and, for n at least 10, `20 + n / 10` using integer division.
  The title uses `32 + D_801936A7`. There is no hundreds digit.

## Battle cutscenes and floating effects

### Cast selection

Start with `cutscene_place_filtered_battle_roster`. Cutscene commands `0x45` and `0xAB` take the side one filter first
and the side zero filter second. They pass variant 0 and 1 respectively. The loop visits roster rows in ascending order.
Keep roster indexes, body slots and persistent member IDs separate.

| Base | Offset | Meaning |
| :--- | :--- | :--- |
| `BattleSceneContext` | `+0x1C4` | 20 `BattleRosterRecord` rows of `0xF8` bytes |
| Roster row | `+0x00`, `+0x0C` | Three primary and three secondary child pointers |
| Roster row | `+0x20`, `+0x22`, `+0x36` | Current HP, maximum HP and first equipment halfword |
| Roster row | `+0x40` | Battle flags including side one `0x100`, leader `0x200` and special pose test `0x02` |
| Roster row | `+0x48`, `+0x4C`, `+0x58`, `+0xF6` | Primary and secondary class words, formation row and member byte |
| `CutsceneSceneManager` | `+0x18`, `+0x1CA8`, `+0x1CAC` | Actor pointer array, motion state pointer and fade counter pointer |

1. Skip zero primary words. For the row's own side, -1 accepts, -2 accepts a leader, and zero rejects.
2. Otherwise, including a failed leader test, compare the low primary byte with **both** filters in order.
   `class_ids_are_equivalent` accepts equal bytes and members of the same group among `0x51-0x53`, `0x54-0x55`,
   `0x56-0x57`, `0x5F-0x60` and `0x63-0x64`. The first matching filter becomes zero, even across sides.
3. Scenes -3 and -10 then call `cutscene_is_roster_actor_excluded`. Unless `D_8022A7F0 == 1`, persistent zero HP
   or status bit `0x04` excludes the row. Squad indexes below 30 select player data. Others select scenario data.
   Member IDs from 100 use soldier tables. A rejected row can already have consumed a class filter.
4. `cutscene_create_roster_actor_bodies` creates one body per non-null primary child. Allow room in the 28 body slots.
   Child lists must be dense because the placement pass stops at the first -1. The initial flip is `formation_row < 4`.
   Resource IDs `0x3D9`, `0x21F`, `0xC6`, `0xF5`, `0x1E4` and `0x1E5` invert the later pose test after creation.
5. Flag `0x02` requests the initial animation plus `0x1C` except for side one leaders. Otherwise scenes -9 and -6
   can request plus `0x1A` when the adjusted flip is 1 and variant is zero. Eligible leaders move to slots 1 and 0
   for sides one and zero respectively. For secondary classes 10, 25 or 123 with source index 1, `cutscene_actor_set_battle_pose`
   adds 50 to animations below 50 and skips a reset when the resolved animation is already 50 or higher.

### Movement, camera and fades

`cutscene_start_roster_entry_motion` handles `0x3F`. It can add missing eligible bodies and bring them in from
resource `0x01A9045A` at `8 * D_801CEAB0`. The four signed halfwords are side one x,z followed by side zero x,z.
`cutscene_start_filtered_roster_motion` handles `0xA4` for existing bodies. Modes 0, 1 and 2 select side one.
Modes 3, 4 and 5 select side zero. Within each triple the choices are all, leaders only and nonleaders only.

`cutscene_update_roster_motion` uses 28 state bytes and one shared byte at index 28.
State 1 waits for a pose, then starts movement in state 2. State 2 waits for zero motion remaining and requests the base
pose plus 8 if the shared byte is zero. State 5 waits only for the pose and requests the base. State 4 is idle.
Command `0x3F` sets the shared byte to 1 and `0xA4` clears it. Overlapping commands can change earlier arrivals.
Commands `0x40` and `0xA5` test the pointer. It clears on the first scan that **begins** with all slots idle.
Both approach paths truncate class speed times 555. Keep the resulting movement step count positive and within a signed halfword.

- In mode 2, `0x2C` supplies target x,y offsets and x,y scales in thousandths followed by a step count.
  `cutscene_camera_start_transform` divides each difference by that count and stores the duration as a signed halfword.
  Use a positive count within range. `0x2D` reads the remaining duration.
- `cutscene_scissor_start` treats two -1 starting insets as 24 pixels each. A held target keeps drawing after
  `cutscene_scissor_is_moving` returns zero.
- `0xA9` starts a 60-update black fade. `cutscene_draw_battle_fade` uses alpha 127 at 30 and 255 at 60.
  It redraws the first eligible body in slot order with source `0x51` through `0x53` or `0xA3`.

### HP snapshot and return to battle

Mode 2 command `0x80000006` reaches `cutscene_init_battle_context`, which returns immediately for nonzero `D_8022A981`.
Otherwise the command stream points at context `+0x57E0`. Clash flag `0x08` or nonzero `D_80197B60` creates a
`0x298` byte snapshot referenced at context `+0x607C`. The first `0x16C` bytes copy the player soldier pool.
For character i from 0 through 99, HP is at `0x16C + 2*i` and status at `0x234 + i` within that snapshot.
`battle_scene_teardown` retests live flags before restoring and freeing the copy.
`cutscene_release_battle_context` has no corresponding restore loop. Trace which exit runs before changing persistence.

Command `0x39` with operand zero calls `cutscene_set_battle_handoff_state` to write status `0xD7`.
A nonzero operand clears status and calls another handler. Schedule scissor setup and roster entry first because they write `0x80`.
`cutscene_resume_battle_if_state_d7` releases the camera transform, reloads battle overlays, installs callbacks,
resets actor actions, dispatches selector 2, calls the first callback, resumes story programs and sets status `0xFF`.
`battle_install_overlay_callbacks` only assigns `D_801D0810` to the table at `D_801E5AA0`.

### Floating numbers and attack labels

`battle_effect_init_pool` reserves `0x8E0` bytes for 16 nodes of `0x84` bytes and 20 coordinate pairs at `D_801D0708`.
A node groups messages by roster pointer. Index `0xFFFF` marks a list end.
Battle commands `0x0C` and `0x32` send kind 1 the requested damage before limiting HP loss. Command `0x18` sends kind 2
the original recovery amount even when the actual gain is smaller. The supplied value can exceed the HP change.

| `Fx224` byte offset | Contents |
| :--- | :--- |
| `+0`, `+2`, `+4` | Free link, next older active node and previous newer active node |
| `+8`, `+0x0C`, `+0x10` | Kind, group and supplied value |
| `+0x14`, `+0x18`, `+0x1C` | Vertical offset, target and speed |
| `+0x20`, `+0x24` | Phase and `0x60` bytes of callback storage |

`battle_effect_spawn` takes a free node or evicts the oldest active one across all groups. It prepends the new node,
calls `g_battle_effect_update_table[kind]` with command zero, then forces phase `0x80`. Reused animation storage needs initialization.
Older nodes in the same group subtract `D_801E5FF0[new_kind]` from their targets and restart speed at 1.
Each movement step subtracts speed and increases it until clamped. A target of -6 from zero gives -1, -3, -6.

`battle_effect_update_all` walks oldest first. Nonzero kinds dispatch at unsigned phases `0x80` and above.
A callback setting phase 1 leaves the node linked until the next scan. `battle_effect_draw_all` walks newest first.
It clamps base y to at least 20 before adding the stacking offset. A -6 offset can therefore draw at y 14.

`battle_effect_draw_attack_label` subtracts 60 from x. The complete image key at `+0x24` selects the image through
`battle_get_attack_label_index`. Keys below `0xA0` use `D_801CEE14` and larger keys use label `0x64`.
The low key byte selects the element with equipment slot 0 supplied four times. Alpha comes from `+0x2C`.
Elements 0 through 7 map directly. Elements 9 and 13 use palette 1, 10 and 14 use 2, 11 uses 3, 12 uses 4 and all others use 8.
Each palette occupies eight bytes at `D_801D0830`. See [battle formulas and mechanics](battle-formulas-and-mechanics.md)
for attack resolution and the values supplied to these visuals.

## Modder's Cookbook

### How to unlock a route or expose a map command

In `world_map_routes_and_menu_helpers.c`, follow `world_map_read_path_command` and `world_map_find_weighted_route`.
For node 6, kind 2 means replacing mask `0x0C` in kind byte 1 with `0x08`. Its marker uses byte 0 mask `0x20`.
Enable the actual pair ID separately. Test travel both ways and check the date on arrival.
To change speed in `world_map_controller.c`, adjust both phase 7 divisors and the tick 6 comparison in `world_map_update` together.
For a command, edit `world_map_build_command_list` and check its phase 4 handler, help key and selected icon after a rebuild.

### How to change class defaults or initial input

In `campaign_class_default_equipment.c`, change eligibility in `func_000834f8` or the replacement pairs in `func_00083080`.
Test equal items, explicit gear, a stack at 99 and a full inventory. A failed lookup can leave index `0x1FF` if no slot is free.
In `campaign_name_date_and_pak_menus.c`, change starting values in `campaign_init_name_and_date_entry`.
For a new birthday cutoff, also edit phase 11 of `campaign_update_name_and_date_entry`. Check both sides of game month 4 day 2
against `cutscene_panel_calculate_subject_age`. For a longer name, verify the terminator survives a save and reload.

### How to change the summary without changing the campaign

Edit the slot 4 assignment in `campaign_summary.c` inside `func_001EB608`. Check raw values 0, 100, 128 and 255.
To preserve the date on exhaustion, advance a local `Date420` in the slot 5 search and compare against the saved fields.
Keep the existing increment order for retail numbering. For a true difference, test the baseline first and count completed steps.

### How to hide a report row or add a dated event

Use preset 11 in `cutscene_panel_presets_and_input.c` to identify the story entry that runs after the mask reset.
Clear the physical row with opcode `0x1D`. Verify `field67` against the matching paragraph in `cutscene_panel_text.c`.
For a dated entry, give opcode `0x15` an unused ID with matching title and paragraph in entries 1 and 5.
Check the same day twice with different IDs, the first day of another month and the selection restored by preset 23.

### How to stage a cast and tune a popup

In `cutscene_battle_roster_and_draw.c`, trace `cutscene_place_filtered_battle_roster` with `[0x45, -1, 0]`
for populated side one rows before exclusions. Try `[0xAB, -2, -2]` for leaders. Check duplicate classes and a zero HP member.
Place or swap actors before movement. Test the final pose after the extra idle scan.

For a 15-call hold in `battle_effect_pool_and_animations.c`, set the phase `0x8A` starting timer to 15 in
`battle_effect_update_digit_reveal` or 14 in `battle_effect_update_digit_spread`. The first ends at zero and the second below zero.
In `battle_effect_draw_and_updates.c`, `battle_effect_update_keyed_fade` holds for 21 calls and fades for 11.
Trace the kind's update and draw pointers before choosing a callback. Retest with overlapping messages and a full pool.

## Known Quirks

- `world_map_draw_paths` stops at a zero x within its draw range. Travel skips holes. Keep geometry contiguous.
- The Pak directory scan requests `0x20` bytes into a local `NoteHeader` declared as `0x1A` bytes. Review the size before reusing it.
- The summary's 9999 fallback leaves the calendar advanced. A Pak success message can follow a skipped slot write.

## Open Unknowns

- The start menu's `D_801B80C4` IDs and the exact player-facing meanings of map commands 3 and 6 need independent identification.
- Equipment mode callers, special name strings, the initial birthday year, Pak code literals and the effect of request `0x208` remain unresolved.
- The full title, event, subject and slide ID catalog needs decoded resource evidence. A numeric preset alone cannot identify every label.
- The external tables `g_battle_effect_update_table`, `D_801E6550` and `D_801E5AA0` need verified entry bindings.
  Image numbers and matching storage layouts alone cannot identify the effect kind or the callback used by a particular attack.
