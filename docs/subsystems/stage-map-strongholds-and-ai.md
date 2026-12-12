# Stage Map, Strongholds, Movement, Fatigue, Legion Support, ESET AI and Mission Outcomes

This guide follows a stage from the first order to the results screen in US Rev 0.
Use the [file map](#source-files) to find a rule, the [record reference](#records-globals-and-flags) to inspect its inputs, or the [cookbook](#modders-cookbook) to plan an edit.

[Movement](#from-cursor-to-movement) | [Strongholds](#strongholds-and-chaos-frame) | [Fatigue](#fatigue-camp-and-the-stage-clock) | [Legion support](#legion-support-and-battle-clashes) | [ESET](#eset-ai-pursuit-and-supplies) | [Outcomes](#mission-outcomes) | [Engine](#engine-scenes-dialogs-and-display)

The formulas and worked examples come from static analysis of the Rev 0 C branches.
For traced ESET behavior, controlled edits, archive locations and overlay address mapping, see [Map AI and ESET runtime](map-ai-eset-runtime.md).
Numeric IDs are decimal unless prefixed by `0x`. Slots are zero based unless a conversion is shown.
Addresses here refer to runtime memory unless a resource is identified. Use the correct loaded overlay when setting a breakpoint.

## System architecture and file map

Three kinds of state meet on the map. A `SquadRecord` says who belongs to a squad.
A `MapUnit` carries its position, orders and pending requests. The map controller decides when to handle those requests.
A legion links up to five squads, each of which keeps its own map unit.

1. `stage_init_or_restore_map_units` builds or restores the unit pool. `stage_site_load_records_or_refresh_occupants` loads site data or rebuilds occupant lists.
2. In map state 0, `func_00102FA0` handles the flag `0x25` diversion first. Otherwise it conditionally steps the clock, updates lighting and polls `func_001390F0` for events and outcomes.
3. If the poll returns zero, `stage_map_update_idle_input_and_units` can service requests, handle input and run the unit loop. An active request or state change can end the update early.
4. Each ordinary substep runs `stage_update_units_fatigue_and_recovery` before `func_00105CC0` dispatches orders and movement. The timed indicator changes that cadence.
5. Some requests commit immediately. Others start a camera action with `stage_map_begin_camera_action` and commit on arrival in `func_0010DDB4`. Check both paths before changing a rule.

### Source files

The last column gives selected direct includes relative to `include/game/`.
The first 26 rows belong to descriptor 07. The last five provide shared engine services.

| Live source | Responsibility | Key headers |
| :- | :- | :- |
| `src/overlays/descriptor_07/stage_map_unit_snapshot.c` | Save the selected unit and roll back a cancelled waypoint edit | `stage_map_commands.h`, `stage_map_selection.h` |
| `src/overlays/descriptor_07/stage_map_hit_tests_and_passability.c` | Project sites and units, test screen hits and validate destination cells | `map_unit.h`, `camera_f63_view.h` |
| `src/overlays/descriptor_07/stage_map_command_handlers.c` | Open command panels, start deployment, enter or leave camp, start route edits | `stage_map_selection.h`, `stage_map_events.h` |
| `src/overlays/descriptor_07/stage_map_camera_actions.c` | Script camera travel and apply deferred site, camp and legion actions | `stage_map_camera.h`, `stage_map_commands.h` |
| `src/overlays/descriptor_07/stage_map_cursor_clock_and_waypoints.c` | Draw cursor, clock digits and waypoint markers | `stage_map_clock.h`, `stage_map_draw.h` |
| `src/overlays/descriptor_07/stage_map_cursor_and_camera_controls.c` | Read cursor input, pan the camera and adjust zoom | `stage_map_display.h`, `stage_map_draw.h` |
| `src/overlays/descriptor_07/stage_map_requests_and_battle_clashes.c` | Prioritize requests, contest sites, prepare clash records and apply battle results | `stage_map_requests.h`, `battle_clash.h` |
| `src/overlays/descriptor_07/stage_map_route_splines.c` | Choose fine cells, build and sample XZ curves, release route storage | `route_record.h`, `map_unit.h` |
| `src/overlays/descriptor_07/stage_map_commands_and_routes.c` | Run idle updates, menus, target selection, route commit and clash dialogs | `stage_map_command_data.h`, `stage_map_commands.h` |
| `src/overlays/descriptor_07/stage_map_selection_and_event_handlers.c` | Apply deployment and formation choices, tile shifts, pushback and HQ dialogs | `stage_map_camera.h`, `stage_map_site.h` |
| `src/overlays/descriptor_07/eset_unit_orders_and_supplies.c` | Wake units, apply Section 2 orders, evaluate conditions and consume supplies | `map_unit.h`, `army_records.h` |
| `src/overlays/descriptor_07/map_unit_avoidance_grid.c` | Mark cells near other units for avoidance searches | `map_unit.h` |
| `src/overlays/descriptor_07/map_unit_displacement.c` | Set up and step forced displacement after clashes or events | `map_unit.h`, `ovl03_terrain_height.h` |
| `src/overlays/descriptor_07/stage_site_records_and_unit_pursuit.c` | Load strongholds, rebuild occupants, total rewards and acquire pursuit targets | `stage_site.h`, `stage_map_command_data.h` |
| `src/overlays/descriptor_07/map_unit_avoidance_and_idle_pursuit.c` | Choose avoidance headings, expire paths and select idle pursuit targets | `map_unit.h`, `unit_cleanup.h` |
| `src/overlays/descriptor_07/map_unit_idle_avoidance.c` | Save the idle origin, time steering and start a return route | `map_unit.h`, `unit_cleanup.h` |
| `src/overlays/descriptor_07/map_unit_lifecycle.c` | Resolve movement type, initialize units, detach squads and clean up defeats or stage exit | `army_records.h`, `character_record.h` |
| `src/overlays/descriptor_07/map_unit_legion_movement.c` | Advance the anchor, project formation positions and move followers | `map_unit.h`, `route_record.h` |
| `src/overlays/descriptor_07/map_unit_queries_and_legion_support.c` | Look up legion slots, test support geometry, convert coordinates and check survival | `army_records.h`, `stage_site.h` |
| `src/overlays/descriptor_07/stage_unit_and_site_services.c` | Score strongholds, manage membership, change class forms and credit items | `stage_site.h`, `character_record.h` |
| `src/overlays/descriptor_07/stage_map_timed_indicator_and_item_panel.c` | Tick the indicator and show item or equipment notifications | `stage_map_display.h`, `cutscene_panels.h` |
| `src/overlays/descriptor_07/stage_unit_fatigue_and_recovery.c` | Test camp eligibility, accumulate fatigue and restore HP | `character_record.h`, `stage_site.h` |
| `src/overlays/descriptor_07/stage_map_textures_and_framebuffer.c` | Load textures, set palettes and manage a framebuffer copy | `stage_map_draw.h`, `combat_draw_commands.h` |
| `src/overlays/descriptor_07/stage_map_dialogs.c` | Lay out, draw and poll messages and two-choice dialogs | `dialog134.h`, `panel_constructor.h` |
| `src/overlays/descriptor_07/stage_map_squad_display.c` | Cache and draw squad formations, markers and HP | `stage_map_display.h`, `member_sprite_count.h` |
| `src/overlays/descriptor_07/stage_map_events_and_outcomes.c` | Run stage overrides and timers, resolve defeat or victory and award results | `stage_map_events.h`, `battle_clash.h` |
| `src/engine/class_sprite_loader.c` | Decode class sprite keys and select palette blocks | `class_sprite.h`, `boot_command_stream.h` |
| `src/engine/boot_scene_getters_and_transitions.c` | Supply boot scene records, route story requests and load clash overlays | `boot_mode_message_fields.h`, `battle_clash.h` |
| `src/engine/battle_and_cutscene_launch.c` | Read launch configuration, select battle or script, dispatch results and clean up | `launch_config.h`, `cutscene_panels.h` |
| `src/engine/boot_menu_overlay_dispatch.c` | Load menus and dispatch their results and drawing by overlay selector | `cold_boot_071280.h`, `cold_boot_loader_79730.h` |
| `src/engine/panel_text_input_and_motion.c` | Expand text, process panel input, draw controls and animate rectangles | `cutscene_panels.h`, `army_org_list_cursor.h` |

## Records, globals and flags

### Map unit watch list

Offsets are bytes from a `MapUnit`, stride `0xC0`. The pool at `0x801F1080` holds 50 objects.
`g_map_unit_ptrs` at `0x801F0CB0` indexes them. `g_map_unit_active_count` is the iteration bound.
The count used by victory mode 2 and ESET capacity checks lives separately at `D_801F0FDE`.

| Offset | Storage and use |
| :- | :- |
| `+0x00`, `+0x04` | Flags word and squad index byte. Indices 0-29 normally use player records, 30-49 scenario records. Check the player bit separately. |
| `+0x08`, `+0x14` | XYZ floats and signed coarse cell. Horizontal distance uses X and Z. |
| `+0x18`, `+0x1C` | Current and desired facing in turns. Positive X, negative Z, negative X and positive Z correspond to 0, 0.25, 0.5 and 0.75. |
| `+0x20`, `+0x24` | Waypoint count byte and current one-based waypoint word while following a route |
| `+0x28`, `+0x34`, `+0x40` | Three XYZ waypoints. Their cell words begin at `+0x58`. |
| `+0x4C`, `+0x64` | Separate destination XYZ and home cell, also used for pursuit |
| `+0x68`, `+0x6C` | Cell list ending in -1 and route state word |
| `+0x70`, `+0x74` | Movement type and signed site index. Location -1 means no site. |
| `+0x78`, `+0x7C` | Pending request word and context-specific argument, often a unit or site |
| `+0x80`, `+0x84` | Explicit target and acquired pursuit target. Each can be -1. |
| `+0x88`, `+0x8C` | Mode-dependent timer and tracking refresh counter |
| `+0x91`, `+0x92` | Route mode and idle mode. Temporary responses save mode and angle at `+0x98` and `+0x9C`. |
| `+0xA0`, `+0xA4`, `+0xA8` | Search workspace, optional `RouteRecord` and candidate index list ending in -1 |
| `+0xAC`, `+0xB0`, `+0xB4` | Displacement heading, remaining distance and other unit index |
| `+0xB6`, `+0xBA`, `+0xBB` | Shared travel and rest halfword, ESET node byte and supply selector byte |

### Masks by owner

The same number can have unrelated meanings at different offsets. In particular, camping sets a unit flag while automatic camp entry starts as a request.

| Owner | Masks used by these paths |
| :- | :- |
| Unit `+0x00` | `0x01` active, `0x02` route or turn order, `0x04` explicit unit target, `0x08` player, `0x10` wakeable |
| Unit `+0x00` | `0x20` required by the player request scan and some target filters, `0x40` legion membership including anchor, `0x80` anchor, `0x200` site target during editing |
| Unit `+0x00` | `0x1000` displacement and dormant-path exclusion, `0x2000` temporary response, `0x4000` force pattern 0, `0x8000` formation regroup check, `0x10000` follower realignment |
| Unit `+0x00` | `0x20000` camp, named `MAP_UNIT_FLAG_CLASH_ALT`, `0x40000` moving, `0x800000` saved destination valid |
| Unit `+0x00` | `0x01000000` and `0x80000000` clash marks, `0x04000000` skips supply pass, `0x08000000` skips ordinary gate path during diversion, `0x20000000` wake request |
| Pending `+0x78` | `0x01` arrival, `0x10` clash, `0x40` player site transfer, `0x2000` camp entry, `0x4000` camp exit |
| Pending `+0x78` | `0x8000` leave or disband, `0x10000` opposing site transfer, `0x40000` capacity trim |
| Site flags | `0x02` counted for player control and rewards, `0x04` opposing control path, `0x08` proximity scan, `0x10` HQ |
| Character status | `0x02` squad leader, `0x04` petrified |

### Other records and controller globals

| Record or global | Interpretation |
| :- | :- |
| `g_squad_records` at `0x801971F0` | `SquadRecord` stride `0x19`. Number at 0, flags at 1, five member IDs at 2, five positions at 7, ten item bytes at `+0x0D`. Member 0 is empty. |
| `g_legion_records` at `0x801969B8` | Ten `LegionRecord` rows of `0x0B` bytes. Flags at 1, five squad indices at 2, formation at 8, movement type at 9 and `11 - occupied` at `+0x0A`. Empty slot `0xFF`. |
| `CharacterRecord56` and `CharacterRecord` | Player stride `0x38`, scenario stride `0x34`. Primary and secondary class at `+0x11` and `+0x12`, max HP at `+0x16`, HP at `+0x18`, alignment at `+0x1B`, fatigue at `+0x32` and status at `+0x33`. |
| `D_8018F481`, `D_801F1070` | Stage ID and site count |
| `D_801F0DE0`, `D_801F0DE8` | Map state and substate. Idle 0, route editor 1, camera 2, unit menu 4, dialog 9, clash dialog `0x11`, results `0x1B`, defeat `0x1C`. |
| `D_801F3658`, `D_801F365D` | Selected unit index and control byte. Mask 1 marks modal work, mask 2 pauses the ordinary loop. |
| `D_801F0DFC`, `D_801F0E00`, `D_801F0E04` | Active request and two arguments. A site transfer carries unit and site, a clash carries two indices. |
| `D_801F3610`, `D_801F0CA4` | Camera activity gate and current camera action |
| `D_801F3A38` | Shared distance scale `R`, initialized to `1.6f`. Some tests use absolute world distances instead. |

## From cursor to movement

### Coordinates and passability

`stage_map_hit_test_unit` tests one projected unit. `func_00108500` returns the first site in scan order within the screen radius.
The limit is inclusive at 12 pixels normally and 25 in wide mode. When a unit is selected, the site scan checks passability at the cursor's world position.
`stage_map_update_cursor_input` clamps the cursor to X 40-280 and Y 30-210 on its ordinary movement path.

The world bounds in order are `D_801F0D98`, `D_801F0D9C`, `D_801F0DA0` and `D_801F0DA4`.
Write them as `xmin`, `zmin`, `xmax` and `zmax`. Width `W` and height `H` come from `D_801F0DA8` and `D_801F0DAC`.

~~~text
column = trunc((x - xmin) * W / (xmax - xmin))
row    = trunc((z - zmin) * H / (zmax - zmin))
cell   = row * W + column
worldX = xmin + (xmax - xmin) * gx / 256
worldZ = zmin + (zmax - zmin) * gz / 256
~~~

`stage_map_grid_to_world_pos` uses the last two expressions and samples terrain height.
The route code uses 64 by 64 coarse cells and 256 by 256 fine cells. The resource bank selectors are `+0x33` and `+0x32` respectively.
A grid coordinate is a fraction of the span. The spline builder adds a half fine cell when choosing a cell center.

`stage_map_check_cell_passable` applies these tests in order.

1. Require `xmin < x < xmax` and `zmin < z < zmax`. An edge or exterior point returns -1.
2. Read the coarse tile at `cell`. Type 1 uses cost row 2 for this test and skips the region policy.
3. For other types with a region map at `D_801F361C`, compare the current region at `map_cell` with the destination at `64 * row + column` on the following stages. An out-of-range destination returns -2. A zero second policy output returns -1.
4. Reject `D_801F36D8[kind][tile] == 0xFFFF` and tiles `0x02`, `0x0A` and `0x17` with -1. Otherwise return the cell, including 0.

| Stages with region checks | First region ID returning -2 | Policy function | Site count override |
| :- | :- | :- | :- |
| `0x27` | 10 | `func_0013A558` | 3 |
| `0x2F`, `0x30`, `0x3C`, `0x3D` | 19 | `func_0013AA40` | 6 |
| `0x33` | 10 | `func_0013B350` | 4 |

These six stages are called **region stages** below. The site count overrides come from the site loader.
The return code matters. In target mode 1, `stage_map_update_route_editor` can show a valid selection for -1 with a nonempty unit list. That exception excludes -2.

### Editing and searching a route

`stage_map_cmd_begin_waypoint_edit` rejects movement type 7 and redirects a legion selection to slot 0.
`stage_map_save_unit_for_waypoint_edit` clears `0x80000` on the live unit before copying it to `D_801F38D8`.
Cancel removes the last point first. With no points left, `func_00105C78` restores the snapshot while preserving the current list pointer at `+0xA8`.

`stage_map_apply_route_list_selection` requires a nonnegative cell, fewer than three points and `(flags & 0x204) != 4`.
`stage_map_commit_selected_unit_route` sets the cursor to 1, recomputes coarse cells, starts route state 1, sets flag `0x02` and cancels the first matching region timer.
`stage_map_clear_selected_unit_route` clears count, route state and flags `0x02`, `0x04` and `0x200`. At a site it can retain the current position as a destination.

**Cell repair.** `func_00106F34` checks all three cell words with the unit's actual cost row.
For a blocked cell it takes the first finite cost at offsets `-65, -64, -63, -1, +1, +63, +64, +65`, subject to flat index bounds.
Without a candidate it leaves the cell alone. It changes neither the XYZ point nor the region policy. A flat step can wrap across a row boundary.

**Search.** `func_00107E38` explores eight neighbors. A regular destination tile of cost `v` costs `10 * v` orthogonally or `14 * v` diagonally.
A cost of `0xFFFF` or nonzero `D_801EB520[fromTile][toTile]` blocks an ordinary edge.
The goal uses base cost 1 and skips those two tests. Bounds, visited flags and the avoidance mask still apply.
Only a strictly cheaper path rewrites a predecessor. The resulting cell list ends in -1.

### How cells become a spline

`func_0011AECC` leaves lists shorter than three cells on the direct path.
For longer lists, `RouteRecord` holds pointers to X, Z, knots, X coefficients and Z coefficients at offsets 0, 4, 8, `0x0C` and `0x10`.
Count is at `+0x14`, base parameter step at `+0x18` and current parameter at `+0x1C`.

1. Start at the unit's actual XZ. For each later cell `c`, `func_0011ABD4` scans the 4 by 4 block starting at `(4 * (c % 64), 4 * floor(c / 64))` on the fine map.
2. A new low cost records the point and resets tie sums. Equal minima add only the later offsets. With ties, each local coordinate is `trunc(sum / (ties + 1))`. The first minimum contributes zero to the sums.
3. Convert fine index `i` on each axis to `low + i * span / 256 + span / 512`. Replace the last point with the pursuit destination if `+0x91 == 1` and `+0x84 != -1`, otherwise the current waypoint.
4. Accumulate straight XZ distances between samples, then divide each cumulative length by the total. `stage_map_build_xz_spline` uses the same normalized knots and solves each axis with zero endpoint coefficients.
5. `stage_map_sample_xz_spline` samples both axes. For one coordinate, `stage_map_sample_spline_coordinate` uses the interval ending at the first knot at or above the query, with endpoint intervals for outlying queries.

For interval width `h`, offset `d` from its left knot, endpoint values `y0` and `y1`, and stored coefficients `a` and `b`, the polynomial is

~~~text
slope = (y1 - y0) / h
y     = y0 + d * (slope - (2*a + b)*h + d * (3*a + d*(b - a)/h))
~~~

Let `d01` be the XZ distance from the first point to the sample at parameter 0.01.
`stage_map_route_parameter_per_distance` returns `q = 0.01 / d01`.
`stage_map_route_base_parameter_step` and the builder use `q * 45 / 3840`. Progress starts at zero.
Keep adjacent points distinct. The divisions by interval width, total length and `d01` have no local zero guard.

### Movement type and speed

`stage_squad_get_movement_type` reads the squad **number** at byte 0. Number `0x1F` forces type 7 except on stage 8.
Number `0x20` forces 7 on `0x27`, `0x2D`, `0x2E`, `0x2F` and `0x3C`.
Otherwise an empty member contributes 0, a soldier ID of 100 or above contributes 2 and a character contributes the movement type of its secondary class.
Numbers from `0x1F` use scenario characters. This scan has no HP test.

`army_resolve_squad_movement_type` picks the first entry of `D_80186FBC` present among the five inputs, defaulting to 7.
The [runtime reference](map-ai-eset-runtime.md) records the priority as `7, 2, 6, 3, 5, 4, 1`.
`stage_legion_get_movement_type` repeats the reduction using occupied squads' types and 0 for empty slots.
One higher-priority member can determine the result.

`func_00106E48` samples the coarse tile at the supplied position using the moving unit's own type, even when the search used the legion type.
For cost `v`, set `T = 2 * D_801E862C[v]` for 1-15, otherwise `T = 4`. The speed fallback grants no permission to enter a blocked tile.

| Travel branch | Amount `A` subtracted from 35 |
| :- | :- |
| Solo in `func_00125460` | `T` |
| Anchor in `func_0012C788` with `N` occupied slots including itself | `min(30, T * (10 / (11 - N)))` using floating point |
| Deferred follower in `func_0012C788` | 0.9 on a spline, 0.7 on a straight leg |

~~~text
multiplier = (35 - A) / 100
s          = 45 / 3840 = 0.01171875
direct     = s * multiplier along the XZ unit vector when distance > s
spline     = sample at t, then add baseStep * multiplier to t
~~~

At or inside `s`, direct travel snaps to the endpoint. Spline completion tests the new `t >= 1`.
At `T = 4` a solo unit advances 0.0036328125 world units per unobstructed long step. An anchor with five occupied slots gets a multiplier of about 0.28333.
The anchor uses the live count from `map_unit_count_legion_squads`. Its stored `field_0A` alone cannot change this speed.
For a waypoint turn, the anchor passes `(6 - N) * 0.1` to `func_00106CE0` and a deferred follower passes 0.5.
If current and target angles still differ, the legion step restores the old XYZ and spline progress and cancels completion for that call.

### Formation spacing and catch-up

`map_unit_update_legion_anchor_movement` advances the lead squad. If a member is camped or the legion type is 7, the dispatcher skips ordinary group travel.
`map_unit_update_legion_movement` uses `D_801EB118` for visit order and `D_801EACE0` for each slot's reference, forward and sideways offsets.
The reference can itself be a follower. Formations 1-8 keep slot order. Pattern 0 fills an empty slot 2 from 1 and empty slot 3 from 4 in the working copy.

~~~text
F = 0.8 * forward
L = 0.8 * sideways
theta = 2 * reference.angle * D_801EE858
x = reference.x + cos(theta)*F - sin(theta)*L
z = reference.z - sin(theta)*F - cos(theta)*L
~~~

The update samples height at the projected point. `map_unit_get_normalized_formation_error` uses the stored formation and factor `D_801EE830`, then divides the XZ miss by 0.8.
The separate [battle support test](#legion-support-and-battle-clashes) projects from the receiving squad.

- Anchor flag `0x4000` forces pattern 0. With a spline, slots 1-4 try `t + k * 0.8 * q` for `k = 2, 1, -1, -2` respectively. Outside `[0, 1)` they use the ordinary projection.
- A valid sample can bypass tile checks. With both `0xC000` bits set, a follower whose stored waypoint differs from its position gets a deferred waypoint instead. Flag `0x02` selects deferred travel.
- `map_unit_step_toward_target` caps a normal catch-up step at 0.005 and copies the goal when closer. The guarded path tests costs and tile transitions. Fallbacks use 0.8 as the distance gate to the reference and then the anchor.
- With anchor `0x8000` set, a follower without `0x02` counts as stationary below 0.010986328125 XZ displacement. Exactly `N - 1` such followers clear the anchor bit. Even a full 0.005 step is below that threshold.
- `map_unit_step_displacement` takes priority under `0x1000`. It tries a 0.1171875 step and spends that much remaining distance even on failure. A negative remainder clears `0x1000` and sets regroup flags for legion members.

## Strongholds and Chaos Frame

### Reading a site

Two views advance by the same `0x24` stride. `MapLocation` and the local `SiteEntry` start at `0x801951B0`.
`g_stage_site_records` starts 28 bytes later at `0x801951CC`, where `StageSiteRecord` begins with the flags.

| Field | From full row | From flags | Source or meaning |
| :- | :- | :- | :- |
| Text | `+0x00` | | 21 bytes copied from source byte 1 |
| Occupant count and pointer | `+0x15` and `+0x18` | | Runtime list of squad indices, terminated by `0xFF` when allocated |
| Flags | `+0x1C` | `+0x00` | Big-endian source bytes 25-26 plus the descriptor addend on normal initialization |
| Rate | `+0x1E` | `+0x02` | Source byte 24, used for morale comparison and soldier yield |
| Base | `+0x20` | `+0x04` | Big-endian source bytes 22-23, used for Goth and soldiers |

`stage_site_load_records_or_refresh_occupants` reads resource `0x021AF9F8`, section 2.
After the descriptor's first byte, each four-byte entry holds a one-based record ID and a halfword addend.
The source row starts at `28 * (ID - 1)`. With `D_801F1038` clear, the loader initializes flags and can force the control bits to `0x02` when stage flag `0x11` is set.
On refresh it collects units with matching `location`, frees the old list and leaves a null pointer for an empty site.

### From approach to control change

`func_00109C3C` requires `(flags & 0x201011) == 0x11`, site mask `0x08` and strict proximity inside `R * D_801EE110`.
It records the location for a matching side, or either side on region stages. Presence and transfer are separate decisions.

- On ordinary stages a player unit with no pending request can target a site lacking `0x02` if its occupant pointer is null and the first character is alive and unpetrified. Below index 30 it must also be stationary with no waypoints.
- `func_00131828` supplies another path. It converts arrival request `0x01` to `0x40` for the first ordinary site without `0x02` strictly within `R * D_801EEA38`.
- `stage_map_dispatch_pending_unit_requests` cancels `0x40` if the current location already has `0x02`. At the target, a unit in slots 30-49 with `(flags & 0x19) == 0x11` strictly inside `R * D_801EE3A0` also cancels it.
- An opposing claim requires no `0x04` and a null occupant pointer. Region stages also require `0x02`. The second dispatcher pass handles `0x10000` only when the player scan handled nothing and the controller and request are idle.
- The opposing unit needs both `0x11` bits and must be strictly within `R * D_801EE3A8` of the target. Any slot 0-29 with both `0x11` bits in the same disk contests the claim. Success clears `0x02`, sets `0x04` and calls `stage_site_penalize_chaos_frame`.

### Liberation versus capture

`func_0012FBB8` scores a player transfer. Rate `0xFF` or squad index 30 or above returns 0 without a roll or a Chaos Frame change.
Otherwise average the alignment of IDs **1-98** across the five member slots, using integer division. With no qualifying members use 50.
The test excludes ID 99 and has no HP, leader or petrification filter. It reads alignment and writes `g_chaos_frame` at `0x801936A9`.

~~~text
A = integer mean alignment, or 50
M = rate & 0x7F
H = 40 if rate has bit 0x80, otherwise 0
roll = random value modulo 8
score = (abs(A - M) + roll + H) & 0xFFFF
new Chaos Frame = clamp(old Chaos Frame + delta, 0, 100)
return value = 1 if score >= 31, otherwise 0
~~~

| Score inclusive | 0-5 | 6-15 | 16-30 | 31-50 | 51-80 | 81-110 | 111-140 | 141+ |
| :- | :- | :- | :- | :- | :- | :- | :- | :- |
| Chaos Frame delta | +2 | +1 | 0 | -1 | -2 | -3 | -4 | -5 |

With the high bit clear, a gap of 23 is safe even on roll 7. A gap of 24 incurs a penalty only on 7.
A gap of 31 always incurs one. With the high bit set on a scored site, even equal alignment and morale give a score of 40-47.

For player indices below 30, map mode 2 defers the transfer to camera action `0x11`. Both the direct dialog and the camera handler inspect the old `0x04` bit and the scorer's return.
The camera path adds a speaker-dependent offset to the base. Mode 0 scores silently.

| Prior ownership and result | Direct message | Camera base | Final control |
| :- | :- | :- | :- |
| Old `0x04` set and return 0, favorable liberation branch | `0x00` | `0x10` | Clear `0x04` and set `0x02` |
| Old `0x04` absent or return 1, capture or alternate branch | `0x20` | `0x29` | Clear `0x04` and set `0x02` |

Both branches qualify for the same player site checks. A message alone cannot establish the Chaos Frame delta.
Losing a site uses a separate fixed deduction of 2, clamped to 0-100 and skipped for `rate == 0xFF`.

### Soldier yield per controlled site

`stage_site_calc_bonus_soldiers` visits only sites with `0x02`. For each, use `P = 50` for rate `0xFF`, otherwise `P = rate & 0x7F`.

~~~text
fraction = base * (P / 100.0f)
amount   = trunc(fraction * 0.01)
yield    = 1 if amount == 0, otherwise amount
bonus    = sum of site yields narrowed to an unsigned byte
~~~

The intermediate is a float and the final scale is a double. Truncate **before** summing.
Base 400 at 50 gives 2. A controlled site with base 0 still gives 1. With no controlled sites the sum is 0.
The [mission payout](#mission-payout) applies the army cap later.

## Fatigue, camp and the stage clock

### Counting time

Let `S = D_800E9C13 + 1`. Count eligible updates when testing rates. Camera activity, pause and controller state can interrupt them.
`func_00105A6C` makes `20 * S` calls to `calendar_step_stage_clock` at one tick per second on the ordinary path.
Region stages use `2 * S` calls at four ticks per simulated second. A nonzero `D_801F105A` halves the call count.
`stage_map_update_and_draw_timed_indicator` spends one unit of that byte per 30 eligible countdown ticks in unpaused state 0.

The unit loop normally dispatches `S` substeps. With `D_801F105A` nonzero only substep zero updates fatigue.
`stage_map_draw_clock_hud` draws the current and conditional second hour-minute pairs. The HUD does not advance the clock.

`stage_map_update_time_of_day_lighting` caches the hour at `D_801F0E0A`. Day covers hours 6-17, night 18-23 and 0-5.
On entering hour 6 with updates enabled it calls `stage_update_day_night_class_forms` with mode 1. At hour 18 it calls mode 0.

| Transition | Secondary class changes | Other effects |
| :- | :- | :- |
| Dawn, mode 1 | `0x60` to `0x5F` and `0x2B` to `0x2C` | For player records the first pair also changes primary class. Squad and legion movement types can refresh. |
| Dusk, mode 0 | `0x5F` to `0x60` and `0x2C` to `0x2B` | Same primary-class rule for player records |
| Mode 2 | Select by current hour | Uses the same daytime interval. In modes 0-2, scenario records change primary class for either pair only when it matched the old secondary class. |
| Mode 3 | `0x60` to `0x5F` and `0x2C` to `0x2B` | Returns after the player pass, before updating scenario records |

### Two recovery paths

`stage_update_units_fatigue_and_recovery` first checks up to ten character records per call, cycling through 200 entries across two banks.
`stage_rebuild_character_recovery_exclusions` marks index 0 in each bank, missing secondary classes, zero HP and members of squads with flag 1.
For an unmarked record the sweep removes up to 4 fatigue and restores up to 4 HP, bounded by zero and max HP respectively.

The unit pass requires `0x10` set and `0x1000` clear. It calls `stage_unit_tick_fatigue` first.
A return of -1 tries `stage_unit_tick_rest_recovery`, even if travel already changed the counter.
A second -1 skips the state check. Otherwise `stage_unit_apply_fatigue_state` receives the resulting **squad** maximum.

### Travel and rest share one counter

`map_unit_init_from_squad` initializes `half_b6` to zero. Residual ticks carry between movement, rest and battle.
Character fatigue is a separate byte.

| Operation | Base step | Night second step | Trigger |
| :- | :- | :- | :- |
| Travel | Add 3 for type 1 outside a legion, otherwise 2. Item `0x1A` halves the base with an integer shift, yielding 1. | Add 1 | After each addition, if above 180, subtract 180 and increment fatigue. |
| Rest | Subtract 3, or 6 with item `0x1B` | Subtract 2 | Before each subtraction, if below the step, reset to 180 and recover instead. |

Travel requires active, moving, uncamped, state 0 and squad index other than 30.
`stage_unit_increment_fatigue` adds 1 to each living, unpetrified character below its cap.
The cap is 100, or 50 on stages `0x3F` and `0x40`. Values already above the cap are left alone.

**Rest eligibility** follows several branches in order.

- Inactive or camped units qualify immediately once the outer checks pass.
- A stationary unit with a valid location enters the direct site test. Squad 30 enters that test even when moving or at location -1.
- In that test, player flag `0x08` plus site `0x02` qualifies. Site `0x04` also qualifies on either side. The region-stage predicate is another way through this branch.
- A stationary legion member can additionally use a stationary anchor's valid site. This fallback requires `0x02` for player members or `0x04` for the other side.

From zero at daytime step 2, travel first increments fatigue on call 91, leaving 2 ticks.
From 180, normal daytime rest first fires on call 61, or call 31 with item `0x1B`.
From zero at night, rest fires in the first phase and the second leaves 178. A liberated site uses this same rest calculation.

`stage_unit_recover_fatigue_and_hp` removes 2 fatigue down to zero and restores 1 HP below maximum for each living, unpetrified character with a secondary class.
Soldiers do not contribute to the returned maximum. For soldier HP, skip status `0x04` and let `M` be pool max HP and `T = floor(M / 3)`.
Use the first ceiling among `T`, `2*T` and `M` at least as large as current HP. Add 1 up to that ceiling, or clamp an overfull value to `M`.
At `M = 100`, HP 32 reaches 33, 33 stays at 33 and 34 can rise to 66. This branch has no zero-HP exclusion.

### Manual and automatic camp

The manual predicates scan living character IDs 1-99, including petrified characters. For `0x40` they scan every occupied squad of the legion.
An empty qualifying set gives maximum 0.

| Action | Test and effect |
| :- | :- |
| `stage_map_cmd_enter_camp` | Reject a stationary unit at a liberated site, using the anchor for legion location and motion. Reject the selected unit's tiles `0x08`, `0x10`, `0x11` and `0x12`. Require maximum fatigue at least 10. |
| Successful manual entry | Release path data on the solo unit or anchor, set `0x20000` across the unit or group, cancel the selected squad's first matching region timer and return to state 4. |
| `stage_map_cmd_exit_camp` | Require maximum strictly below 90. At 90 the command still fails. Success clears camp across the same scope without a site test. |
| Automatic entry | A returned maximum of exactly 100 with `(flags & 0x21000) == 0` starts the entry checks. A solo player below index 30 skips tiles `0x08` and `0x0F` through `0x13`. |
| Automatic exit | At maximum 0 only a camped unit reacts. Exit clears camp on that requesting unit. |

Player units below index 30 queue `0x2000` for entry or `0x4000` for exit.
For a legion, an existing entry request can stop another from being queued. Finding a camped squad first sets the current request.
The dispatcher applies the change directly or via camera actions `0x1E` and `0x1F`. Entry can camp the whole legion.
Other units clear paths and change camp flags directly. Intermediate maxima cause no automatic transition.

## Legion support and battle clashes

### Contact and descriptor handoff

`func_0010A128` rebuilds the candidate list. Normally the search disk is centered `1.5 * R` ahead along the facing vector with radius `R * D_801EB2F0[unit_kind]`.
Camp centers the disk on the unit with radius `1.2 * R`.
An ordinary player encounter also requires the opponent strictly inside `R / 2` of the player, or 0.8 at the initial scale.
The outer test still applies. Both units must be active and wakeable, with neither `0x200000` nor `0x1000` set.
The player needs `0x20`, an empty pending word and idle map state. A still-owned opposing clash request prevents a second pairing.

The scan writes the opponent index at `+0x7C` and sets pending `0x10` on both units.
Stage flag `0x24` and an active request can each block the dispatcher from starting camera action `0x0F`. `stage_map_update_clash_dialog` calls `stage_prepare_battle_clash` with the retained pair.
This is the point to inspect `g_battle_clash_descriptor` before engine launch.

| Record | Byte layout |
| :- | :- |
| `BattleClashDescriptor` at `0x801976D8`, size `0x1C` | Flags at 0, terrain at 1, hour at 2. Side 0 starts at `+0x04` and side 1 at `+0x10`. |
| `BattleSideSource`, size `0x0C` | Squad byte at 0, flags at 1, relative angle float at 4, normalized support error float at 8 |
| Side flags | `0x01` support link valid, `0x02` camp, `0x04` unit `0x1000`, `0x08` terrain defense marker |

Normal preparation sets descriptor flags to 1 and uses the current hour. An ordinary second unit receives both clash marks.
A second index at least 256 adds descriptor `0x40`, stores the index's low byte, uses the first tile and zeroes side 0 angle. It skips side 1's ordinary angle and support setup.
`func_00118644` separately writes descriptor flags 2 for a source and location.

1. If side 1 has no `0x02` order or no waypoints, take its tile and set its side bit `0x08`. Otherwise try the same test on side 0. If both are traveling, use side 1's tile.
2. Check that tile against **side 0's** movement row. A blocked tile falls back to terrain 11 or 3 according to the stage selector.
3. On a passable tile, a positive `func_0013A268` at side 0's XZ selects terrain 100. Otherwise encode a selected site as `0x80 + siteIndex`. Away from a site, tiles 15 and 19 use the fallback, and other tiles pass through.
4. `map_unit_relative_heading_to_unit` gives the heading convention. Subtract the current unit's facing from the bearing to its opponent and wrap to `[0, 1)`. The descriptor stores each side's relative angle separately from support error.

### Link range and facing error

`func_0012E968` and `map_unit_find_legion_slot` search enabled rows with row bit `0x80` clear for player units and set for other units. They return the row and slot respectively, or -1 on a miss.
`stage_check_active_legion_support` requires membership `0x40`, a nonzero formation, neither `0xC000` bit on the anchor and no `0x1000` on the receiving squad.
Slot 0 cannot receive support. Every listed link must be **at most 1.04** in XZ. A rear slot also requires its intermediate squad free of `0x1000`.
Keep the referenced slots populated. The rear tests dereference them directly.

| Receiver | Required links | Immediate reference | Angle entries for formations 1-8, in eighths of a turn | Factor `K` |
| :- | :- | :- | :- | :- |
| 1 | 0 to 1 | 0 | `0 5 7 6 1 7 7 1` | `D_801EE898` |
| 2 | 0 to 2 | 0 | `4 1 3 2 3 5 5 3` | `D_801EE8A0` |
| 3 | 0 to 1 and 1 to 3 | 1 | `0 5 7 6 1 1 7 7` | `D_801EE8A8` |
| 4 | 0 to 2 and 2 to 4 | 2 | `4 1 3 2 3 3 5 5` | `D_801EE8B0` |

For the selected table entry `e`, project **from the receiver** toward its expected reference position.

~~~text
theta = 2 * (e / 8.0 - (0.25 - receiver.angle)) * K
px    = receiver.x + 0.8 * cos(theta)
pz    = receiver.z - 0.8 * sin(theta)
error = hypot(reference.x - px, reference.z - pz) / 0.8
~~~

Success sets side flag 1 and stores `error` in `distance`. Failure clears both the bit and the distance.
A zero distance therefore needs the flag to distinguish a perfect formation from a failed link.
`battle_count_legion_support_soldiers` also requires a valid support row, an acting squad different from the anchor and `abs(error) < D_801F6CD0`.
Each living anchor soldier without status `0x04` contributes `min(3, ceil(HP / floor(maxHP / 3)))`.
Keep pool max HP at least 3. `battle_count_soldiers_from_hp` subtracts that chunk in a loop before applying the cap.

### What survives a clash

`func_00119454` adds **90 counter ticks** at `+0xB6` to the first combatant and, unless descriptor `0x40` is set, the second.
It clears camp for each affected combatant's group. With 100 ticks before battle, the next eligible daytime step of 2 reaches 192, fires once and leaves 12.

`stage_squad_has_living_member` can zero a whole squad's HP when the first scenario character is dead or petrified.
This special check covers slot 30, plus 31 on `0x2D` and `0x2E`.
`stage_squad_all_living_members_petrified` returns true even with no survivors. Check survival separately.

| Path | Decision and resulting membership |
| :- | :- |
| First member lost | A surviving primary with an unpetrified survivor can queue `0x8000` for first-member death with result bit 2 or petrification with result bit 4. A surviving paired secondary can leave directly on death with bit 2 or first-member petrification. |
| `map_unit_leave_or_disband_legion` | A departing follower resets its route and targets, shifts the remaining suffix left and appends `0xFF`. An anchor disables the row, clears squad flag 2 and releases all occupied members. Nonplayer followers receive a wake request. |
| `func_001191CC` | Remove zero-HP soldier IDs. An over-capacity player anchor queues `0x40000` unless `0x8000` is pending. The other side can trim immediately. |
| `map_unit_trim_legion_to_soldier_capacity` | Excess equals occupied follower slots 1-4 minus anchor member IDs at least 100 in slots 1-4. Remove positive excess from slot 4 backward, skipping holes. This function counts IDs without another HP test. |
| `map_unit_detach_from_legion_on_undeploy` | For a departing slot 1 pull forward slot 3, for 2 pull forward 4, otherwise empty the rear slot. An anchor clears row bits `0x05` and releases the group. |
| `stage_cleanup_post_stage_player_army` | Check first-member HP, then limit followers by living soldier IDs in all five anchor slots. Clear deployment. Player rows 0-98 lose fatigue and petrification and living characters return to max HP. |

The player request dispatcher gives leave priority over capacity trimming. Camera actions `0x22` and `0x25` defer the corresponding operations.
Trimming refreshes the movement type and `11 - occupied`. Count the anchor among occupied slots.

## ESET AI, pursuit and supplies

For the evidence behind deployment, dormant starts, operator edits and runtime addresses, use [Map AI and ESET runtime](map-ai-eset-runtime.md).
The following connects those observations to the current order handlers and distinguishes scheduled conditions from direct reads.

### Wake and order application

`func_001960A8` loads the scenario. Section 1 seeds `+0xBA` from the start node and `+0xBB` from placement byte 7.
Section 2 uses 18-byte nodes starting at `0x801F0EBE`. Section 3 has a count at `0x801F0E18` followed by 10-byte condition rows. Each table has room for 16 rows.
For squad indices 30 and above, `func_00105CC0` requires `(flags & 0x1010) == 0x10` for the wake path.
A pending wake flag `0x20000000` takes priority. Ordinary gate evaluation excludes a follower without the anchor bit, a failed first-character HP test and `0x08000000`.

`func_00121DA8` requires wakeability. It sets active and squad deployment bit 4, clears old orders and targets, and saves the current position and cell.
Nodes 0 and 1 add no order here, 2 marks the saved destination valid and 3 selects idle pursuit.
For Section 2 rows, `eset_apply_section2_node` reads the action kind in byte 1.

| Kind | Action |
| :- | :- |
| 0 | Copy bytes 2 and 3 to route and idle modes. Byte 3 equal to 2 becomes idle 0 with the saved destination valid. |
| 1 | Read consecutive pairs at bytes 4-5, 6-7 and 8-9. A zero first byte ends the sequence. A zero second byte selects site `first - 1`. Otherwise use both as grid coordinates divided by 256. |
| 2 | Clear active and squad deployment while preserving wakeability. The unit can take a later transition. |

For kind 1, byte 2 chooses ordinary travel (0), pursuit (1) or avoidance (2). Avoidance starts with 90 ticks.
Byte 3 supplies idle behavior. Value 2 retains the last waypoint as a destination and resets idle mode to 0.
Supply at least one point for that combination. Coincident points can receive a Z adjustment of 0.0001.

### Conditions and gates

`func_001094BC` counts active, nonplayer sources at indices 30 and above into `D_801F0FDE`.
`func_0010ADB8` visits up to three unit slots per call and uses `func_0010A718` to accumulate latches.
At sweep completion it transfers conditions to evaluator bits. Kind 9 requires `0 < count <= row[6]`, so zero opponents can win a mission without satisfying this condition.

`eset_evaluate_section3_condition` accepts a one-based condition row. Most kinds read the corresponding bit at `D_801F0EBA`. A successful kind 9 read clears its bit.
Direct checks can have side effects.

| Kind in decimal | Direct evaluation |
| :- | :- |
| 16, 23 | Inclusive grid rectangle in bytes 2-5. Check this unit for 16 or the unit indexed by byte 6 for 23. |
| 21, 26 | Consume clash mark `0x80000000` or `0x01000000` respectively. Kind 26 additionally requires its unit predicate. |
| 22 | Require the exact hour in byte 6 and a clear moving bit. Success sets the moving bit. |
| 24 | Count equals waypoint cursor or count is zero. A one-point route can pass before arrival. |
| 25 | Every living, unpetrified scenario character has at least max HP and zero fatigue. Soldiers and empty slots do not block it. |
| 27 | Unit flag `0x02` clear and location equal to byte 6 minus one |

`eset_resolve_section2_gate` returns 0 for no transition. For codes 4-19, require active or wakeable and a nonzero successor in byte 17.
For ordinary kind 2 returns there must be room under 15 active sources for the unit or its entire legion. Four occupied slots fit at 11 and fail at 12.
Codes below 4 return 0. Codes 20 and above return `code - 19` only below count 15, before ordinary checks.

- Byte 10 names condition A. Operator byte 11 equal to 0 normally tests A for successor 17. Use valid one-based references. The code reads the kind at `A - 1` before its zero-reference branch.
- With byte 13 zero and B at byte 12, operator 1 selects byte 16 on A, otherwise byte 17 on B. Operators 2 and 3 use short-circuit AND and OR for byte 17.
- Nonzero bytes 13 and 15 extend the expression in C. Intermediate AND or OR steps evaluate eagerly. The final pair short-circuits. Byte 16 can then be a condition ID. Missing required final operands reach a diagnostic loop.
- If A is kind 14, a passing condition can select bytes 14-17 by the first controlled site among 1, 2, 3 and 6, bypassing ordinary capacity qualification. Kind 20 on stage `0x36` has a separate flag cycle.
- A nonzero ordinary successor replaces `+0xBA` and triggers wake. Result `0xFF` clears wakeability, cancels pursuit and runs `map_unit_defeat_and_cleanup`. Treat that terminal path separately from reversible kind 2 dormancy.

### Target choice and avoidance

`map_unit_find_nearest_reachable_target` returns a **list position**. It filters ordinary candidates by `0x31` and a finite destination tile cost.
The initial squared limit is the current waypoint distance squared, or 4050 on the final leg. A tracked final target can bypass those filters.
`map_unit_acquire_pursuit_target` resolves the list position to a squad index and copies its position and cell.

`map_unit_find_nearest_idle_pursuit_target` returns the **unit index**. It requires `0x11` and a final distance strictly below `1.8 * R`.
With `0x2000` it measures from the saved origin. Both nearest searches replace on equal distance.
`func_00125298` excludes the explicit target and masks nearby `0x31` units within `3 * R` for avoidance.
`func_00124FC0` marks seven rows of widths `3, 5, 7, 7, 7, 5, 3`, clipping at map edges.
`map_unit_reset_expired_avoidance_path` waits for a negative counter. `map_unit_update_idle_avoidance` rechecks the heading at zero and can route back to the saved origin.

### Automatic supplies

`func_00124B98` skips units with `0x04000000`. It tries actions in member order, so a success can end the pass before later members are tested.
Consumption removes one item and `stage_squad_compact_items` keeps the others in order.

| Check in order | Trigger | Effect |
| :- | :- | :- |
| `func_00123E38` | Positive HP and petrification | Item 6 clears status `0x04` on the character or soldier. |
| `func_00124018` | Living character below 35% max HP for selector 1, otherwise below 25% | Items 1 and 2 add 100 and 300 HP respectively. Item 3 adds 150 to living squad members including soldiers, capped by their maxima. |
| `func_00124328` | Living character at fatigue 70 or higher | Items 4 and 5 remove 20 or 50 fatigue from living characters, floored at zero. |

For a site diversion, `func_00124520` uses separate strict thresholds. Selectors 1, 2 and 3 test HP below 75%, 50% and 25% or fatigue above 75, 75 and 100 respectively.
Selector 4 disables this test. The caller requires a living first character and excludes player units and followers without the anchor bit.
`func_0012469C` first looks for a site with `0x04` or no occupants, then relaxes that preference.
A successful diversion sets `0x08000000` and saves the old cursor at `+0xBC` and the destination in waypoint 3. A pass with no remaining recovery need clears the flag, wakes the unit and restores the saved cursor and destination.

## Mission outcomes

### Scenario inputs and event priority

In `src/overlays/scenario/loader_00195410/scenario_stage_setup.c`, `func_001960A8` reads Section 0 when present.
Byte 0 supplies `D_801F1035`. Bytes 1 and 2 select victory and defeat modes at `D_801F1036` and `D_801F1037`.
Bytes 3-4 set the starting hour and minute, seconds start at zero and bytes 5-6 set the deadline at `D_801F0E0C` and `D_801F0E0D`.
A deadline hour of zero becomes `0xFF`. The minute survives unchanged.

`func_001390F0` checks special events, timed regions, defeat and finally victory. A return of 1 means it handled something.
Pause skips ahead to defeat checks. An earlier event can consume a poll even when a victory condition is already true.

| Earlier event | Trigger and consequence |
| :- | :- |
| Stage 2 | Stage flag 0 set and `(slot30.flags & 0x11) == 0x10`. Set node 1 and wake slot 30. Controlled site 7 can supply occupants for displacement. |
| Stage `0x0D` | Flags `0x11` and `0x0E` clear and evaluator mask 8 set. Camera `0x2A` targets grid (217, 153). |
| Stage `0x11` | Flags `0x11` and `0x0F` clear, site 0 controlled and no active request. Camera `0x2A` targets (145, 32). |
| Region timers | With camera, controller and request idle, scan eight slots. A changed region cancels its slot. Otherwise subtract `2 * S` down to zero. First expiry starts camera `0x2C` and consumes the poll. |

Camera `0x2A` sets the corresponding flag `0x0E` or `0x0F` and enters state `0x1D`.
`stage_map_shift_units_on_tile_0x17` shifts active, wakeable units other than type 1 by -0.15625 on Z for `0x0D` or X otherwise.
It recomputes the cell and clears destination validity. At countdown expiry with no unit shifted, it blocks tile `0x17` in eight cost rows.

### Defeat takes priority

Mode 1 checks HQ and characters. Mode 2 adds the deadline. Other values skip these defeat tests.
Later failures overwrite earlier reasons, so read this table from top to bottom.

| Reason | Failure | Destination |
| :- | :- | :- |
| 3, timeout | Mode 2 and `60 * hour + minute >= 60 * limitHour + limitMinute` | Camera `0x29` toward the boss site |
| 2, HQ loss | `stage_site_is_hq_liberated` finds no HQ or the first site with `0x10` lacks `0x02` | Camera `0x29` toward HQ |
| 1, character loss | `stage_is_protagonist_alive` requires player character 1 to survive. Stage 4 also requires the scenario character indexed by `D_801975DA` to survive. | Direct state `0x1C` |

Both character checks require positive HP and no petrification. `func_00139D74` compares hours and minutes only, without elapsed days or seconds.
Defeat sets stage flag `0x21`, clears pause and returns before victory. Camera `0x29` leads to the same defeat state.

### Victory and final site credit

- Mode 1 calls `stage_is_boss_defeated`. Normally slot 30 must lose **wakeable** `0x10`. Clearing active alone is insufficient.
- On `0x2D` and `0x2E` both slots 30 and 31 must lose `0x10`. On stage 8, site 6 having `0x02` also suffices.
- Mode 2 requires `D_801F0FDE == 0`. Other mode values do not produce a win in this poll.
- Stage flag `0x11` or stage ID `0x3F` suppresses this victory path even when the selected test passes.

Victory sets flag `0x21`. `stage_site_find_boss_location` returns site 0 on region stages, site 6 on stage 8, otherwise the first site with both absolute X and Z differences from slot 30 strictly below 0.01.
If found, the site loses `0x04` and gains `0x02` **before** rewards, without running the alignment scorer. A miss returns -1 and skips this write.

### Mission payout

Let `B` be the unsigned halfword at `0x801E7E1A + 12 * stageID`, `C` the Chaos Frame and `L` the unweighted sum of controlled site bases from `stage_site_sum_liberated_base`.

~~~text
C < 50     Goth = B + trunc((50 - C) * L / 25)
C >= 50    Goth = B + trunc((C - 50) * L / 50)
~~~

At Chaos Frame 0, 50 and 100 the awards are `B + 2*L`, `B` and `B + L` respectively.
The computed amount goes to `0x8021C744`. The new `g_player_goth` total caps at 9,999,999.

- The [per-site soldier bonus](#soldier-yield-per-controlled-site) goes to `0x8021C748`. For a valid starting pool, credit `min(bonus, 200 - total_count)` to both total and reserve. The 200 ceiling differs from the 120 indexed soldier HP entries.
- The nonzero reward halfword at `0x801936B8` takes priority over `0x801936BA`. The selected code goes to `0x8021C740`. `func_00130E60` uses bit `0x8000` for equipment and the low 15 bits for the ID. Victory passes mode 0.
- Stage `0x36` computes display values but skips all three grants. The override at `0x801936B8` still clears. Victory enters state `0x1B` with substate -1.

## Engine scenes, dialogs and display

Map state numbers, camera actions and boot scene requests have separate dispatchers.
A nonzero clash dialog result passes through map state `0x13`. The engine reads the shared clash descriptor when preparing overlays.

- `battle_load_clash_overlays` and `cutscene_prepare_battle_or_script_launch` first check descriptor mask `0x08` or nonzero `D_80197B60`, then descriptor `0x40`. These paths load the same preliminary overlay with different entry calls. The side defense marker is a different byte.
- `cutscene_read_launch_config` uses `D_8018F1A0 & 0x3FFF` as the resource index supplied by the launcher. If `field_6 == 1`, launch allocates `0x25800` bytes. A zero request or bit `0x8000` selects battle overlays `0x213B10` and `0x22A280`. Other requests start the script path.
- In the battle callback branch of `cutscene_update_input_and_battle_dispatch`, results 6 and 2 request `0x8006` and `0x8002`. Result 5 calls `story_event_resume_and_request_scene`. Zero leaves the request alone. `battle_and_cutscene_release_launch_resources` restores dialogue timing.
- `boot_menu_update_scene_requests` and `boot_menu_dispatch_frame` share `D_801977C8`. Selector 1 uses overlay `0x079730`, 2 uses army organization and 3 uses name and date entry. For army organization, result 1 requests `0xFFFE`, 2 requests state 7 and 3 resumes the story.
- `stage_map_update_message_dialog` and `stage_map_update_choice_dialog` return 2 while pending, 1 on confirmation and 3 on cancellation. A confirmed choice stores 0 or 1 separately at `D_8019EE40[0]`. Both choices can return 1.
- For engine panels, `panel_init_text_content` splits the key into `kind = key >> 16`, `bank = (key >> 12) & 15` and `entry = key & 0xFFF`. `panel_expand_text_substitutions` handles `0x8194` numbers and `0x8196` substitutions. Input starts from the list tail, drawing from the head.
- `class_load_sprite` chooses the first class key for variant 0 and the second otherwise. Resource index is `key >> 3`. Palette offset is `0x780 + (key & 7) * 0xA0`. For formation rendering inspect `stage_map_draw_squad_formations` and its cache separately from movement.

## Modder's cookbook

Keep a known-exact Rev 0 baseline. For a modified build, inspect the changed bytes and layout, then compare the same stage and inputs before and after the edit.
File names below refer to the [source table](#source-files). Each recipe includes a boundary test.

### How to edit liberation and Chaos Frame

In `stage_unit_and_site_services.c` change the delta bands in `func_0012FBB8`. To move the capture threshold from 31 to 36, change the `0x1F` penalty test and the final return threshold to `0x24` together.
Use scores 35 and 36 with old site `0x04`, then repeat without it. Compare both dialog paths and the actual Chaos Frame byte.
For loss alone change the subtraction in `stage_site_penalize_chaos_frame`. Check rate `0xFF` and starting Chaos Frame 1.

### How to edit travel and camping

- In `stage_map_hit_tests_and_passability.c` change `stage_map_check_cell_passable` for cursor eligibility. Check the cost row, region policy, repair and search separately. Test a type 1 unit, an edge point and a destination across a region boundary.
- For legion speed in `map_unit_legion_movement.c` change both branches of `func_0012C788`. Compare one and five occupied slots on a long straight leg and a curve. Watch for a turn restoring old progress.
- In `stage_unit_fatigue_and_recovery.c` tune `stage_unit_tick_fatigue` and `stage_unit_tick_rest_recovery` for rate, or `stage_unit_recover_fatigue_and_hp` for the size of each recovery. Check counters 0, 179 and 180 on both sides of dusk.
- Edit `stage_unit_has_fatigue_at_least_10` and `stage_unit_fatigue_below_90` for manual thresholds. Check 9, 10, 89 and 90. For forced camping keep `stage_unit_increment_fatigue` and `stage_unit_apply_fatigue_state` in sync. Test 99 to 100 and a stage with cap 50.

### How to edit legion support and capacity

In `map_unit_queries_and_legion_support.c` change all five `1.04f` comparisons in `stage_check_active_legion_support`.
Test one front link at the new limit, then a rear slot with only its intermediate link too long. Log both the support bit and the error.
For capacity, pair `func_001191CC` in `stage_map_requests_and_battle_clashes.c` with `map_unit_trim_legion_to_soldier_capacity` in `stage_unit_and_site_services.c`. Recheck the separate post-stage living-soldier count.

### How to edit ESET, time limits and rewards

- In `eset_unit_orders_and_supplies.c` follow `eset_resolve_section2_gate`. To require both A and B, set node byte 11 to 2, byte 13 to zero and byte 17 to the desired successor. Use valid A and B rows. Test each condition alone and both together with room for the group.
- For one mission edit Section 0 byte 1 for victory, byte 2 for defeat and bytes 5-6 for the deadline. Use defeat mode 2 for timeout. In `stage_map_events_and_outcomes.c` change `func_00139D74` only for a global comparison change. Test the minute before, exact equality and a simultaneous boss defeat.
- For boss rules edit `stage_is_boss_defeated` and check stage 8 and both double-boss stages. If the credited site changes, also review `stage_site_find_boss_location` in `stage_unit_and_site_services.c`.
- In `stage_site_records_and_unit_pursuit.c` change the final `0.01` scale or zero minimum in `stage_site_calc_bonus_soldiers`. Doubling the scale makes base 400 at 50 yield 4. At total 199 only 1 is credited. Test the byte sum around 255 and 256.
- In `stage_map_events_and_outcomes.c` change the two Goth divisors or the soldier ceiling in `func_001390F0`. Check Chaos Frame 49, 50 and 51, a newly credited boss site and stage `0x36`.

## Known quirks

- Fine-cell ties omit the original best offset. If the only minima are (2, 2) and (3, 2), the selected offset is (1, 1), which can cost more than either.
- `func_00128050` tests `dx*dx + dz + dz` against radius squared with `dz = unit.z - target.z`. This signed Z term makes local avoidance asymmetric. Idle pursuit uses a squared XZ distance.
- Petrified characters with HP can block manual camp exit while contributing nothing to a recovery pulse's maximum.
- `map_unit_leave_or_disband_legion` disables the anchor row before a fresh lookup in its common tail. The lookup can return -1. Inspect the resulting count before relying on the disabled row's `field_0A`.

## Open Unknowns

- The coarse and fine tile IDs, `D_801E862C` entries and `D_801EB520` transitions need independent identification before assigning named road or weather effects. The speed expressions establish no separate road or weather multiplier.
- The site radius factors `D_801EE110`, `D_801EEA38`, `D_801EE3A0` and `D_801EE3A8` remain symbolic here, as do the angle factors and battle cutoff `D_801F6CD0`. The contact and support radii cannot supply those values.
- The observed uses of unit `0x20` and `0x200000`, the two region-policy outputs and the remaining site bits do not establish universal gameplay labels. The site transfer paths show no independent persistent liberation versus capture classification.
- Exact localized names for numeric item, class, message and scene IDs require the corresponding tables. Extended ESET operators have code paths, but their use in retail data needs separate evidence.
