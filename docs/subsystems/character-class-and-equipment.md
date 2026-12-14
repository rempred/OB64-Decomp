# Character, class, equipment, inventory, calendar and story rules

This guide follows the US Rev 0 C sources from a class row to a living character, then through battle, army management, story scripts and saves. It describes static code paths. Worked examples are calculations, and the checks in the [cookbook](#modders-cookbook) are suggested tests for a modified build.

**Start with the operation you want to change.** A class can supply an attack, a different class can supply growth, and the inventory can reserve two items for the same slot. Follow the reader that makes the decision before editing a table.

[Record layouts](#records-and-table-addresses) | [Growth](#growth-and-creation) | [Attacks](#row-attacks-and-elements) | [Stock and items](#inventory-and-item-effects) | [Battle](#battle-calculations-and-targeting) | [Promotion](#promotion-and-recruitment) | [Time](#calendar-and-clocks) | [Flags](#flags-sites-and-chaos-frame) | [Scripts](#story-event-interpreter) | [Saves](#save-and-suspend) | [Open Unknowns](#open-unknowns)

## System architecture and file map

Paths start at the repository root. Header names are relative to `include/game/`. Some structures are local to the named C file. For standalone callers identified by offset, search the indicated directory for the eight hexadecimal digits.

| Source | Responsibility | Records and headers |
| :--- | :--- | :--- |
| `src/engine/class_table_queries.c` | Select class fields, coefficients, resistances and raw row attacks | `CharacterClassRecord` in `character_record.h`, `class_field_lookups.h` |
| `src/engine/class_defaults_and_row_attacks.c` | Body, leader, icon, defaults and row fallback | `character_record.h`, `class_field_lookups.h` |
| `src/engine/item_and_equipment_queries.c` | Item gates, gear categories, bonuses, growth bits and flags | `ItemRecord` and `EquipmentRecord` in `equipment_data.h` |
| `src/engine/attack_resolution_and_character_growth.c` | Resolve attacks, select class history, initialize and level characters | `AttackRecord` in `equipment_data.h`, `CharacterRecord` in `character_record.h` |
| `src/engine/inventory_and_roster.c` | Preview and apply items, count assigned stock, manage names and roster order | `InventoryEntry` in `character_equipment_preview.h`, `scenario_item_views.h`, `army_records.h` |
| `src/lib/loader_0023a3a0/battle_scenario_squad_setup.c` | Build scenario members and side one's squad | `class_entry.h`, `character_template.h`, `battle_clash.h` |
| `src/engine/army_progress_and_movement.c` | Write progress summary and reduce five movement inputs | `character_record.h`, `army_records.h` |
| `src/engine/army_and_map_accessors.c` | Read army fields and manipulate squad, site, map and script state | `SquadRecord` in `army_records.h`, `MapLocation` in `stage_map_command_data.h` |
| `src/engine/calendar_and_play_time.c` | Convert dates, step stage time, initialize state and read elapsed time | Local `Date420`, `Clock420` in `clock420.h` |
| `src/engine/event_flags_and_army_rules.c` | Chaos frame, dated events, event bits, equivalent classes, cleanup | `class_comparison.h`, `army_records.h`, local `DatedEntry` |
| `src/engine/story_event_interpreter.c` | Execute instructions and choose group or world map programs | `story_event.h`, `cutscene_panel_timestamp.h`, local `EventFrame` |
| `src/engine/story_event_dispatch_and_army_actions.c` | Manage context, requests, roster changes, stock, map fields and date shifts | `story_event_entry.h`, `army_org_inventory_menu.h`, local `EventContext` |
| `src/engine/save_roster_and_probe_bits.c` | Convert live names and transfer roster and probe data | `CharacterRecord56`, `resource_probe_bits.h`, `clock420.h` |
| `src/engine/mission_suspend_payload.c` | Repack map units and stage state in both directions | `MapUnit` in `map_unit.h`, local `SuspendPayload` and `SuspendUnitRecord` |

## Records and table addresses

Addresses starting with 0x80 below are runtime addresses. To locate a field, use `base + stride * index + offset`. Trace the table's loader or data owner before patching a ROM. A resource key, a runtime pointer and a file offset serve different purposes.

`u8` and `u16` retain the low bits. `s8` and `s16` reinterpret them as signed. Integer division and *trunc* drop fractions toward zero. *floor* and *ceil* round down and up. Bounds are inclusive. Each `R` in a random expression means a fresh draw from the game's random routine unless the expression says to reuse it.

| Runtime base | Stride | Table and indexing rule |
| :--- | :--- | :--- |
| 0x80187C14 | 0x48 | `g_class_records`, indexed by class byte. `ClassEntry` at 0x80187C40 starts at +0x2C of the same row. |
| 0x8018AA7C | 0x10 | `g_attack_table`, attack byte, name pointer +0, category +4, element +5 |
| 0x8018C40C | 0x20 | `g_equipment_table`, equipment ID narrowed to 16 bits |
| 0x8018E6CC | 0x0C | `ITEM_TABLE`, item ID narrowed to 16 bits |
| 0x80193BC0 | 0x38 | `g_player_character_records`, player rows 0-99 |
| 0x80195560 | 0x34 | `g_scenario_character_records`, scenario rows 0-99 in the save loop |
| 0x80190F80, 0x801953F0 | 0x16C per pool | Player and scenario `BattleSoldierPool`. Member IDs 100-219 address slots 0-119. |
| 0x80193AC0, 0x80196B00 | 4 | Item and equipment stock, 40 and 278 rows respectively |
| 0x801971F0 | 0x19 | `g_squad_records`, player indices 0-29, scenario indices 30-49 |
| 0x801969B8 | 0x0B | `g_legion_records`, ten rows with five squad IDs apiece |

### Character and class offsets

The left and right columns describe different records. Character stat fields are halfwords. In each class stat pair the first offset is a base halfword and the second a growth byte.

| Character offset | Live value | Class offset | Class data |
| :--- | :--- | :--- | :--- |
| 0x00-10 | 17 name bytes | 0x00, 04, 05, 06 | Name pointer, unit size, body code, leadership |
| 0x11, 12 | Primary P, secondary Q | 0x08, 0A | Max HP base and growth |
| 0x13, 14 | Level, gender | 0x0C, 0E | Strength (STR) |
| 0x16, 18 | Max HP, current HP | 0x10, 12 | Vitality (VIT) |
| 0x1A, 1B | Element, alignment | 0x14, 16 | Intelligence (INT) |
| 0x1C, 1E | STR, VIT | 0x18, 1A | Mentality (MEN) |
| 0x20, 22 | INT, MEN | 0x1C, 1E | Agility (AGI) |
| 0x24, 26 | AGI, dexterity (DEX) | 0x20, 22 | DEX |
| 0x28 | Luck | 0x23, 24 | Base luck, base alignment |
| 0x2A, 2C, 2E, 30 | Four stored equipment halfwords | 0x25-2B | Physical, air, fire, earth, water, virtue, bane resistance |
| 0x32, 33 | Fatigue, status (leader 0x02, petrified 0x04) | 0x2C, 2E, 30, 32, 34 | Movement byte, then four default equipment halfwords |
| 0x34, 35 | Player roster number, XP | 0x36, 37-3C | Slot lock byte, then front, middle and rear ID/count pairs |
| 0x36, 37 | Player promotion fields | 0x3D-40 | Physical attack, magic attack, physical defense, magic defense coefficients |
|  |  | 0x41-44 | First history ID and cutoff, second history ID and cutoff |
|  |  | 0x45-47 | Related class ID, element, item capacity |

`character_get_player_hp` and `character_get_scenario_hp` in `src/engine/army_and_map_accessors.c` read +0x18 at their respective strides. The scenario row ends after status. Treating it as a player row would read the next name as promotion data.

### Which class supplies a value?

In `src/engine/class_table_queries.c`, getters such as `class_get_unit_size`, `class_get_strength_growth` and `class_get_movement_type` use this selection. The default equipment getters in `src/engine/class_defaults_and_row_attacks.c` do the same.

`P = u8(primary)`, `Q = u8(secondary)`, `K = P if classes[P].related_class_id == Q else Q`.

- Zero participates in the comparison. Choosing Q when creating a new character is a separate operation.
- `class_get_icon_index` uses six-byte rows at 0x8018ECE4. It selects P only when the relationship matches and P's first icon byte has 0x80 set. Otherwise it selects Q. Return the chosen byte masked with 0x3F.
- `character_get_slot_equipment` in `src/engine/attack_resolution_and_character_growth.c` takes slot 0-3. A nonzero stored ID wins. Zero invokes the corresponding default getter on P,Q. A bad slot can index beyond the four callbacks.
- `func_000d16d0` in `src/ui/dma_00087200/army_org_member_rename_and_equipment.c` uses menu slots 1-4. It checks for equipment and tests `class_get_equipment_slot_lock_mask` with `1 << (slot - 1)`. Bits 0x01, 02, 04, 08 block the four slots. A rank-zero replacement fails independently.

## Growth and creation

### One earned level

`character_apply_level_up` in `src/engine/attack_resolution_and_character_growth.c` takes growth from **Q directly**. Reading `class_get_strength_growth` with the original P,Q can therefore predict a different value.

~~~text
if level >= 99, return without changing anything
level += 1
for X in max HP, STR, VIT, INT, MEN, AGI, DEX, in that order
    roll = 1 if Q == 1 else (R % 2) + (R % 2)
    gain[X] = classes[Q].growth[X] + roll
luckGain = 0
for each slot 0-3
    id = stored ID if nonzero, otherwise default from K
    if id != 0, add the decoded contributions below
for each of the seven stats X
    X = min(999, X + gain[X])
luck = clamp(luck + luckGain, 0, 100)
~~~

Class 1 skips all 14 random calls. Current HP, XP, alignment and fatigue stay unchanged here. Only equipment supplies luck growth.

`src/engine/item_and_equipment_queries.c` decodes two bits at a time. Each pair contributes 0-3 per effective slot, with up to 12 from four slots.

| Gear offset | 0xC0 shifted by 6 | 0x30 shifted by 4 | 0x0C shifted by 2 | 0x03 |
| :--- | :--- | :--- | :--- | :--- |
| 0x18 | Max HP **and STR** | `func_00045800`, unused by this level routine | INT | AGI |
| 0x19 | DEX | VIT | MEN | Luck |

For example, 0xB4 at +0x18 decodes to 2, 3, 1, 0. The routine calls `equipment_get_hp_growth_bonus` for both max HP and STR, so this item adds 2 to each, 1 to INT and 0 to AGI. The 3 never enters these gains.

### Generated stats and names

`class_resolve_history_at_level` and the inline history choice in `character_init_stats_to_level` in `src/engine/attack_resolution_and_character_growth.c` check K's first cutoff, then its second. Use the first history ID whose cutoff is not 0xFF and exceeds `u8(L)`. If neither qualifies, use K. There is no recursive lookup.

1. Save P,Q. Take the seven base stats from the history class at L = 1. Body code 3 gives gender 0, code 4 gives `R & 1`, and other codes copy through.
2. Take element and alignment from K. Element 0xFF becomes `1 + R % 4`. Set level to 1.
3. For L from 1 while `L < u8(target)`, put that step's history ID into both class fields and apply one level. Cutoff 5 includes the step from 4 to 5. Stored gear persists, while empty slots use that step's defaults.
4. Fill current HP, restore P,Q and overwrite luck with K's base luck. Final level is `clamp(u8(target),1,99)`. A requested 0 gives 1. A requested -1 narrows to 255 and reaches 99.

`character_assign_name` in `src/engine/inventory_and_roster.c` draws random names for P below 0x51 or in 0x72-0x74. Other IDs use `g_unique_character_names[P]`. Gender indexes three resource keys. Each draw skips `R % 256` terminated strings. Modes 0 and 1 check occupied player or scenario rows 1-99 respectively, excluding the destination. At most 32 draws occur, with the last retained even on a collision. The live field holds 17 bytes. For a save round trip the terminator must fit in the first 16.

### Building the opposing squad

`character_build_from_class` in `src/lib/loader_0023a3a0/battle_scenario_squad_setup.c` sets P to the input and Q to its related class, substituting P if the related ID is zero. It writes all four defaults into the actual slots. Each nonzero override replaces **every** slot of the same equipment category, in argument order. The second can supersede the first. It initializes stats with those slots, assigns a scenario name, then evaluates gender again from the final class pair.

`battle_load_clash_overlays` in `src/engine/boot_scene_getters_and_transitions.c` selects the template route for clash flag 0x08 or a nonzero session halfword at 0x80197B60. Only if both tests fail does flag 0x40 select the single-member route.

`battle_build_side_one_squad_from_template` returns early if side one already uses squad 30. Resource key 0x021AE74C leads to an inner archive key. Read archive request 0, then take 0x23 bytes at `0x23 * index`. The index is `(D_80193670 << 8) + D_80193671` unless `D_80197B60` is nonzero, when it becomes `D_80197B60 & 0x7FFF`.

| Group | Class | Signed level delta | Two equipment IDs, high byte first | Position bytes |
| :--- | :--- | :--- | :--- | :--- |
| Main | 0x00 | 0x01 | 0x02-03, 0x04-05 | 0x06 |
| Second | 0x07 | 0x08 | 0x09-0A, 0x0B-0C | 0x0D-0F |
| Third | 0x10 | 0x11 | 0x12-13, 0x14-15 | 0x16-18 |

- Base level is the highest player level among side zero's five member IDs 1-99, capped at 99, or zero if none. A character requests `base + s8(delta)` before byte narrowing.
- Clear 0x141C bytes of scenario characters, the soldier pool and squad 30. Set both soldier counts to 120. Build class 1 in scenario row 0 at base level and copy its max HP to the pool.
- Class 1 takes the first soldier slot with status bit 0 clear, fills HP, writes status 1 and returns slot + 100. Other classes use a free scenario row starting at 1. The soldier route ignores overrides and level delta.
- The main member always emits. Its character status is set to 2, squad flags to 0x81 and squad +0x0C to `D_80193672`. Each nonzero position of a nonzero optional class creates a fresh member. Stored positions are input minus one.
- Use a character leader and at most five members. Bytes 0x19-0x22 of the template are unused by this builder. A sixth member overlaps the first position and its position overwrites +0x0C. The allocator assumes space. Descriptor flag 0x08 also sets `D_801936A8` to 0x44 and runs story dispatch with mask 8 between reload and free.

The separate `func_0023B048` uses the old side-one squad index as the class, scans inactive squads from 49 down to 30 and writes member slot 1. It uses level `D_801936AC` and position 4. With `D_801936E0 != 0` and `D_801936A7 == 63` it adds 15 and uses position 7. Exhausting the squad scan leaves index 29.

## Row attacks and elements

In `src/engine/class_defaults_and_row_attacks.c`, `class_get_row_attack_id` and `class_get_row_attack_count` interpret the row byte as 0 front, 1 middle and everything else rear. Each reads its own K field and retries that field once on Q if it was 0xFF. The second value can still be 0xFF.

The standalone getters in `src/engine/class_table_queries.c` read raw bytes. `class_get_middle_row_attack_id` always uses Q, as does `class_get_middle_row_attack_name` in the defaults file. Front and rear IDs and all three raw counts use K. With related classes and middle attack IDs 0x20 on P and 0x21 on Q, the generic lookup gives 0x20 and the standalone lookup gives 0x21.

### Equipment and attack data

`src/engine/item_and_equipment_queries.c` exposes the following fields. Gear category, attack category and item category have separate meanings.

| Gear offset | Interpretation |
| :--- | :--- |
| 0x00, 04, 05, 06, 08 | Name pointer, category, element, rank, price halfword |
| 0x0A-0F | STR, INT, AGI, DEX, VIT, MEN in **storage order**. Getters return signed bytes. |
| 0x10, 11-17 | Signed luck, then seven signed resistance bonuses in class resistance order |
| 0x18, 19 | Packed growth fields above |
| 0x1A, 1B, 1C | Flags including 0x80 for the class change purchase check, inflict mask, protection mask |

- For equipment 132 (0x84), `equipment_get_strength_bonus` and its five stat counterparts return `s8(u8(floor(player[1].stat / 20)))`. At 999 that is 49. Luck and resistance retain the ordinary table path.
- `equipment_get_element` replaces 0x10 with player row 1's element regardless of bearer. This fixed index is independent of protagonist lookup.
- `equipment_find_weapon` accepts categories 1-13 and 24. `equipment_find_spellbook` accepts 23. Each returns the first qualifying ID in slot order or zero. ID zero still has its category examined.

### Resolution order

In `src/engine/attack_resolution_and_character_growth.c`, `attack_get_effective_element` returns the attack element directly except for 0xFF and 0x0F. For those, category 3 searches the supplied slots only for a spellbook. Other categories search only for a weapon. A miss yields zero.

`attack_resolve_effective_category` returns a category and optionally writes an attack ID. The following order matters.

1. Initialize output to the input byte. Stored categories 0, 1, 2 and 5 return immediately.
2. Fill empty slots from K. Replace each 0xF3 with `0xF3 + supplied element ID`. Try a spellbook first, then a weapon. Let e be the matched equipment element or zero.
3. For 0x2D-0x30, a miss, e = 0 or e >= 8 substitutes the generic front attack and returns its stored category immediately.
4. For e = 7 return category 3. Gear 0xF9-0xFC maps to attacks 0x63-0x66 respectively. Other gear leaves the ID unchanged.
5. Otherwise 0x2D-0x30 use rows 0-3 of the eight-byte table at 0x8018B46C, column e, category 3. IDs 0x33-0x36 become 0x37, 0x57, 0x59, 0x5F respectively, category 3. ID 0x91 uses row 4, column e, category 4, without the earlier range guard. Other inputs keep their ID and stored category.

Check `func_0022EF50` in `src/battle/loader_0022a280/battle_turn_resolution.c` too. Secondary class 0xA4 takes its row from the byte at 0x801CE8F8 modulo 3. For categories 3-5, attacks 0x31 and 0x32 set kind 3 and score 0x39, 0x41, 0x49, 0x51 and 0x5D against a rear-first target with amount flags 0x02, preferring the earliest maximum and defaulting to 0x39. Attack 0x91 maps weapon elements 1-6 to 0x93-0x98 and all others to 0x92 with kind 4.

## Inventory and item effects

### What counts as equipped?

In `src/engine/inventory_and_roster.c`, `inventory_find_item_index` and `inventory_find_equipment_index` compare the low 16 bits of the requested ID to +0 of each row. They return the first match regardless of quantity, or 0x1FF on failure. Zero can match an empty row. The bytes at +2 and +3 hold assigned and total copies respectively.

`inventory_recount_equipped` clears both assigned columns, preserves totals and rebuilds reservations in two passes.

1. For squads 0-29 with flag 0x01, count every nonzero ID in their ten item slots.
2. For player rows 1-99 with nonzero P, check each of the four slots. Count the nonzero stored equipment ID **and** the nonzero class default returned by the callbacks at 0x80186FD4.

A stored A over default B reserves one of each, even though growth uses only A. Storing B explicitly over default B reserves two copies of B. Recount and deletion can use a failed lookup directly as an index. Give every referenced ID a stock row before these operations. The assigned byte can wrap.

The other stock paths in `src/engine/story_event_dispatch_and_army_actions.c` differ.

| Operation | Result |
| :--- | :--- |
| `inventory_get_available_item_count`, `inventory_get_available_equipment_count` | Total minus assigned, possibly negative. Return zero on an out-of-range lookup. The item ID argument is a byte here. |
| `inventory_add_equipment`, existing ID | Store `u8(total + amount)` first, then replace values >= 100 with 99. Thus 98 + 3 gives 99, while 98 + 160 gives 2. |
| `inventory_add_equipment`, new ID | Write the first empty row with `u8(amount)` and no 99 cap. No space means no insert. Every nonzero ID path recounts, including a failed insert. |
| `func_000488cc` | Looks up an equipment index below 278, then reads the **item** total at that index. Indices 40-277 exceed the normal item span. |

In `src/engine/story_event_interpreter.c`, `inventory_lookup_equipment_slot_u16` takes an ID. `inventory_get_equipment_total_count_at_index` and `inventory_set_equipment_total_count_at_index` take a slot. The indexed item and equipment writers narrow their final argument directly, with no stack cap, bounds check or recount.

### Item admission and use

The item getters in `src/engine/item_and_equipment_queries.c` return whole bytes. `ItemRecord` also has a name pointer at +0 and a price halfword at +6.

| Offset | Getter | Test in a caller |
| :--- | :--- | :--- |
| 0x04 | `item_get_category` | `army_org_build_filtered_inventory_list` sends categories 3 and 4 to the higher item filters. Filter 6 takes the rest. |
| 0x05 | `item_get_squad_pack_exclusion` | `army_org_build_squad_pack_item_list` requires zero plus a nonzero ID and total. |
| 0x08 | `item_get_target_mode` | The army UI treats 1 as single. Scenario code tests bit 0 for a preview and exactly 2 for a group application. |
| 0x09 | `item_get_use_flags` | Army use requires 0x01. Equal total and assigned counts also block use. |

The filters and `army_org_update_squad_item_capacity` live in `src/ui/dma_00087200/army_org_lists_and_squad_properties.c`. The capacity sum spans nine formation cells in `army_org.h`, skips 0xFF and uses class pair (1,1) for zero or a soldier ID. Other members contribute `class_get_item_capacity` on P,Q. The routine copies nonzero items forward, then decrements assigned stock and clears nonzero slots from the computed capacity through 9. The stored capacity has no explicit ten-slot clamp.

`army_org_update_item_use_menu` in `src/ui/dma_00087200/army_org_menu_input_and_inventory.c` and `scenario_update_item_use_menu` in `src/overlays/scenario/loader_001a9290/scenario_item_use_and_map_rewards.c` handle the surrounding selection, stock and application. In `src/engine/inventory_and_roster.c`, `func_00041098` takes apply mode, saved value v, item ID and target index. Mode zero previews. A nonzero mode applies. The effect routine itself consumes no stock.

| Item ID | Preview | Application |
| :--- | :--- | :--- |
| 0x01, 02, 03 | 100, 300, 150 respectively | Heal characters with nonzero HP by v up to max HP. Soldiers use the nominal amount and segment limit below. |
| 0x04, 05 | 20, 50 | For indices below 100, `fatigue = max(0, fatigue - v)` |
| 0x06 | 0 | Clear petrification with `status & 0xFB` on a character or soldier |
| 0x07 | Max HP | `hp = min(maxHP, hp + v)` even from zero, then clear 0x04 |
| 0x09 | Discard one random draw and return 1 | Attempt one level, including the ordinary level cap |
| 0x0A | `5 + R % 6` | Increase max HP alone |
| 0x0B-0x10 | `2 + R % 3` | STR, VIT, INT, MEN, AGI, DEX respectively |
| 0x11, 12 | `1 + R % 3`, `-3 + R % 3` | Raise or lower alignment |
| 0x13 | `-1 + R % 3` | Adjust luck |

For 0x0A-0x13 apply `clamp(old + s16(v), 0, limit)`. The limit is 999 for halfword stats and 100 for alignment and luck. Use character indices for 0x07 and 0x09-0x13. IDs 1-5 and 7 return the nominal preview even on apply. The other listed applications return zero. Unexpected negative healing has no lower clamp.

IDs 0x08 and 0x14 have no effect case here. The army UI handles 0x14 for a squad by adding `1 + R % 5` to `ArmyOrgSquad.field_1F` up to 100. The victory update in `battle_set_result_phase` in `src/battle/loader_00213b10/battle_phases_menu_and_recruitment.c` uses +5 and a ceiling of 99 on the saved squad's +0x0C byte.

For sales, `army_org_update_inventory_sale_menu` in the same UI file uses `price >> 2` for either table. When the counter is divisible by 3 it sells ten copies if at least 11 remain, otherwise one. Add the proceeds with a 9,999,999 Goth ceiling.

### Soldier healing

Each pool contains total and reserve bytes at +0 and +1, maximum HP M at +2, 120 HP halfwords at +4 and 120 status bytes at +0xF4. The biased HP views in `army_get_player_soldier_hp` and `army_get_scenario_soldier_hp` use member IDs directly. ID 99 addresses M in those views.

For ordinary HP and M >= 3, the item loop in `func_00041098` is equivalent to the following calculation. Compare `battle_count_soldiers_from_hp` and `battle_get_soldier_group_hp_capacity` in `src/overlays/descriptor_10/battle_roster_setup.c`.

~~~text
step = floor(M / 3)
segments = min(3, ceil(max(s16(hp), 0) / step))
limit = M if segments == 3 else segments * step
hp = min(limit, hp + nominal item amount)
~~~

With M = 101, HP 33 cannot rise, 34 can reach 66, and 67 can reach 101. Healing keeps the number of surviving segments. The loop subtracts `step` until the remainder is nonpositive, so M below 3 can stall a positive-HP heal.

### Roster numbers and removal

In `src/engine/inventory_and_roster.c`, `squad_find_unused_number` chooses the first unused number 1-30 among active squads or 31 on exhaustion. `character_find_unused_roster_number` similarly uses occupied player rows 1-99 and their +0x34 bytes, returning 100 on exhaustion. These are distinct from array indices.

`character_add_to_roster_order` scans from slot 0 and defaults to slot 0 if exhausted. Its class read precedes the check for member > 100. `func_00042050` sets a squad's order to one above the largest order below 30 among other active player squads, starting from zero.

`character_delete_record` with roster 0 decrements assigned stock for stored gear and defaults. Rank-zero defaults also lose a total copy. A default row whose total reaches zero loses its ID. The routine compacts order slots 1-99 and fills the tail with 0xFF. A nonzero roster skips those player operations. Both paths clear only P, Q and status.

## Battle calculations and targeting

`battle_roster_init_actor_from_army_member` in `src/overlays/descriptor_10/battle_roster_setup.c` copies character data to a separate 0xF8-byte `BattleRosterRecord` in `battle_roster_types.h`. Battle flag numbers here are **bit positions** in the word at +0x40. Bit 8 distinguishes side one, bit 9 identifies the leader search, and +0xF6 is the member index. Character status uses a different byte.

`battle_roster_setup_actor_at_formation_position` takes the row count after `battle_formation_row_to_rank`. `battle_actor_apply_class_33_peer_attack_bonus` sets the limit to the base count narrowed to a byte plus one for a different peer of secondary class 33 with bits 0 and 1 clear. Repeating this assignment does not stack the bonus.

### Attack and defense power

In `src/battle/loader_0022a280/battle_power_and_hit_chance.c`, let B(X) sum signed bonuses over nonzero slots. W is the selected weapon's STR bonus or zero. N sums STR over slots failing `equipment_is_weapon`, including testing ID zero. PA, MA, PD, MD are class bytes +0x3D through +0x40. Use the attacker for attack and the defender for defense.

Compute each factor in floating point, multiply in the order shown and truncate only the returned power. `F(m) = (100 + m) / 100`.

| Function | Power before truncation |
| :--- | :--- |
| `battle_compute_physical_attack_power` | `((PA + W) / 6) * ((STR + N + 50) / 50) * ((DEX + B(DEX) + 100) / 100) * F(physical)` |
| `battle_compute_dexterity_attack_power` | `((PA + B(DEX)) / 6) * ((DEX + 50) / 50) * ((VIT + B(VIT) + 100) / 100) * F(physical)` |
| `battle_compute_magic_attack_power` | `((MA + B(INT)) / 6) * ((INT + 50) / 50) * ((MEN + B(MEN) + 100) / 100) * F(magic)` |
| `battle_compute_physical_defense_power` | `(PD / 20) * ((VIT + B(VIT) + 25) / 25) * ((STR + B(STR) + 100) / 100) * F(defense)` |
| `battle_compute_magic_defense_power` | `(MD / 20) * ((MEN + B(MEN) + 25) / 25) * ((INT + B(INT) + 100) / 100) * F(defense)` |

**Preview differences.** In `src/ui/dma_00087200/army_org_equipment_stat_previews.c`, `army_org_calc_preview_dexterity_attack_power`, `army_org_calc_preview_physical_attack_power` and `army_org_calc_preview_magic_attack_power` use 20 as the attack divisor and narrow the subtotal to a halfword before the row multiplier. The first adds a DEX adjustment to VIT. Both `army_org_calc_preview_physical_defense` and `army_org_calc_preview_magic_defense` finish with `(classes[Q].physical_resistance + preview resistance bonus + 50) / 75`, including the magic defense preview.

### Terrain, affinity and leadership

`battle_compute_physical_attack_modifier` and `battle_compute_target_defense_modifier` live in `src/battle/loader_0022a280/battle_roster_rules_and_modifiers.c`. `battle_compute_magic_attack_modifier` is in `src/battle/loader_0022a280/battle_power_and_hit_chance.c`. Defense returns zero for a null attacker.

~~~text
physical = terrain + affinity + row + inflictBonus + leader - fatiguePenalty
magic    = terrain + affinity + gearAffinity + row + inflictBonus + leader - fatiguePenalty
defense  = terrain + sideBonus + affinity + protectBonus + leader - fatiguePenalty
~~~

- `mode = 15` if terrain byte 0x801976D9 has bit 0x80, otherwise use the byte. Terrain is `g_battle_terrain_movement_modifiers[u32(movement - 1) % 7][mode % 27]`. The target gets another 3 in mode 15 or 19 before modulus if its side source has flag 0x08.
- Row uses `g_battle_attack_row_modifiers` indexed by the current attack's stored category and converted formation rank. Magic also uses `D_801F6A44[weapon element][normalized element]`.
- Normalize effective elements 1-6 unchanged, 9 and 13 to 1, 10 and 14 to 2, 11 to 3, 12 to 4, others to zero. Usually affinity is `g_battle_element_affinity_table[normalized][unit.element]`.
- For 5 use `(alignment - 50) * factor`, for 6 use `(50 - alignment) * factor`. Magic and elemental resistance use 0.1. Physical uses `D_801F6D90` and `D_801F6D98` respectively. Defense uses `D_801F6DD8` and `D_801F6DE0`.
- Against Q in 56-68 or 164, add 5 once if the attacker has Q = 20 or any of the four inflict bytes has bit 0x01. Defense reverses the roles and checks protection bytes. These lookups include zero IDs.
- Fatigue below 70 costs 0, 70-79 costs 5, 80-89 costs 18, and 90 or higher costs 40. The same tiers affect accuracy and evasion.

`battle_compute_leader_class_bonus` finds the first same-side bit 9 leader. Missing leader, leader bit 0 or recipient bit 1 gives zero. The grid includes switch fallthrough. Class IDs are hexadecimal, bonuses decimal. Unlisted pairs give zero.

| Leader Q | Q 45-4C | Q 4E-50 | Q 38-44 | Q 31, 34, 35, 37 |
| :--- | :--- | :--- | :--- | :--- |
| 09 | 10 | 10 | 10 | 10 |
| 18, 5A | 15 | 10 | 10 | 10 |
| 0A | 0 | 10 | 10 | 10 |
| 19, 7B | 0 | 15 | 10 | 10 |
| 0E | 0 | 0 | 10 | 10 |
| 1D | 0 | 0 | 15 | 10 |
| 2B, 36 | 0 | 0 | 0 | 10 |
| 74 | 0 | 0 | 0 | 15 |

### Accuracy, evasion and damage

In `src/battle/loader_0022a280/battle_power_and_hit_chance.c`, `battle_compute_accuracy_power` and `battle_compute_evasion_power` feed `battle_compute_hit_chance` on the approach path. Each uses its own unit's stats. Other callers can supply a different numerator.

~~~text
accuracy = trunc((DEX + B(DEX) + 50) * ((AGI + B(AGI) + 100) / 55.0)
                 * F(leader - fatiguePenalty))
evasion  = trunc((AGI + B(AGI) + 50) * ((DEX + B(DEX) + 100) / 50.0)
                 * F(terrain + leader - fatiguePenalty))
L(unit)  = unit.luck + B(luck)
if target flags & 0x0E or target Q == 1, return 100
chance = trunc((float(accuracy) / evasion) * (100 + L(actor) - L(target)))
chance = clamp(chance + (10 if side zero attacks else 0), 0, 100)
if event flag 0xB2, return 100 for side zero or 0 for side one
return chance
~~~

The denominator has no zero guard. Evasion itself has no ceiling here. `battle_actor_resolve_approach_attack` in `src/battle/loader_0022a280/battle_turn_resolution.c` combines three draws as `((R1 << 18) & 0x0C000000) OR (R2 << 15) OR R3`. A remainder modulo 100 equal to the threshold misses.

In `src/battle/loader_0022a280/battle_attack_amount.c`, `battle_resolve_single_attack_amount` uses DEX power for kinds 4 and 5, magic for 3, physical otherwise. Only kind 3 uses magic defense. `battle_compute_attack_amount` then proceeds in this order.

1. Read the effect from `g_battle_action_table[action_id]` at +4 for primary or +8 for secondary. Effect 7 multiplies float power by 1.5, effect 8 by 1.6.
2. Sum the target class and equipment resistance for the effective element. Zero uses physical alone. Listed nonzero elements use the normalized air, fire, earth, water, virtue or bane channel and **add target affinity**. Unlisted codes give zero resistance. Clamp to 0-100, then force zero for flags & 0x01.
3. Draw a sample limited to -10 through 10 using `battle_roll_bounded_gaussian` in `src/overlays/descriptor_10/battle_lookup_tables_and_utilities.c`. Set `variation = (sample + 100) / 100.0`. Flags & 0x02 replaces this with 1 after the draw.
4. Compute `amount = trunc((power - defense + L(actor) - L(target)) * (100 - resistance) / 100 * variation)` in floating point.
5. Apply the effect replacement below, then clamp to 1-9999. With event flag 0xB2, side zero returns `min(9999, 4 * amount)` and side one returns zero.

| Effect | Replacement after step 4 |
| :--- | :--- |
| 2, 3, 4 | `trunc(amount / 2)`, `u16(trunc(actor.hp / 20))`, `trunc(target.hp / 2)` respectively |
| 5, 6 | `trunc(power / 6.0)` or the supplied fixed amount |
| 9, 10 | `trunc(actor.hp / 2)` or `trunc(amount * 0.8)` |

`battle_actor_roll_luck_advantage` in `src/battle/loader_0022a280/battle_action_targets_and_effects.c` uses raw luck. Set `c = trunc((source.luck - target.luck) / 2) + 5`. A nonpositive c fails without drawing. Otherwise success requires `R % 100 < c`. The approach path doubles a critical amount **after** the cap. For class 1 it makes a separate hit roll for each of up to three present children, then truncates physical power times the float at `0x801F68D0 + 4 * successes` before the amount routine.

### Protection and target selection

`battle_compute_unblocked_weapon_inflict_mask` in `src/battle/loader_0022a280/battle_action_targets_and_effects.c` returns the selected weapon's inflict byte with protected bits cleared, or zero without a weapon. OR protection over nonzero target slots and add the class masks below. `battle_class_has_status_immunity` in `src/overlays/descriptor_10/battle_lookup_tables_and_utilities.c` checks either class ID minus one.

| Immunity selector | Class table bit | Added protection bit | Effect blocked by `battle_effect_passes_protection_check` |
| :--- | :--- | :--- | :--- |
| 4 | 0x02 | 0x02 | 4 |
| 8 | 0x04 | 0x04 | 8 |
| 2 | 0x08 | 0x08 | 3 |
| 16 | 0x01 | 0x20 | 10 |

`battle_actor_get_targeting_tactic` in `src/overlays/descriptor_10/battle_roster_setup.c` reads scene +0x1C0 for side zero and squad +0x17 for side one. Follow the selection path in `src/battle/loader_0022a280/battle_roster_rules_and_modifiers.c`.

- `battle_collect_column_target_candidates` keeps the first eligible actor per column, excluding absent entries and bits 0 or 12. It tries the source column before neighbors on each row, randomizes simultaneous neighbors and checks a far column only if an outer lane yielded nobody. Front-first starts at 2 or 6, rear-first and kind 1 at 0 or 8, for side zero or one respectively.
- `battle_select_candidate_by_targeting_mode` uses 0 for `R % count`, 1 for highest current HP, 2 for first bit 9 or random, 3 for largest single attack amount with flags zero. Modes 1 and 3 keep the first maximum. Scoring in 3 can consume variation draws.
- `battle_select_priority_threat_target_index` gives tactic 2 its bit 9 preference, then falls back to threat. Tactics 0, 1 and 3 go straight to `battle_select_highest_threat_candidate`. Score is `(physical + magic + dexterity power) * (action_limit - actions_used) + 1` using null targets. Nonzero mode zeros a bit 1 candidate's score. Modes 8, 10 and 4 additionally zero scores for bits 3, 4 and 2 respectively. Ties can switch on a random low bit.
- `battle_select_target_by_recoverable_hp_ratio` maximizes `trunc(100 * heal / (hp + heal))` using the allowed gain from 999. It scans all 20 slots for same-side actors, including self, excluding absent actors, bits 0 and 12 and Q = 0x2D-0x30. A random low bit of 1 replaces the incumbent on a tie. No candidate gives -1.

## Promotion and recruitment

### XP and alignment after battle

Trace the reward callers of `class_get_unit_size` in `src/engine/class_table_queries.c` and `character_apply_level_up` in `src/engine/attack_resolution_and_character_growth.c`. In `src/lib/`, the XP calculation at 0x002190AC uses `battle_side_zero_squad_has_item` from `src/overlays/descriptor_10/battle_roster_setup.c` for item 29 (0x1D).

- Side-zero squad index >= 30 or zero recipients gives zero. Count all side-zero actors with bits 0 and 1 clear among 20 slots. To earn XP individually a recipient must also have Q other than 1 and level below 99.
- Start with the recorded levels at scene +0x608E, count at +0x608D, size 1 each. Append zero-HP side-one actors without bit 12, using their levels and class sizes. The two temporary arrays have eight entries each.
- Special means clash flag 0x08 or nonzero session halfword 0x80197B60. The reward phase skips awarding XP when special and the result code is nonzero.

~~~text
boost = 2 if the squad has item 29 else 1
sum = 0.0
for each opponent
    weight = max(opponentLevel - earnerLevel + 8, 1)
    award = weight * weight / float(recipients)
    if size == 0, multiply award by 0.8
    if size == 2, multiply award by 1.5
    sum += award
component = clamp(ceil(sum * boost), 1, 100) if any opponents else 0
xp = component + (0 if special else boost)
if xp != 0, xp = clamp(xp, 1, 100)
~~~

One equal-level, size 1 opponent divided among four recipients yields 16 plus the ordinary base of 1, or 34 total with the item. The later level phase checks present side-zero actors with bit 0 clear, Q other than 1 and XP >= 100. It zeros XP, writes back, calls the level routine once and synchronizes the actor. Surplus XP does not carry.

Two alignment paths in `src/battle/loader_0022a280/battle_roster_rules_and_modifiers.c` skip special encounters as defined above and side-zero squad indices >= 30.

- `battle_compute_alignment_delta` skips missing actors, a side-one earner, P = 0x51-0x53 on the earner and Q = 1 on either actor. Form earner minus opponent for alignment and level. For alignment take the first of 11 signed pairs in `D_801F69D0` with difference >= threshold. For level take the first of 11 in `D_801F69E8` with difference <= threshold. Substitute the paired value, retaining an unmatched difference. Add both results and `D_801F6A00[tactic]`. Clamp the step to -5 through 5, clamp old alignment plus step to 0-100, then return new minus old.
- `battle_adjust_side_zero_alignments` takes the integer mean of present side-zero actors with Q other than 1. Bits 0 and 1 still contribute to the mean but exclude recipients. For each recipient take the first of seven `D_801F6A04` pairs with `mean - alignment >= threshold`. Add that adjustment and clamp to 0-100. A miss leaves alignment unchanged.

### Menu class changes

Start with `army_org_build_class_change_list` and `army_org_can_change_class` in `src/ui/dma_00087200/army_org_class_change_and_selection_rules.c`. A class missing from the menu and a visible disabled class fail at different points.

1. `army_org_get_class_change_family` and `army_org_get_class_category_mask` in `src/ui/dma_00087200/army_org_lists_and_squad_properties.c` read the low nibble of byte 0 and all of byte 1 from two-byte rows at 0x801EF2CC. These are family and mask. IDs >= 0x51 return zero for both.
2. Family zero gets a disabled self entry. Otherwise scan `g_class_change_table` through its 0xFFFF terminator. Include the same family, also 0x26 and 0x2B for family 1, or 0x26 for family 2. Require `g_unlocked_class_flags[id / 8] & D_801EF370[id % 8]`. The current class, a selection outside families 1, 2, 5 or a failed member test sets the entry's 0x80 bit.
3. Use current Q unless `D_801EF3B8[P]` is nonzero and P's related ID equals Q, in which case substitute that mapped class. `army_org_class_change_masks_compatible` in `src/ui/dma_00087200/army_org_formation_and_class_checks.c` accepts current mask 1 or 2 with a nonzero mask intersection and either equal IDs or nonzero current family. Mask 8 requires both families 5. Other masks fail.
4. At `requirements + 8 * destination`, bytes 0-5 are minimum raw STR, VIT, INT, MEN, AGI, DEX. Bytes 6 and 7 are inclusive alignment minimum and maximum. Each 0xFF skips that test. No level, gear bonus or luck enters those comparisons.
5. For a different destination, `func_000bec90` checks each nonzero new default against all stored IDs and all current defaults. Otherwise the ID needs a stock row. If assigned >= total, `army_org_is_class_change_purchase_blocked` tests the bit exposed by `equipment_get_class_change_purchase_block_flag` at gear +0x1A. Set blocks the change. Clear marks a purchase.
6. When purchases are needed, a non-null state with halfword 3 at +4 blocks them. Goth must cover `army_org_calc_class_change_equipment_cost`. It charges each nonzero new default independently when there is no free copy and no match among stored IDs or effective fallback IDs. A matching stored and effective pair is counted just once.
7. Destinations 0x22 and 0x23 additionally require event flag 3 and **player** +0x36 equal to 99.

For a full set, `army_org_get_class_equipment_set_price` in `src/ui/dma_00087200/army_org_class_change_and_selection_rules.c` sums prices for all nonzero defaults. `army_org_get_class_equipment_set_purchase_limit` limits sets to the minimum of 99, every `99 - total` and `floor(Goth / set price)`. It assumes valid stock rows and a positive price.

A separate check, `func_000c3900` in `src/ui/dma_00087200/army_org_formation_and_class_checks.c`, requires an occupied row and checks body code against gender except for destination 0x26. It rejects a current class >= 0x2A if its mapped or related value is zero or >= 0x2A. It repeats the stat, alignment and 0x22/0x23 gates. For destinations 2-0x50 each nonzero default must have a stock row with positive total.

`battle_find_triggered_class_change` in `src/battle/loader_0022a280/battle_action_targets_and_effects.c` uses another route. It rejects clash 0x08, nonzero session flags or nonzero `D_801936E0`. Five entries at `D_801F6A78` test Q, kind and minimum STR and VIT. On side zero, each nonzero destination default needs a lookup below 0x117. The lookup itself scans 0x116 slots and returns 0x1FF on a miss. Unless already among Q's defaults or the actor's gear, it also needs a free copy. A stock failure returns zero immediately.

### Soldiers becoming characters

The following steps are in `src/battle/loader_00213b10/battle_phases_menu_and_recruitment.c`. Keep the two player extension bytes separate.

1. On victory, `battle_set_result_phase` requires a present side-zero commander with bits 0 and 1 clear, clash bits 0x08 and 0x40 clear, session flags zero and a squad other than the first in any found legion. Sum surviving soldier segments of side-zero Q = 1 actors with bits 0 and 1 clear. Add twice that sum to +0x37, doubled again for squad item 24 (0x18). The byte addition has no saturation.
2. Phase 7 rejects clash 0x08 or nonzero session flags. A leader with zero HP or bit 1 also fails when both class IDs lie in 0x51-0x53. Phase 8 calls `battle_can_promote_soldier_to_character`. It requires a present leader without bit 0 and +0x37 >= 100. It writes 99 **before** testing later gates.
3. Clash bits 0x08 or 0x40, nonzero session flags, 94 or more occupied player rows 1-99, or `D_801936A7 == 0x27` together with side-one squad 0x1F block promotion. Toggle the leader's gender low bit if squad item 25 (0x19) is present. Zero selects Fighter (2), otherwise Amazon (4). Every nonzero default needs a lookup below 0x117 and total > assigned.
4. `battle_promote_soldier_to_character` takes the first side-zero Q = 1 actor without bits 0, 1 or 12. It fills a free player row starting at 1, sets both classes, assigns a roster number, initializes at **player row 0's level**, names the character and updates order.
5. The replacement takes the old position. Both actors get mask 0x800. Remove one soldier segment, replace the squad member, clear old pool HP and status, credit remaining segments to reserve and mark the old member 0xFF. The leader's +0x37 becomes zero. Add 20 to +0x36 as a byte, then cap values >= 100 at 99.

### Persuasion

In the same file, resource 0x31D32C starts with offsets to two tables. The first uses two-byte rows keyed by secondary class. `battle_get_class_persuasion_values` reads four-byte rows keyed by primary class from the second. Both searches stop on a matching key or 0xFF and still read the value bytes of that row.

- `battle_actor_can_trigger_persuasion` requires clash flag 0x40, a present opposing actor with bits 0-3 clear and `floor(hp * 100 / maxHP) <= row[2]`.
- `battle_roll_persuasion_outcome` immediately returns 0 for nonzero `D_801936E0`. Otherwise it uses the first side-one actor with bits 0-3 clear, returning 3 if none. The roll does not repeat the clash or HP trigger checks.
- `func_00214750` compares the two-byte table values for leader and target. In order, no leader class gives 0, leader value 99 gives 60, equal values give 80, a difference of one gives 60 and other pairs give 30.
- Add `abs(row[1] - float(hp) / maxHP) * D_801E6658` to that base, storing the adjustment and sum as floats. Here HP is a **fraction**. If `R % 100` is below the sum return 0. Otherwise draw again and return 2 if below row[3], else 1.
- Result 1 selects state 11. Result 2 writes 1 to scene +0x6074 and selects phase 3. Result 3 selects phase 2.
- Result 0 leads to `battle_recruit_side_one_member`, which takes the first side-one actor without repeating the status filter, clears an extended player row, copies 0x34 scenario bytes and assigns number and order. A full player search returns row 0. Stored slots matching Q's defaults are cleared. Each nonzero actor item always increments assigned on an existing row. Total rises only when below 99. A new row starts with both counts at 1.

## Army movement and progress

A `SquadRecord` holds number and flags at +0 and +1, five member IDs at +2, five positions at +7, unity at +0x0C, ten items at +0x0D, tactic at +0x17 and cached movement at +0x18. `squad_set_member_index` and `squad_set_flags` in `src/engine/army_and_map_accessors.c` replace a byte without repairing adjacent fields or stock.

- `army_org_check_formation_action` and `army_org_validate_member_move` in `src/ui/dma_00087200/army_org_formation_and_class_checks.c` check formation space. Size 2 costs two places and has neighbor checks. Other occupied sizes cost one. A resulting cost >= 6 fails. The leadership checks distinguish nonzero for squad command from 2 for the legion check.
- `army_resolve_squad_movement_type` in `src/engine/army_progress_and_movement.c` scans the seven bytes of `D_80186FBC` in priority order. Return the first present anywhere in the five input bytes, including zero, or 7 on a miss.
- `stage_squad_get_movement_type` in `src/overlays/descriptor_07/map_unit_lifecycle.c` supplies 0 for an empty slot, 2 for a soldier and Q's movement otherwise. Squad **number** >= 0x1F selects scenario rows. Number 0x1F forces 7 outside stage 8. Number 0x20 forces 7 on stages 0x27, 0x2D-0x2F and 0x3C. `stage_legion_get_movement_type` repeats the reduction over five squads, substituting zero for 0xFF.
- `army_clear_scenario_records` in `src/engine/event_flags_and_army_rules.c` clears scenario rows 1-98, all 120 soldier HP halfwords, squads 30-49 and legions flagged 0x80. It leaves rows 0 and 99 and soldier statuses intact.

`army_write_progress_summary` in `src/engine/army_progress_and_movement.c` counts consecutive true event flags starting at 1 and ending by 4. Flags 1, 2 and 4 alone give 2. Destination +0 gets that count, +1 and +2 get `D_801936AB` and `D_801936AA`, +3 stays untouched, +4 gets four play-time bytes and +8 gets 17 name bytes.

`character_find_protagonist_index` in `src/engine/inventory_and_roster.c` returns the first player row 0-99 with P in 0x51-0x53, else 0xFF. The summary writer forces live name byte 16 to zero before copying and assumes the search succeeds.

## Calendar and clocks

### Calendar arithmetic

`src/engine/calendar_and_play_time.c` uses a halfword year and one-based month and day bytes. `calendar_is_leap_year` sets `y = u16(year + (1748 if era else 0))`. Leap is true for multiples of 400 or multiples of 4 that are not multiples of 100.

`calendar_gregorian_to_game_date` uses era 0 and subtracts 1748 from the year. `calendar_game_to_gregorian_date` uses era 1 and adds 1748. Year stores narrow to 16 bits. Both preserve a zero-based day index in a signed halfword.

~~~text
Gregorian length(i) = D_80187010[i] + (leap and i == 1)
game length(i)      = D_80187000[i] + (leap and i == 2)
remaining = day - 1 + sum(source lengths for indices 0 through month - 2)
i = 0
while remaining >= destination length(i)
    remaining -= destination length(i)
    i += 1
month = i + 1
day = remaining + 1
~~~

- `calendar_increment_day` freezes exactly at year 999, month 15, day 25. Otherwise increment the day. Beyond `D_80186FFF[month]` plus one for leap month 3, reset day to 1 and advance month. Month >= 16 becomes 1. If increasing year gives exactly 999, restore the prior year. A rollover from 998 therefore returns to 998, month 1, day 1.
- `calendar_decrement_day` borrows on day zero, wrapping month 0 to 15 and decrementing the unsigned year without a lower guard. Add a leap day when borrowing from month 4 to month 3. Both day routines return zero.
- `calendar_shift_days_with_story_events` in `src/engine/story_event_dispatch_and_army_actions.c` runs entry (0x43, 3) once before any nonnegative shift, then again after each day advanced. A shift of zero runs it once. Negative shifts step backward without the entry. Ordinary stage midnight calls the day increment alone.

### Initialization and time sources

`calendar_init_default_state` starts game date 251/4/1 at 06:00:00 and chaos frame 50. It clears 0x3A bytes at 0x80193678, sets the separate date there to 249/1/1, sets `D_801936AC` to 2 and fills 0x2D6 timestamp bytes with 0xFF. `calendar_init_state_with_flag_0x19` also sets event flag 0x19 and ends at 07:00:00. Both reset play time and clear 0x80196A36, leaving the tick byte at 0x80196A35 without an explicit reset.

| Operation in `src/engine/calendar_and_play_time.c` | Rule |
| :--- | :--- |
| `calendar_increment_clock_second` | Carry on equality with 60 seconds and 60 minutes. Mode 1 wraps 24 hours to zero and returns 1. Other modes back 0xFFFE hours down to 0xFFFD. All other returns are zero. |
| `calendar_step_stage_clock` | Increment the tick byte. At or above `D_80196A34`, clear it and add a second in mode 1. Advance the date on carry. A threshold of zero steps every call. |
| `calendar_read_play_time` | `s = floor(OS ticks / 46875000)`. Use `floor(s / 3600)`, `floor(s / 60) % 60`, `s % 60`. From 100 hours onward return 99:59:59. |
| `func_00042b2c` | Restore `u64(3600 * hours + 60 * minutes + seconds) * 46875000` ticks without the display cap. |

The stage caller at 0x00105A6C in `src/overlays/descriptor_07/` chooses two steps with threshold 4 when the predicate at 0x801DD244 succeeds, otherwise twenty with threshold 1. Multiply steps by `D_800E9C13 + 1`, then halve with integer division if `D_801F105A[0]` is nonzero. With steady positive threshold r and initial ticks t below r, N steps advance `floor((t + N) / r)` seconds.

An hour change clears stage flag 26 and calls `stage_tick_battle_attack_option_timers` in `src/overlays/descriptor_07/stage_unit_and_site_services.c`. For each of six counters, it decrements a nonzero value and sets the corresponding bit in `D_801939CC` if the resulting counter is zero, clearing it otherwise. A day change increments `D_801F105A[0x12]` with a 99 ceiling. At the final stage 0x36 check, hours 3, 9, 15 or 21 set flags 25 and 26 together if both were clear.

`stage_update_day_night_class_forms` in the same file changes occupied player rows 1-99. Mode 1, or an automatic check during hours 6-17, changes 0x60 to 0x5F and 0x2B to 0x2C. Mode 0 or an automatic check outside that range reverses both. Mode 3 changes 0x60 to 0x5F and 0x2C to 0x2B. The 0x5F/0x60 pair writes both IDs, the other pair only Q. The function refreshes movement for a found squad and legion.

## Flags, sites and chaos frame

### Identify the store first

| Store | Reader and writer | Encoding |
| :--- | :--- | :--- |
| `g_event_flags` at 0x80193686 | `event_flag_test` and `event_flag_set` in `src/engine/event_flags_and_army_rules.c` | Byte `flag / 8`, mask `1 << (flag % 8)`. Exactly 1 sets, any other value clears. Reading a negative signed flag inverts the bit at its magnitude. |
| `D_80197168` | `func_0005c110` and `func_0005c090` in `src/engine/stage_flags_and_command_blocks.c` | Same index layout, any nonzero write sets. `stage_flag_read_indexed` and `stage_flag_write_indexed` adapt this store to indexed calls. |
| `D_80190F10` | `story_event_read_masked_rom_word` in `src/engine/story_event_interpreter.c` | Cache four bytes from `D_0275DD2C` when `D_8018F2F4` is zero. Return the cached word AND the low byte of the supplied mask. |

Use nonnegative in-range indices for writes. Avoid -32768 on the signed event read because its magnitude cannot fit in a signed halfword. Event flag 0x19 is byte 3, mask 0x02. When it is set, reads of 25 and -25 yield 1 and 0. Stage flag 25 is independent.

`src/engine/army_and_map_accessors.c` addresses site flags as a halfword at `0x801951B0 + 0x24 * site + 0x1C`. `stage_site_get_flag_0x02` and `stage_site_get_flag_0x04` return 0 or the actual mask. `stage_site_has_neither_control_flag` tests `(flags & 6) == 0`. `stage_site_set_flag_0x02` and `stage_site_set_flag_0x04` OR their respective bits. For exclusive ownership call `stage_site_clear_control_flags` first, which ANDs with 0xFFF9. These writes use argument three as the site index.

`stage_site_get_owner_faction` in `src/overlays/descriptor_07/stage_unit_and_site_services.c` prefers 0x02 when both are set. It selects side 1 and the faction at `0x801E7E13 + 12 * stage`. Stage flag 0x11 overrides that faction to 1 if event flag 0x6B is set, otherwise 4. Bit 0x04 alone selects side 2 and the next faction byte. Neither gives side 0 and faction -1.

For world map number n, use `i = u8(n) - 1` in `src/engine/story_event_dispatch_and_army_actions.c`. Supply one-based numbers. Each writer clears the destination field and ORs the shifted input **without** masking it down to the field width.

| Function | Base | Byte index | Shift | Valid value |
| :--- | :--- | :--- | :--- | :--- |
| `world_map_set_node_kind` | 0x80196A86 | i / 4 | `2 * (i & 3)` | 0-3 |
| `world_map_set_path_flag`, `world_map_test_path_flag` | 0x80196A81 | i / 8 | `i & 7` | 0-1 |
| `world_map_set_node_marker` | 0x80196A93 | i / 8 | `i & 7` | 0-1 |

### Chaos frame writers and rewards

`chaos_frame_adjust` in `src/engine/event_flags_and_army_rules.c` widens the current byte, adds a signed byte and clamps to 0-100. In `src/overlays/descriptor_14/cutscene_script_vm.c`, `func_00284288` handles cutscene command 0xB6 by passing signed byte 7 only when `D_8018F1A4 == 0`. Command 0xBE returns `min(2, floor(frame / 34))`. The three bands are 0-33, 34-67 and 68-100. The story interpreter can write the low byte directly without this clamp.

`func_0012FBB8` in `src/overlays/descriptor_07/stage_unit_and_site_services.c` reads raw rate at `0x801951CE + 0x24 * site`. Rate 0xFF or squad index >= 30 returns zero without changing chaos frame. Otherwise average alignment over member IDs **1-98** in the squad's five slots, truncating the division and using 50 if empty.

`score = u16(abs(average - (raw & 0x7F)) + (random draw % 8) + (40 if raw & 0x80 else 0))`

| Score | 0-5 | 6-15 | 16-30 | 31-50 | 51-80 | 81-110 | 111-140 | 141+ |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| Frame delta | +2 | +1 | 0 | -1 | -2 | -3 | -4 | -5 |

Clamp the new byte to 0-100. The return value is `score >= 31`. `stage_site_penalize_chaos_frame` separately subtracts 2 and clamps unless the rate is 0xFF.

`func_001390F0` in `src/overlays/descriptor_07/stage_map_events_and_outcomes.c` uses `stage_site_sum_liberated_base` and `stage_site_calc_bonus_soldiers` from `src/overlays/descriptor_07/stage_site_records_and_unit_pursuit.c`. Both include only sites with bit 0x02.

- For frame c and summed base S, award the halfword at `0x801E7E1A + 12 * stage` plus `floor(abs(c - 50) * S / (25 if c < 50 else 50))` for nonnegative inputs. Distance below 50 has twice the weight of the same distance above it.
- For each site set p to 50 for rate 0xFF, otherwise `rate & 0x7F`. Compute `f = float(base * (p / 100.0f))` then `trunc(f * 0.01)`. Replace a zero contribution with 1. Return the low byte of the sum.
- Outside stage 0x36 add the Goth award up to 9,999,999. For a soldier total at most 200, credit `min(bonus, 200 - total)` to both total and reserve. This 200 limit and the 120 HP slots measure different things.

## Story event interpreter

### Loading, stepping and resuming

`src/engine/story_event_dispatch_and_army_actions.c` holds `EventContext` at 0x80197B00. The script directory key is 0x3A5668. Each directory entry is a resource key. Inside a program, 16-bit offsets count **bytes from the program base**. The instruction cursor counts **two-byte instructions**.

| Context offset | State |
| :--- | :--- |
| +0x00-03 | Group row, step, pending byte, phase |
| +0x04, 06, 08 | Cursor, active directory index, signed context value |
| +0x0C, 10, 14 | Active mask, saved mask, result, each 32 bits |
| +0x18, 1C | Primary and secondary program address views |
| +0x20-5F, 60, 62 | 64 data bytes, session halfword, final halfword also accessed by byte |

1. `story_event_reload_programs` clears the scene halfword at 0x8018F1A0, frees the old programs and normalizes +8 to 1 or -1. With nonzero `D_801936A8` and no pending request it resets context, preserves +8, +0x60 and the data block, and sets +6 from that selector. Pending skips this reset. With a zero selector it resets even if pending and restores only +8 and data. Primary uses directory[+6], secondary uses index 65 for nonzero selector or 70 otherwise.
2. `func_0004813C` stores the signed 16-bit request mask in both mask fields and zeros phase and cursor. A nonzero +6 selects group mode and the lowest set bit among 1, 2, 4, 8, 0x10, 0x20 for rows 0-5. `story_event_start_group_at_step` instead starts phase 1 with explicit row and step.
3. `func_00047a94` in `src/engine/story_event_interpreter.c` runs secondary in phase 0, then restores the saved mask and runs primary in phase 1. Group entries end at 0xFFFF. Clear the completed group's signed mask from 0x8018F2F8 and select the next lowest active bit. At completion a saved mask containing 0x08 sets scene 0x8000, request 0xFFFE and returns 8. Otherwise return zero and set request 0xFFFE only if scene is zero.
4. In that loop a program return of 0 clears cursor and advances step. Return 1 yields the context result if `D_801936A8` is nonzero, otherwise it frees, reloads and resumes with mask 1. Return 2 reselects the script without advancing the cursor.
5. With +6 zero, `story_event_run_world_map_entry` resets cursor and indexes by `WORLD_MAP_SELECTOR & 0x7F`. Exact mask 1 uses primary, 0x40 secondary, 0x80 secondary followed by clearing `D_801936A8` and returning directly. Other masks return zero. For 1 and 0x40 a nonzero result triggers reload and mask 1 dispatch before returning the original result.
6. `story_event_resume_dispatch` clears 0x200 translation bytes at 0x80196F60, clears pending and advances the cursor once if pending was set. Phases 0 and 1 reenter group or map dispatch. Phase 2 loads a single indexed entry. `story_event_run_entry_with_saved_context` saves and restores the whole context around a phase 2 call, returning +0x14. Other global writes survive. `story_event_free_programs` releases and nulls both program addresses.

### Reading script instructions

`story_event_run_program` in `src/engine/story_event_interpreter.c` uses eight local unsigned words w0-w7 and one 32-entry halfword stack shared by return cursors and data. Initialize words before use and balance the stack within a run. Only depth starts at zero. Fetch interprets the cursor as signed 16 bits.

Opcode and selector columns below use hexadecimal. Let a be the unsigned operand byte, `d = opcode & 7`, `j = a & 7`, `k = a >> 3` and `join(w) = (a << 8) + u8(w)`. A short taken branch goes to `u16(cursor + 1 + s8(a))`. Ordinary fallthrough advances one.

| Opcode | Operation |
| :--- | :--- |
| 01-04 | 01 short jump. 02 adds `join(w0) + 1` to cursor. 03 first pushes the current cursor then performs 02. 04 pops a cursor and advances one. |
| 05, 06 | Push wj or pop into wj on the same stack. |
| 10 | Request scene w0 with code 0x8002, mark pending and return 1. See scene masks below. |
| 11, 2F | If `join(w0) == 1`, 11 sets step 0xFF and returns 0. Otherwise clear scene and result, map the low byte to a request and return 1. Direct 2F returns 0 without the step write. |
| 12 | Clear event flags starting at `u8(w0)` and stopping **before** `w0 >> 8`. Set `D_801936A8` to a and return 2. |
| 13 | Map a, store the request at 0x8018F1A2, mark pending, clear result and return 1 for a nonzero code. The fallback 0xFFFE is nonzero. |
| 15, 16, 17 | Ordered date insertion, roster action, or shift days by `s16(join(w0))`. |
| 18, 19, 1A | Write a to 0x801939D7. Store a and `u8(w0)` at 0x80196AEA and EB. Store w0 and a as halfwords at 0x80196A9C and 9E, respectively. |
| 1B | Write the address of context +0x20 to 0x80193A8C, append a at byte index w7 and increment w7. Keep the write within 64 bytes. |
| 1C, 1D | Set or clear bit `u8(join(w1) - 1)` in `D_8023E5FF`. |
| 1E, 1F | 1E writes a at the index matching `u8(w0)` in the 0xFF-terminated ID list at 0x8023DF18, using destination 0x8023E5D0. 1F writes a to 0x8023DF0C. |
| 20, 21, 22 | Initialize first legion, write `D_80196AE9` and clear all ten legions if a is zero, or promote matching characters. |
| 28 | `func_000493d4` uses `u8(w5)` to search resource 0x01A8E7AE. Miss zeros w6,w7. On match i it advances boundary j to the sentinel or first `i < offsets[j] - offsets[0]`, then stores `u16(j - 1)` and `u16(i - offsets[j])`. |
| 29 | Copy `WORLD_MAP_SELECTOR & 0x3F` to `D_801936AA`, substituting the second byte from 19 when the first matches. |
| 2D, 2E | Branch short if the unsigned balance at 0x80196A6C is below w0. Separately, 2E subtracts `s16(join(w0))` from Goth with unsigned 32-bit wrap. |
| 60-67 | Read into wd. For a < 8 copy `u8(wj)`. For 8-15 use the reader at 0x8018F1B4 with w7 and `s16(wj)`. For 0x10-0xE4 use table 0x8018F1B0 entry k with `s16(wj), 0`. |
| 68-6F, 88-8F | Load wd with a, or replace just its high byte using `join(wd)`. |
| 70-77 | Write wd. For a < 8 execution loops forever. For 8-15 call 0x8018F224 with w7, `s16(wj)` and wd. For 0x10-0xE3 use table 0x8018F220 entry k with `s16(wj), 0, wd`. |
| 78-7F, 80-87 | Below 0xE5 read or write via entry k of 0x8018F290 or 0x8018F2C0 with `s16(wj), 0` and wd for writes. High reads FD, FE, FF give stage hours, minutes, seconds. Other high reads leave wd unchanged. High writes do nothing. |
| 90-97, 98-9F | Apply operation k with wj, or operation `a >> 5` with `a & 31`. Codes 0-6 mean AND, OR, add, subtract, multiply, integer divide, remainder. Store as u16. No zero-divisor guard. |

High nibbles A, B, C, D, E, F test equality, inequality, greater, less, greater or equal, less or equal respectively. Low nibbles 1, 2, 3, 6, 7, B compare `w[(opcode & 12) >> 2]` to `w[opcode & 3]`. C-F compare `w[opcode & 3]` with zero. Ordered comparisons are signed 16-bit. A true test takes the short branch. Unhandled opcodes advance one instruction.

### Special selectors and scenes

For 60-67 reads and 70-77 writes, special handling starts at **E5 for reads and E4 for writes**. Byte writes discard the high byte. A loop in the table means the write never returns.

| Selector | Read | Write |
| :--- | :--- | :--- |
| E4 | Ordinary callback | Byte 0x80197B62 |
| E5, E6 | Byte 0x8022A999, halfword 0x80197B60 | Same locations |
| E7, E8, E9 | Bytes 0x8018F481, 0x801936A8, 0x801936A7 | Same locations |
| EA | Random low 16 bits | Loop |
| EB, EC, ED | Byte 0x8023DF10, halfword 0x801936B0, byte 0x801936AE | Same locations |
| EE-F0 | Year, month, day at 0x80193678 | Same locations |
| F1-F3, F4-F6 | Date fields at 0x80196A72 and game date at 0x80196A30 | Loop |
| F7, F8 | Unchanged, or byte 0x801976E8 plus 1 | Loop |
| F9, FA | Map selector 0x80196A9A, context halfword +8 | Same locations |
| FB, FC | Clash flags and terrain byte at 0x801976D8 and D9 | FB writable, FC loops |
| FD, FE, FF | Side-one squad, side-zero squad, chaos frame at 0x801936A9 | Same bytes, no clamp |

For opcode 0x10 the signed group mask at `0x8018F2F8 + 2 * row` seeds the result. Mask 0x10 sets scene bit 0x4000. In that group, trailers other than 2 and 7 add result bit 0x800, and operand bit 0x80 adds result bit 0x400. All groups OR the result with word `a & 3` from 0x8018F304. Operand bit 0x40 clears scene bit 0x4000 last.

`story_event_read_scene_trailer_code` in `src/engine/story_event_dispatch_and_army_actions.c` uses directory 0x019A8804. It returns the low byte of the final complete decoded word if its high byte is 0xFF, otherwise zero. `story_event_map_scene_request` in the interpreter uses the following hexadecimal mapping.

~~~text
01,02,03 -> 8002,8003,8005         0B,0C,0D -> 0002,0003,0005
04 -> 8007, 0E -> 0007            both set D_801939D1 to 1
12,13 -> 0013,0011                14,15 -> 8007 and set D_801939D1 to 2,0
16 -> 8016 with D_8018FAE0 = 1    1B -> 8016 with D_8018FAE0 = 3
17,18,19 -> 8016 with D_8018FAE0 = 0 and D_8018FBDC = 0,1,2
1A -> FFFD                        all other operands -> FFFE
~~~

### Dated entries and army actions

`D_80197810` has 121 six-byte rows. ID at +0 uses 0xFF for free, +1 is untouched by insertion, +2 holds year, +4 month and +5 day. `calendar_record_event_on_current_date` in `src/engine/event_flags_and_army_rules.c` appends to the first free slot, allowing duplicates. A full table drops the request.

Opcode 0x15 instead rejects existing IDs. Compare `600*w0 + 40*w1 + w2` before narrowing month and day. Insert at the first free row or before the first strictly larger key. For a larger key at i, shift `(120 - i) * 6` bytes forward one row, potentially dropping the last entry. Equal keys stay first. A full table with no larger key stays unchanged. In `src/lib/dispatcher_00286bd0/cutscene_panel_scene_and_subject_grid.c`, `cutscene_panel_timestamp_is_after` uses **30** per month and 600 per year. `cutscene_panel_calculate_subject_age` adds one to the signed year difference when the source's month times 30 plus day is at most the current equivalent.

`class_ids_are_equivalent` in `src/engine/event_flags_and_army_rules.c` accepts equal byte IDs or two members of the same group. The groups are {0x51, 0x52, 0x53}, {0x54, 0x55}, {0x56, 0x57}, {0x5F, 0x60} and {0x63, 0x64}. Both removal and promotion use this rule.

The following actions live in `src/engine/story_event_dispatch_and_army_actions.c`. The roster request also reaches standalone loaders in `src/lib/`.

- **0x16** calls `army_remove_class_or_queue_roster_request` with mode `a >> 7`, kind `a & 0x3F`, value w0 and option `(a >> 6) & 1`. Exact operands 5-8 instead set mode and kind zero, option 1 and, for `j = a - 5`, value `0x1AE + j + 4 * ((D_801936A6 >> (2*j)) & 3)`.
- Mode 1 removes every player row 0-99 whose P is equivalent to the value's low byte. `army_remove_character_from_squads` clears deployment 0x04. Nonleaders lose member and position. Slot 0 clears active 0x01 and, if 0x02 is set, remembers the squad for a six-legion scan. A legion head match deactivates it. Other matches shift left and fill with 0xFF. The remembered index starts at zero, so a missed squad search can still affect legion entries for squad zero. `character_delete_record` then handles the player row.
- Other modes queue kind 1 for input kind 0, 4 for 2, otherwise 3 at 0x8018F320. The next byte holds option and the next halfword holds value. The consumer at 0x0024A1E0 in `src/lib/` handles kind 4 as squad transfer and the others as template requests. It recounts, clears the request, then selects 0x8006 for 30 squads satisfying `(flags & 0x81) == 1` or at least 95 occupied player rows 1-99. These checks occur after processing.
- The player template path at 0x00249A14 selects the **first** matching default slot per override category. Its constructor at 0x00249290 requests `u8(D_801936AC + s8(delta) + 1)` for a character, clears overrides equal to defaults and adds distinct gear to stock. For class 1 it fills the first zero HP slot. With `r = u8(200 - total)`, add 3 to total if r >= 3. Otherwise set total to 200 and reserve to `u8(reserve + r - 3)`.
- **0x20** invokes `legion_init_first_event_record`. The first legion gets number, flags and formation 1, squads [0, 0xFF, 0xFF, 0xFF, 0xFF] and +0x0A equal to 10. The loop repeatedly tests squad 0 for member 1. Its movement source is squad 0 on success and squad 30 on exhaustion.
- **0x22** invokes `character_promote_matching_class` for rows 1-99 with P equivalent to a. `class_blocks_event_promotion` excludes current Q in 0x24, 0x25, 0x2D-0x30. Set Q to `u8(w0)` and P to `w0 >> 8`. There is no occupied-row guard or menu stat test. Matching zero can include empty rows. Level, XP and stats stay unchanged.
- `character_replace_default_equipment` runs **after** the class stores. It releases and clears explicit slots. The biased base 0x80187BCC is one row before the standard class table, so it compares defaults of **new P minus one** and **new P**. Equal pairs do nothing. A changed pair releases one old assignment, allocates a new row on a miss, adds one total below 99 and increments assigned unconditionally. This assumes valid old IDs and room on a miss. No recount follows here.

## Save and suspend

`src/engine/save_roster_and_probe_bits.c` processes all 100 rows, including endpoints omitted by some gameplay loops. Live lengths describe memory occupied by the rows. The descriptors determine packed length.

| Roster | Live length | Descriptor | Encode | Decode |
| :--- | :--- | :--- | :--- | :--- |
| Player | 0x15E0 | `D_80187444` | `save_encode_player_roster` | `func_00042dc4` |
| Scenario | 0x1450 | `D_80187618` | `func_00043000` | `save_decode_scenario_roster` |

- `save_init_options_and_encode_player_roster` runs the default clock initialization and copies options before encoding. Each encoder backs up 16 bytes per name, converts names in place, encodes once and restores those 16 bytes. Each decoder expands names through one reused 16-byte buffer. Only the scenario decoder preclears the roster.
- In `src/engine/text_measurement_glyph_cache_and_draw.c`, `func_00050918` reads through a zero terminator and emits 0xFF. Keep the input terminator in the first **16** bytes for saving. `func_000509f4` turns values below 0x30 into tokens such as `{T01}` for zero, stopping if length is already 8 or more. Other bytes subtract 0x10, substituting a period for an opening brace or values >= 0x7F, with a precheck at length 13. It appends zero.
- `legion_adjust_field_0a_for_save` in `src/engine/inventory_and_roster.c` subtracts 5 for mode 0 and adds 5 for mode 1 across all ten legion bytes with wrap. Player encoding brackets the pass with modes 0 and 1. Player decoding recounts stock, adds 5 and restores elapsed time.
- `save_reset_probe_bits`, `save_load_probe_bits` and `save_store_probe_bits` affect a one-bit flag and four-bit mode in `ProbeBitsRecord` at +0x0C and the live bytes `D_80187030` and `D_80187031`. Reset clears both representations, load goes to live bytes and store goes to the record. Preserve the other 27 bits.

In `src/engine/mission_suspend_payload.c`, `func_0005b864` captures and `mission_suspend_restore_payload` restores. All offsets below start at the payload pointer. The declared payload ends at 0x23CC exclusive.

| Offset | Saved content |
| :--- | :--- |
| 0x0000, 0x0028 | Twenty header halfwords, then 50 units. Unit i starts at `0x28 + 0xA8*i` and expands to `0x801910F0 + 0xC0*i`. |
| 0x20F8 | Stage byte, five floats, two words, ten floats, ten words, 17 bytes and 16 rows of ten bytes |
| 0x221A, 0x233E | Two halfwords and 16 rows of 18 bytes, then roster bytes, 16 halfwords and three 16-byte columns |
| 0x2394, 0x23A0 | Control bytes skipping the restored flag, then eight halfwords and eight bytes |
| 0x23B8, 0x23BE, 0x23C0 | Remaining control fields, tail byte, then six tail halfwords |

Each saved unit contains 16 words at +0, 21 floats at +0x40, one halfword at +0x94, 16 bytes at +0x96 and two padding bytes. Flags copy intact, including active 0x01, player 0x08, moving 0x00040000 and destination 0x00800000. Location -1 means none. Restore zeros each unit's `runtime_68` and three `runtime_a0` words and the stage's two `runtime_20` words. It sets `D_80186FF0` to -1, `D_801951A8` to 50 and the restored flag to 1.

`stage_init_or_restore_map_units` in `src/overlays/descriptor_07/map_unit_lifecycle.c` can reinitialize a restored unit when squad bit 0x04 is clear and either index < 30 or unit flags contain neither bit of 0x11. Inspect the row after that selection too.

## Modder's cookbook

Keep a known-exact Rev 0 baseline. Apply experiments to a separate modified build. Check changed bytes and layout, then compare the named fields under controlled conditions. The following tests isolate the relevant decisions.

| How to edit | Change and check |
| :--- | :--- |
| Raise STR growth by one for one class | Increase that class's +0x0E byte by one. In `src/engine/attack_resolution_and_character_growth.c` compare `character_apply_level_up` with `character_init_stats_to_level` across a history cutoff. Keep draws and gear fixed and test near 999. |
| Separate gear HP and STR growth | Change only the STR addition in `character_apply_level_up` in `src/engine/attack_resolution_and_character_growth.c`. Using `func_00045800` for bits 4-5 is a new design choice. Test 0xB4 at +0x18 for HP +2 and STR +3 from that slot. |
| Tune gear stat bonuses | Edit the signed return inputs at +0x0A-0x0F. For 0x84 change the relevant divisor in `src/engine/item_and_equipment_queries.c`, for example `equipment_get_strength_bonus`. Vary player row 1 and the bearer independently. |
| Change row spells | Edit ID and count separately. In `src/engine/class_defaults_and_row_attacks.c` compare `class_get_row_attack_id` with `class_get_middle_row_attack_name` for a related pair and 0xFF. Check the 0x91 exception in `func_0022EF50`. |
| Raise a stock limit | In `src/engine/story_event_dispatch_and_army_actions.c` apply the same bound to new and existing rows in `inventory_add_equipment`. Check amounts 99, 100 and 256, a full table and a save round trip. Also audit the separate caps in promotion and recruitment. |
| Increase healing or pack size | Edit `func_00041098` in `src/engine/inventory_and_roster.c` and check both preview callers with M = 101 at HP 33 and 34. For class capacity change +0x47, then run `army_org_update_squad_item_capacity` and verify stock after removing a member. |
| Change damage scaling | Change the initial divisor in `battle_compute_physical_attack_power` in `src/battle/loader_0022a280/battle_power_and_hit_chance.c` or the final scaling in `battle_compute_attack_amount` in `src/battle/loader_0022a280/battle_attack_amount.c`. Test flags 0x02 and 0x03 to isolate resistance, then test a critical. |
| Cap accuracy or evasion | In `src/battle/loader_0022a280/battle_power_and_hit_chance.c` edit `battle_compute_hit_chance` for probability bounds or `battle_compute_evasion_power` for the denominator. Keep evasion positive. Test Q = 1, mask 0x0E and event 0xB2 separately. |
| Rebalance terrain and elements | Follow `battle_compute_physical_attack_modifier` and `battle_compute_target_defense_modifier` in `src/battle/loader_0022a280/battle_roster_rules_and_modifiers.c`. Compare modes 15, 19 and 0x80 with side bit 0x08 on and off. Test elements 5 and 6 at alignment 50 and both extremes, including the resistance path. |
| Change targeting AI | In `src/battle/loader_0022a280/battle_roster_rules_and_modifiers.c` edit `battle_collect_column_target_candidates` for reach or `battle_select_candidate_by_targeting_mode` for preference. Put a high-HP actor, a bit 9 actor and a high-damage target in different lanes. Compare tactics 1-3 and the priority threat route. |
| Change persuasion or graduation | In `src/battle/loader_00213b10/battle_phases_menu_and_recruitment.c` tune `battle_actor_can_trigger_persuasion` separately from `battle_roll_persuasion_outcome`. For soldiers pair the victory increment in `battle_set_result_phase` with the 100 test and 99 retry value in `battle_can_promote_soldier_to_character`. Test full stock and no free copies. |
| Relax a promotion gate | Edit the eight requirement bytes read by `army_org_can_change_class` in `src/ui/dma_00087200/army_org_class_change_and_selection_rules.c`. Check `func_000c3900` too. For opcode 0x22 edit `character_promote_matching_class` in `src/engine/story_event_dispatch_and_army_actions.c` and compare stock before and after a recount. |
| Schedule a daily check | In `src/engine/story_event_interpreter.c`, instruction pairs `68 02 17 00` load w0 = 2 then advance two days. Expect three daily calls. Compare `68 FF 17 FF` for -1 day and no calls. Supply a valid following instruction. |
| Branch at a chaos threshold | In `story_event_run_program` in `src/engine/story_event_interpreter.c`, `60 FF 69 44 E1 01` reads frame into w0, loads 68 into w1, then skips one instruction if w0 >= w1. Check 67 and 68. For cutscene bands edit command 0xBE in `func_00284288` in `src/overlays/descriptor_14/cutscene_script_vm.c`. |
| Persist a map field | Update both directions in `src/engine/mission_suspend_payload.c`. Round-trip slots 0, 29, 30 and 49 with location -1 and a destination. Check omitted runtime fields separately from saved fields. |

## Known quirks

Three useful regression cases connect the systems. A default stored explicitly can count twice in stock but contribute once to a level. Replaying levels can change max HP and STR while final luck still comes straight from K. A scripted class jump can leave stock inconsistent because the old defaults come from the row before the new primary. Compare the character and both stock columns before saving and after loading.

## Open Unknowns

- The intended stat for equipment +0x18 mask 0x30, the higher class slot lock bits, other item use bits and distinct meanings of nonzero pack exclusion values remain unresolved here.
- Class 0x25, the individual status masks and the story meaning of event 0xB2 lack confirmed labels here. The elemental substitution, movement priority, alignment and month length tables need separate evidence for their literal entries.
- The physical and defense alignment factors and persuasion constant `D_801E6658` are external values in these calculations. The code does not establish the sign or size of the persuasion adjustment without that constant.
- The callback tables, group masks, scene result masks and bytes at 0x8019367C and 0x80193681 do not establish a complete mapping from selectors to story meanings. Identify the actual table entry before assigning a script operand.
- The roster descriptor widths and outer save offsets cannot be inferred from live record sizes or the suspend payload layout alone. The meaning of legion +0x0A beyond the documented transfers remains open.
