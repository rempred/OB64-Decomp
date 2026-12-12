#include "game/character_record.h"
#include "game/record_name_selection.h"
#include "game/character_template.h"
#include "common/syncprintf.h"
#include "game/army_records.h"
#include "game/battle_clash.h"
#include "game/ovl03_terrain_height.h"
#include "game/stage_map_site.h"
#include "game/unit_record_lookup.h"
#include "game/boot_command_stream.h"

typedef struct LoaderBytes17 { unsigned char bytes[17]; } LoaderBytes17;

typedef float f32;

typedef struct RuntimeUnit RuntimeUnit;

extern u8 g_func_0019554C_base_level;
extern const char g_func_0019554C_string[];
extern u16 g_func_001957D0_special_slots[];
extern u16 g_func_001957D0_normal_slots[];
extern u16 g_func_001957D0_special_slot_seed;
extern u16 g_func_001957D0_normal_slot_seed;
extern u8 g_func_001957D0_special_slot_state[];
extern u8 g_func_001957D0_normal_slot_state[];
extern const char g_func_001957D0_record_error[];
extern const char g_func_001957D0_slot_error[];
extern unsigned char D_8018F481_check1[];
extern unsigned char D_8018F481_check2[];
extern unsigned char D_8018F481_check3[];
extern unsigned char D_8018F481_check4[];
extern unsigned char D_80187CA1_second[];
extern unsigned char D_801F1035_second[];
extern unsigned char D_800E7AB9[];
extern unsigned char D_800E7AC6[];
extern unsigned char D_80187C42[];
extern unsigned char D_80187C44[];
extern unsigned char D_80187C46[];
extern unsigned char D_80187C48[];
extern unsigned char D_80187C64[];
extern unsigned char D_80187CA1[];
extern unsigned char D_8018A9F2[];
extern unsigned char D_8018F481[];
extern unsigned char D_80190F81[];
extern unsigned char D_80190F82[];
extern unsigned char D_8019367C[];
extern unsigned char D_801936AC[];
extern unsigned char g_item_inventory[];
extern unsigned char D_80193BD1[];
extern unsigned char D_80193BD2[];
extern unsigned char D_80193BD3[];
extern unsigned char D_80193BEA[];
extern unsigned char D_80193BEC[];
extern unsigned char D_80193BEE[];
extern unsigned char D_80193BF0[];
extern unsigned char D_80193C09[];
extern unsigned char D_801953F2[];
extern unsigned char D_80195571[];
extern unsigned char D_80195572[];
extern unsigned char D_80195573[];
extern unsigned char D_8019558A[];
extern unsigned char D_8019558C[];
extern unsigned char D_8019558E[];
extern unsigned char D_80195590[];
extern unsigned char D_80195592[];
extern unsigned char D_80195593[];
extern unsigned char D_801969B9[];
extern unsigned char D_801969BA[];
extern unsigned char D_801969BB[];
extern unsigned char D_801969BC[];
extern unsigned char D_801969BD[];
extern unsigned char D_801969BE[];
extern unsigned char D_801969BF[];
extern unsigned char D_801969C0[];
extern unsigned char D_801969C1[];
extern unsigned char D_801969C2[];
extern unsigned char g_stage_clock_hour[];
extern unsigned char g_stage_clock_minute[];
extern unsigned char D_80196A2F[];
extern unsigned char D_80196AA4[];
extern unsigned char g_equipment_inventory[];
extern unsigned char D_801971F1[];
extern unsigned char D_801971F2[];
extern unsigned char D_801971FC[];
extern unsigned char D_801971FD[];
extern unsigned char D_80197207[];
extern unsigned char g_character_roster_order[];
extern unsigned char D_801E7E16[];
extern unsigned char g_map_unit_ptrs[];
extern unsigned char D_801F0D28[];
extern unsigned char D_801F0D98[];
extern unsigned char D_801F0E0C[];
extern unsigned char D_801F0E0D[];
extern unsigned char D_801F0E18[];
extern unsigned char D_801F0E19[];
extern unsigned char D_801F0E1A[];
extern unsigned char D_801F0E1B[];
extern unsigned char D_801F0E1C[];
extern unsigned char D_801F0E1D[];
extern unsigned char D_801F0E1E[];
extern unsigned char D_801F0E1F[];
extern unsigned char D_801F0E20[];
extern unsigned char D_801F0E21[];
extern unsigned char D_801F0E22[];
extern unsigned char D_801F0EBA[];
extern unsigned char D_801F0EBE[];
extern unsigned char D_801F0EBF[];
extern unsigned char D_801F0EC0[];
extern unsigned char D_801F0EC1[];
extern unsigned char D_801F0EC2[];
extern unsigned char D_801F0EC3[];
extern unsigned char D_801F0EC4[];
extern unsigned char D_801F0EC5[];
extern unsigned char D_801F0EC6[];
extern unsigned char D_801F0EC7[];
extern unsigned char D_801F0EC8[];
extern unsigned char D_801F0EC9[];
extern unsigned char D_801F0ECA[];
extern unsigned char D_801F0ECB[];
extern unsigned char D_801F0ECC[];
extern unsigned char D_801F0ECD[];
extern unsigned char D_801F0ECE[];
extern unsigned char D_801F0ECF[];
extern unsigned char D_801F0FE2[];
extern unsigned char D_801F1004[];
extern unsigned char D_801F1014[];
extern unsigned char D_801F1024[];
extern unsigned char D_801F1035[];
extern unsigned char D_801F1036[];
extern unsigned char D_801F1037[];
extern unsigned char g_map_unit_pool[];
extern unsigned char D_801F2700[];
extern unsigned char D_802172BC[];
extern LoaderBytes17 D_80195560_copy;
extern LoaderBytes17 D_80193BC0_copy;
extern LoaderBytes17 D_802172D0_copy_a;
extern LoaderBytes17 D_802172D0_copy_b;

u8 func_00195410_helper(int value);
int func_0016C454(void);
void func_00023780(void *destination, int size);
unsigned char *func_0002C950(unsigned char *destination, const unsigned char *source);
u8 func_001957D0_finalize(SquadRecord *record);
void *func_80070F30(u32);
void *func_800712C4(void *);
void func_80093380(void *, s32);
u32 func_0014F300(s32);
void func_00130E60(u16, u8);
s32 func_0005c110(s32);
void func_00121DA8(RuntimeUnit *unit);
void func_00128E80(void);
u8 stage_legion_get_movement_type(u8 *);
void map_unit_init_from_squad(s32);
s32 func_00130794(void);
void inventory_add_and_equip_equipment(u16);
void func_801CC480(void *, f32, f32, f32, s32);
void memset_00023780(void *, s32);

/* Store an equipment override in the first matching class equipment slot. */
void func_00195410(u16 equipment_id, CharacterRecord *character)
{
    u8 equipment_category;
    u8 class_id;
    CharacterClassRecord *class_record;

    equipment_category = func_00195410_helper((u16)equipment_id);
    class_id = character->primary_class_id;
    if (g_class_records[class_id].related_class_id != 0) {
        class_record = &g_class_records[character->secondary_class_id];
    } else {
        class_record = &g_class_records[class_id];
    }

    if (class_record->default_equipment_slot_0 != 0) {
        if ((u8)func_00195410_helper(class_record->default_equipment_slot_0) == (u8)equipment_category) {
            character->equipment_slot_0 = equipment_id;
            return;
        }
    }
    if (class_record->default_equipment_slot_1 != 0) {
        if ((u8)func_00195410_helper(class_record->default_equipment_slot_1) == (u8)equipment_category) {
            character->equipment_slot_1 = equipment_id;
            return;
        }
    }
    if (class_record->default_equipment_slot_2 != 0) {
        if ((u8)func_00195410_helper(class_record->default_equipment_slot_2) == (u8)equipment_category) {
            character->equipment_slot_2 = equipment_id;
            return;
        }
    }
    if (class_record->default_equipment_slot_3 != 0) {
        if ((u8)func_00195410_helper(class_record->default_equipment_slot_3) == (u8)equipment_category) {
            character->equipment_slot_3 = equipment_id;
        }
    }
}

/* Initialize one character from a packed scenario member template. */
void func_0019554C(
    int record_index,
    const CharacterTemplate *source,
    int template_member,
    u8 force_scenario_roster,
    int source_index_word)
{
    u8 source_index = (u8)source_index_word;
    u8 class_id;
    u8 secondary_class_id;
    unsigned int bounded_source_index;
    int forced_scenario_roster;
    s16 equipment_word;
    u8 equipment_low_byte;
    s16 equipment_high_shifted;
    CharacterRecord *character;
    CharacterRecord *equipment_target;
    CharacterRecord *finished_character;

    /* Select between the 0x34-byte and 0x38-byte character tables. */
    if ((force_scenario_roster != 0) | (source_index >= 30)) {
        character = &g_scenario_character_records[record_index];
    } else {
        character = &g_player_character_records[record_index].record;
    }

    if (template_member == 0) {
        class_id = source->main_class_id;
    } else if (template_member == 1) {
        class_id = source->second_class_id;
    } else {
        class_id = source->third_class_id;
    }

    character->primary_class_id = class_id;
    secondary_class_id = g_class_records[class_id].related_class_id;
    if (secondary_class_id == 0) {
        secondary_class_id = class_id;
    }
    character->secondary_class_id = secondary_class_id;

    if (template_member == 0) {
        character_init_stats_to_level(character, (u8)(g_func_0019554C_base_level + source->main_level_offset));
    } else if (template_member == 1) {
        character_init_stats_to_level(character, (u8)(g_func_0019554C_base_level + source->second_level_offset));
    } else {
        character_init_stats_to_level(character, (u8)(g_func_0019554C_base_level + source->third_level_offset));
    }

    character->equipment_slot_0 = 0;
    character->equipment_slot_1 = 0;
    character->equipment_slot_2 = 0;
    character->equipment_slot_3 = 0;

    if (template_member == 0) {
        func_00195410(source->main_equipment_02, character);
        equipment_word = ((const u8 *)source)[4];
        equipment_low_byte = ((const u8 *)source)[5];
        equipment_target = character;
    } else if (template_member == 1) {
        func_00195410(source->second_equipment_09, character);
        equipment_word = ((const u8 *)source)[11];
        equipment_low_byte = ((const u8 *)source)[12];
        equipment_target = character;
    } else {
        func_00195410(source->third_equipment_12, character);
        equipment_word = ((const u8 *)source)[20];
        equipment_low_byte = ((const u8 *)source)[21];
        equipment_target = character;
    }
    equipment_high_shifted = equipment_word << 8;
    equipment_word = equipment_low_byte | equipment_high_shifted;
    finished_character = character;
    if (source->third_equipment_14) {
        if (source->main_equipment_04) {
            func_00195410(equipment_word, equipment_target);
        } else {
            func_00195410(equipment_word, equipment_target);
        }
    } else {
        func_00195410(equipment_word, equipment_target);
    }

    finished_character->fatigue = 0;
    if (template_member == 0) {
        finished_character->status_flags = 0x82;
    } else {
        finished_character->status_flags = 0x80;
    }

    forced_scenario_roster = force_scenario_roster != 0;
    bounded_source_index = source_index;
    func_000FC120(forced_scenario_roster | (bounded_source_index >= 30), (u8)record_index);

    if (func_0016C454() != 0) {
        if ((bounded_source_index == 30) & (template_member == 0)) {
            func_00023780(finished_character, 17);
            func_0002C950(finished_character->name, (const u8 *)g_func_0019554C_string);
        }
    }

    if ((force_scenario_roster == 0) & (source_index < 30)) {
        CharacterRecord56 *extended_character = (CharacterRecord56 *)finished_character;

        extended_character->field_34 = record_index;
        extended_character->experience = 0;
        extended_character->field_36 = 0;
        extended_character->field_37 = 0;
    }
}

/* Build the scenario source's member list from its packed character template. */
void func_001957D0(const CharacterTemplate *incoming_source, int source_index)
{
    const CharacterTemplate *source;
    u8 force_scenario_roster_value;
    register u8 source_byte;
    u32 source_record_index;
    u8 second_class_id;
    u8 second_member_position;
    int main_character_index;
    int second_special_index;
    int second_character_index;
    int third_special_index;
    int scan_index;
    int member_index;
    int source_offset;
    u32 masked_source_index;
    int record_offset;
    int character_index_arg;
    int uses_scenario_roster;
    u8 force_scenario_roster;
    u16 *normal_slots_or_source_index;
    u32 field_10_special_slots;
    u8 third_class_id;
    u16 *slot_cursor;
    SquadRecord *source_record;
    /* The packed-field read form retains KMC register allocation in the slot loops. */
    u32 source_work;
    source_byte = (u8)source_index;
    force_scenario_roster_value = source_byte >> 7;
    force_scenario_roster_value ^= 1;
    source_byte = source_byte < 30;
    source_byte ^= 1;
    source_byte = -source_byte;
    force_scenario_roster_value &= source_byte;
    force_scenario_roster = force_scenario_roster_value;
    source_index &= 0x7F;
    masked_source_index = (s8)source_index;
    source_record_index = (u8)masked_source_index;
    source_record = &g_squad_records[source_record_index];
    g_army_squad_order[source_record_index] = masked_source_index;
    {
        if (masked_source_index) {
            source_index++;
        } else {
            source_index++;
        }
        source_record->number = source_index;
    }
    source = incoming_source;
    if (force_scenario_roster != 0) {
        source_record->flags = 0x81;
    } else {
        source_record->flags = 1;
    }
    func_00023780(source_record->members, 5);
    uses_scenario_roster = masked_source_index >= 30;
    uses_scenario_roster |= force_scenario_roster;
    /* Class byte +0x12 marks free rows in either character pool. */
    member_index = 0;
    if (uses_scenario_roster != 0) {
        scan_index = 1;
        record_offset = 52;
main_records_52:
        main_character_index = scan_index;
        if (((u8 *)g_scenario_character_records)[record_offset + 0x12] == 0) {
            goto main_record_done;
        }
        scan_index++;
        record_offset += 52;
        if (scan_index < 100) {
            goto main_records_52;
        }
        main_character_index = -1;
        goto main_record_done;
    } else {
        scan_index = 1;
        record_offset = 56;
main_records_56:
        main_character_index = scan_index;
        if (((u8 *)g_player_character_records)[record_offset + 0x12] == 0) {
            goto main_record_done;
        }
        scan_index++;
        record_offset += 56;
        if (scan_index < 100) {
            goto main_records_56;
        }
        main_character_index = -1;
    }
    {
    u32 source_index_arg;
    int uses_scenario_member_pool;
    const CharacterTemplate *call_source;
main_record_done:
    if (main_character_index < 0) {
        func_00023940(g_func_001957D0_record_error);
        character_index_arg = main_character_index;
        call_source = source;
    } else {
        character_index_arg = main_character_index;
        call_source = source;
    }
    source_index_arg = (u8)masked_source_index;
    uses_scenario_member_pool = force_scenario_roster;
    func_0019554C(
        character_index_arg,
        call_source,
        0,
        uses_scenario_member_pool,
        source_index_arg);
    {
        u8 main_member_position;
        u8 *member_entry;
        member_entry = (u8 *)source_record + member_index;
        member_entry[2] = main_character_index;
        main_member_position = ((u8 *)source)[6];
        member_entry[7] = main_member_position - 1;
        second_class_id = ((u8 *)source)[7];
    }
    member_index++;
    /* Template class 1 uses separate pool entries with member IDs starting at 100. */
    if (second_class_id == 1) {
        register u16 *special_slot_base;
        int pool_compare;
        source_offset = 0;
        pool_compare = source_index_arg < 30;
        pool_compare ^= 1;
        uses_scenario_member_pool |= pool_compare;
        special_slot_base = g_func_001957D0_special_slots;
        normal_slots_or_source_index = g_func_001957D0_normal_slots;
        source_work = (u32)source;
field_07_slot_outer:
        if (((CharacterTemplate *)source_work)->field_0D[0] != 0) {
            scan_index = 0;
            if (uses_scenario_member_pool != 0) {
                switch (member_index) {
                case 0:
                    slot_cursor = special_slot_base;
                    break;
                case 1:
                    slot_cursor = special_slot_base;
                    break;
                default:
                    slot_cursor = special_slot_base;
                    break;
                }
field_07_special_slot_scan:
                second_special_index = scan_index;
                if (*slot_cursor == 0) {
                    goto field_07_slot_scan_done;
                }
                scan_index++;
                slot_cursor++;
                if (scan_index < 120) {
                    goto field_07_special_slot_scan;
                }
                second_special_index = -1;
                goto field_07_slot_scan_done;
            } else {
                slot_cursor = normal_slots_or_source_index;
field_07_normal_slot_scan:
                second_special_index = scan_index;
                if (*slot_cursor == 0) {
                    goto field_07_slot_scan_done;
                }
                scan_index++;
                slot_cursor++;
                if (scan_index < 120) {
                    goto field_07_normal_slot_scan;
                }
                second_special_index = -1;
            }
field_07_slot_scan_done:
            if (second_special_index < 0) {
                func_00023940(g_func_001957D0_slot_error);
            }
            if (uses_scenario_member_pool != 0) {
                special_slot_base[second_special_index] = g_func_001957D0_special_slot_seed;
                g_func_001957D0_special_slot_state[second_special_index] = 0;
            } else {
                normal_slots_or_source_index[second_special_index] = g_func_001957D0_normal_slot_seed;
                g_func_001957D0_normal_slot_state[second_special_index] = 0;
            }
            {
                u8 *member_entry;
                member_entry = (u8 *)source_record + member_index;
                member_index++;
                member_entry[2] = second_special_index + 100;
                member_entry[7] =
                    ((CharacterTemplate *)source_work)->field_0D[0] - 1;
                source_offset++;
            }
            source_work++;
            if (source_offset < 3) {
                goto field_07_slot_outer;
            }
        }
    } else if (second_class_id != 0) {
        int pool_compare;
        source_offset = 0;
        normal_slots_or_source_index = (u16 *)source_index_arg;
        pool_compare = source_index_arg < 30;
        pool_compare ^= 1;
        uses_scenario_member_pool |= pool_compare;
        source_work = (u32)source;
field_07_record_outer:
        if (((CharacterTemplate *)source_work)->field_0D[0] != 0) {
            scan_index = 1;
            if (uses_scenario_member_pool != 0) {
                record_offset = 52;
field_07_records_52:
                second_character_index = scan_index;
                if (((u8 *)g_scenario_character_records)[record_offset + 0x12] == 0) {
                    goto field_07_record_scan_done;
                }
                scan_index++;
                record_offset += 52;
                if (scan_index < 100) {
                    goto field_07_records_52;
                }
                second_character_index = -1;
                goto field_07_record_scan_done;
            } else {
                record_offset = 56;
field_07_records_56:
                second_character_index = scan_index;
                if (((u8 *)g_player_character_records)[record_offset + 0x12] == 0) {
                    goto field_07_record_scan_done;
                }
                scan_index++;
                record_offset += 56;
                if (scan_index < 100) {
                    goto field_07_records_56;
                }
                second_character_index = -1;
            }
field_07_record_scan_done:
            {
            int helper_flag;
            if (second_character_index < 0) {
                func_00023940(g_func_001957D0_record_error);
                scan_index = second_character_index;
                helper_flag = force_scenario_roster;
            } else {
                scan_index = second_character_index;
                helper_flag = force_scenario_roster;
            }
            func_0019554C(
                scan_index,
                source,
                1,
                helper_flag,
                (u32)normal_slots_or_source_index);
            }
            {
                slot_cursor =
                    (u16 *)((u8 *)source_record + member_index);
                member_index++;
                ((u8 *)slot_cursor)[2] = second_character_index;
                second_member_position =
                    ((CharacterTemplate *)source_work)->field_0D[0];
                if (normal_slots_or_source_index) {
                    source_offset++;
                } else {
                    source_offset++;
                }
                ((u8 *)slot_cursor)[7] = second_member_position - 1;
            }
            source_work++;
            if (source_offset < 3) {
                goto field_07_record_outer;
            }
        }
    }
    }
    third_class_id = source->third_class_id;
    if (third_class_id == 1) {
        int slot_compare;
        int slot_uses_scenario_roster;
        u32 normal_slot_base;
        u8 *member_entry;
        slot_compare = masked_source_index < 30;
        slot_compare ^= 1;
        slot_uses_scenario_roster = force_scenario_roster || slot_compare;
        field_10_special_slots = (u32)g_func_001957D0_special_slots;
        normal_slot_base = (u32)g_func_001957D0_normal_slots;
        source_work = (u32)source;
field_10_slot_outer:
        if (((CharacterTemplate *)source_work)->field_16[0] != 0) {
            scan_index = 0;
            if (slot_uses_scenario_roster != 0) {
                slot_cursor = (u16 *)field_10_special_slots;
field_10_special_slot_scan:
                third_special_index = scan_index;
                if (*slot_cursor == 0) {
                    goto field_10_slot_scan_done;
                }
                scan_index++;
                slot_cursor++;
                if (scan_index < 120) {
                    goto field_10_special_slot_scan;
                }
                third_special_index = -1;
                goto field_10_slot_scan_done;
            } else {
                slot_cursor = (u16 *)normal_slot_base;
field_10_normal_slot_scan:
                third_special_index = scan_index;
                if (*slot_cursor == 0) {
                    goto field_10_slot_scan_done;
                }
                scan_index++;
                slot_cursor++;
                if (scan_index < 120) {
                    goto field_10_normal_slot_scan;
                }
                third_special_index = -1;
            }
field_10_slot_scan_done:
            if (third_special_index < 0) {
                func_00023940(g_func_001957D0_slot_error);
            }
            if (slot_uses_scenario_roster != 0) {
                ((u16 *)field_10_special_slots)[third_special_index] = g_func_001957D0_special_slot_seed;
                g_func_001957D0_special_slot_state[third_special_index] = 0;
            } else {
                ((u16 *)normal_slot_base)[third_special_index] = g_func_001957D0_normal_slot_seed;
                g_func_001957D0_normal_slot_state[third_special_index] = 0;
            }
            member_entry = (u8 *)source_record + member_index;
            member_entry[2] = third_special_index + 100;
            member_entry[7] =
                ((CharacterTemplate *)source_work)->field_16[0] - 1;
            source_work++;
            member_index++;
            if ((int)source_work < (int)((u32)source + 3)) {
                goto field_10_slot_outer;
            }
        }
    } else if (third_class_id != 0) {
        u32 second_source_index;
        int record_compare;
        int record_index;
        int record_uses_scenario_roster;
        second_source_index = (u8)masked_source_index;
        if (member_index) {
            record_compare = second_source_index < 30;
        } else {
            record_compare = second_source_index < 30;
        }
        record_compare ^= 1;
        source_work = (u32)source;
        record_uses_scenario_roster = force_scenario_roster | record_compare;
field_10_record_outer:
        if (((CharacterTemplate *)source_work)->field_16[0] != 0) {
            scan_index = 1;
            if (record_uses_scenario_roster != 0) {
                record_offset = 52;
field_10_records_52:
                if (((u8 *)g_scenario_character_records)[record_offset + 0x12] == 0) {
                    record_index = scan_index;
                    goto field_10_record_scan_done;
                }
                record_index = scan_index++;
                record_offset += 52;
                if (scan_index < 100) {
                    goto field_10_records_52;
                }
                record_index = -1;
                goto field_10_record_scan_done;
            } else {
                record_offset = 56;
field_10_records_56:
                if (((u8 *)g_player_character_records)[record_offset + 0x12] == 0) {
                    goto field_10_record_found_56;
                }
                record_index = scan_index++;
                record_offset += 56;
                if (scan_index < 100) {
                    goto field_10_records_56;
                }
                record_index = -1;
                goto field_10_record_scan_done;
field_10_record_found_56:
                record_index = scan_index;
            }
field_10_record_scan_done:
            {
            int helper_flag;
            if (record_index < 0) {
                func_00023940(g_func_001957D0_record_error);
                scan_index = record_index;
                helper_flag = force_scenario_roster;
            } else {
                scan_index = record_index;
                helper_flag = force_scenario_roster;
            }
            func_0019554C(
                scan_index,
                source,
                2,
                helper_flag,
                second_source_index);
            }
            {
                u8 *member_entry;
                member_entry = (u8 *)source_record + member_index;
                member_entry[2] = record_index;
                member_entry[7] =
                    ((CharacterTemplate *)source_work)->field_16[0] - 1;
                source_work++;
            }
            member_index++;
            if ((int)source_work < (int)((u32)source + 3)) {
                goto field_10_record_outer;
            }
        }
    }
    if (force_scenario_roster == 0) {
        source_record->field_18 = func_001957D0_finalize(source_record);
    } else {
        source_record->field_18 = func_001957D0_finalize(source_record);
    }
    func_00023780(source_record->items, 10);
}

/* The accepted direct callers pass byte-valued arguments and ignore the result.
 * This private declaration does not establish the original formal return type. */
void func_00195D9C(u8 index, u8 preset0, u8 preset1, u8 preset2)
{
    u8 *buffer;
    s32 position;
    s32 primaryValue;
    u8 *destination;
    s32 capacity;
    s32 count;
    s32 phase;
    s32 kind;
    s32 scanIndex;
    s32 secondaryValue;
    u32 sourceIndex;

    buffer = func_80070F30(20);
    func_80093380(buffer, 20);
    /* The accepted helper returns a word; retail consumes only its low16 bits. */
    capacity = (u16)func_0014F300(index);

    /* Keep both byte values available across the joined construction entry.
     * The separate count definitions and joined phase guard are significant
     * to KMC's CSE/COMBINE passes and preserve its otherwise unused frame slot. */
    if (((primaryValue = preset0) != 0) |
        ((secondaryValue = preset1) != 0)) {
        count = 0;
        goto construction_entry;
    }
    if (preset2) {
        count = 0;
construction_entry:
        phase = 0;
        if (phase < capacity) {
            /* A known-zero write position lets KMC derive the moving cursor.
             * Keep the logical count updates beside each write: its allocator
             * weighs these uses before COMBINE merges adjacent increments. */
            position = 0;
            do {
                switch (phase) {
                case 0:
                    switch ((u8)primaryValue) {
                    case 1:
                        buffer[position++] = 1;
                        position += 4;
                        count += 5;
                        break;
                    case 2:
                        buffer[position++] = 1;
                        count++;
                        buffer[position++] = 1;
                        position += 2;
                        count += 3;
                        break;
                    case 3:
                        buffer[position++] = 1;
                        count++;
                        buffer[position++] = 1;
                        count++;
                        buffer[position++] = 2;
                        position += 3;
                        count += 4;
                        break;
                    case 4:
                        buffer[position++] = 2;
                        count++;
                        buffer[position++] = 2;
                        position += 2;
                        count += 3;
                        break;
                    case 5:
                        buffer[position++] = 2;
                        count++;
                        buffer[position++] = 2;
                        count++;
                        buffer[position++] = 3;
                        position += 3;
                        count += 4;
                        break;
                    case 6:
                        buffer[position++] = 3;
                        count++;
                        buffer[position++] = 3;
                        position += 2;
                        count += 3;
                        break;
                    }
                    phase = 1;
                    break;
                case 1:
                    /* This is a byte conversion. KMC combines the shift pair
                     * through the selector copy; a u8 cast leaves an extra
                     * mask. The s32 result retains signed switch comparisons. */
                    switch ((s32)(((u32)secondaryValue << 24) >> 24)) {
                    case 1:
                        buffer[position++] = 4;
                        count++;
                        buffer[position++] = 4;
                        count++;
                        break;
                    case 2:
                        buffer[position++] = 4;
                        count++;
                        buffer[position++] = 5;
                        count++;
                        break;
                    case 3:
                        buffer[position++] = 5;
                        count++;
                        buffer[position++] = 5;
                        count++;
                        break;
                    }
                    phase = 2;
                    break;
                case 2:
                    switch (preset2) {
                    case 1:
                        buffer[position++] = 6;
                        count++;
                        break;
                    case 2:
                        buffer[position++] = 6;
                        count++;
                        buffer[position++] = 6;
                        count++;
                        break;
                    }
                    phase = 0;
                    break;
                }
            } while (count < capacity);
        }
    }

    sourceIndex = index;
    destination = g_squad_records[sourceIndex].items;
    func_80093380(destination, 10);
    if (preset0 || preset1 || preset2) {
        kind = 1;
        scanIndex = 0;
        count = 0;
        while (count < capacity && kind < 7) {
            if (scanIndex >= capacity) {
                kind++;
                scanIndex = 0;
            }
            if (buffer[scanIndex] == kind) {
                destination[count++] = kind;
                if (sourceIndex < 30)
                    func_00130E60(kind, 1);
            }
            scanIndex++;
        }
    }
    func_800712C4(buffer);
}

void func_001960A8(void) {
    f32 position[3];
    f32 divisor;
    f32 maxX, maxY, firstMaxY, firstMaxX;
    void *bounds;
    s32 count;
    u8 *section1;
    u8 *templates;
    s32 priorGroup;
    s32 placementX;
    s32 index;
    void *cursor0;
    void *cursor1;
    s16 offset;
    s32 hi, lo;
    s32 saved_legion_members_base;
    s32 flagComparison;
    s32 activeValue;
    u8 headerScenario;
    s32 resourceOne, resourceMask;
    u16 *healthLevel;
    s32 dropValue;
    s32 healthValue;
    void *rowDrops;
    u16 templateId;
    s32 scenarioId;
    s32 final_item_id;
    f32 bounds_min_x;
    f32 bounds_min_y;
    f32 row_pos_z;
    f32 row_pos_x;
    f32 group_min_y;
    f32 group_min_x;
    f32 group_pos_x;
    f32 group_pos_z;
    f32 unit_scale;
    s32 *leader_unit_flags;
    s32 *leader_unit_state;
    s32 *member_unit_flags;
    s32 legion_entry_offset;
    s32 work_value;
    s32 is_enemy_unit;
    s32 char_record_offset;
    s32 class_equip_offset;
    s32 active_row_count;
    s32 leader_squad_offset;
    s32 member_squad_offset;
    s32 inactive_squad_offset;
    s32 drop_entry_offset;
    s32 item_slot_index;
    s32 legion_members_base;
    s32 legion_stride_offset;
    s32 squad_flag_offset;
    u8 *group_row;
    s32 player_unit_addr;
    s32 enemy_unit_addr;
    s32 spawn_copy_index;
    s32 legion_slot_index;
    s32 equip_squad_offset;
    u32 group_slot_or_end;
    s32 bonus_char_offset;
    s32 legion_slot_twice;
    s32 free_char_offset;
    s32 section3_offset;
    u8 *section3Count;
    s32 section2_offset;
    s32 legion_scan_offset;
    s32 new_character_index;
    s32 player_legion_count;
    u16 *resource_table_base;
    u16 *resource_entry_ptr;
    u8 *template_stream;
    u8 *squad_member_ptr;
    u8 *squad_members_row;
    s32 entry_cursor_or_index;
    u8 *bonus_class_ptr;
    u8 *item_slot_ptr;
    s32 member_char_id;
    s32 row_unit_slot;
    s32 bonus_class_id;
    s32 raw_row_count;
    s32 stage_level_byte;
    s32 section3_count;
    s32 scenario_flag_val;
    s32 starting_level_52;
    s32 starting_level_56;
    s32 stream_byte_val;
    s32 row_group_id;
    s32 legion_scenario_id;
    s32 header_param_byte;
    s32 scratch_calc;
    u8 legion_flags_byte;
    s32 unit_slot_id;
    s32 unit_behavior_id;
    s32 unit_scale_code;
    s32 legion_group_id;
    s32 secondary_class_id_52;
    s32 secondary_class_id_56;
    s32 active_group_id;
    s32 placement_y_or_enemy_count;
    CharacterRecord56 *new_character;
    void *stage_data_header;
    void *resource_stream;
    void *section0_cursor;

    stage_data_header = (*(void **)((s8 *)(((*(u8 *)((u32)D_800E7AC6) * 4) + ((u32)D_800E7AC6))) + (-0x36)));
    offset = (*(s16 *)((s8 *)(stage_data_header) + (0)));
    section0_cursor = 0;
    if (offset != 0) {
        section0_cursor = stage_data_header + offset;
    }
    offset = (*(s16 *)((s8 *)(stage_data_header) + (2)));
    section1 = 0;
    if (offset != 0) {
        section1 = stage_data_header + offset;
    }
    offset = (*(s16 *)((s8 *)(stage_data_header) + (4)));
    cursor0 = 0;
    if (offset != 0) {
        cursor0 = stage_data_header + offset;
    }
    offset = (*(s16 *)((s8 *)(stage_data_header) + (6)));
    cursor1 = 0;
    if (offset != 0) {
        cursor1 = stage_data_header + offset;
    }
    if (section0_cursor != 0) {
        headerScenario = *(u8 *)D_8018F481;
        scratch_calc = headerScenario << 1;
        scratch_calc += headerScenario;
        scratch_calc <<= 2;
        resource_stream = boot_command_stream_dispatch(0x021AF9F8, 0, -3, *(u8 *)(D_801E7E16 + scratch_calc));
        index = 0;
        stream_byte_val = *(u8 *)resource_stream++;
        *(u8 *)((u32)D_801F0FE2) = stream_byte_val;
        if (stream_byte_val != 0) {
            resourceOne = 1;
            resourceMask = 0x8000;
            resource_table_base = (u16 *)(D_801F0FE2 + 2);
            resource_entry_ptr = resource_table_base;
            do {
                *(u8 *)(((u32)D_801F1024) + index) = *(u8 *)resource_stream++;
                *(u8 *)(((u32)D_801F1004) + index) = *(u8 *)resource_stream++;
                *(u8 *)(((u32)D_801F1014) + index) = *(u8 *)resource_stream++;
                if (*(u8 *)resource_stream++ == resourceOne) {
                    *resource_entry_ptr = resourceMask;
                } else {
                    *resource_entry_ptr = 0;
                }
                hi = *(u8 *)resource_stream++;
                lo = *(u8 *)resource_stream++;
                *resource_entry_ptr += (hi << 8) + lo;
                index++;
                resource_entry_ptr++;
            } while (index < *((u8 *)resource_table_base - 2));
        }
        boot_command_stream_resource_node_dispatch(0x021AF9F8, 0, -0x11);
        *(u8 *)D_801F1035 = *(u8 *)section0_cursor++;
        *(u8 *)D_801F1036 = *(u8 *)section0_cursor++;
        *(u8 *)D_801F1037 = *(u8 *)section0_cursor++;
        *(s16 *)g_stage_clock_hour = *(u8 *)section0_cursor++;
        stream_byte_val = *(u8 *)section0_cursor++;
        *(u8 *)D_80196A2F = 0;
        *(u8 *)g_stage_clock_minute = stream_byte_val;
        header_param_byte = *(u8 *)section0_cursor;
        *(u8 *)D_801F0E0C = header_param_byte;
        *(u8 *)D_801F0E0D = *((u8 *)section0_cursor + 1);
        if (header_param_byte == 0) {
            *(u8 *)0x801F0E0C = 0xFF;
        }
    } else {
        (*(u8 *)((s8 *)((void *)((u32)D_801F1035)) + (0))) = 1U;
    }
    section3_offset = (u32)D_801F1035;
    stage_level_byte = *(u8 *)section3_offset;
    *(u8 *)((u32)D_80196AA4) = stage_level_byte;
    *(u8 *)((u32)D_801936AC) = stage_level_byte;
    if (cursor1 != 0) {
        section3_count = *(u8 *)cursor1;
        cursor1 = cursor1 + 1;
        *(u8 *)((u32)D_801F0E18) = section3_count;
        index = 0;
        if (section3_count != 0) {
            section3Count = (u8 *)(section3_offset - 0x21D);
            section3_offset = 0;
            do {
                *(u8 *)(((u32)D_801F0E19) + section3_offset) = *(u8 *)cursor1++;
                *(u8 *)(((u32)D_801F0E1A) + section3_offset) = *(u8 *)cursor1++;
                *(u8 *)(((u32)D_801F0E1B) + section3_offset) = *(u8 *)cursor1++;
                *(u8 *)(((u32)D_801F0E1C) + section3_offset) = *(u8 *)cursor1++;
                *(u8 *)(((u32)D_801F0E1D) + section3_offset) = *(u8 *)cursor1++;
                *(u8 *)(((u32)D_801F0E1E) + section3_offset) = *(u8 *)cursor1++;
                *(u8 *)(((u32)D_801F0E1F) + section3_offset) = *(u8 *)cursor1++;
                *(u8 *)(((u32)D_801F0E20) + section3_offset) = *(u8 *)cursor1++;
                *(u8 *)(((u32)D_801F0E21) + section3_offset) = *(u8 *)cursor1++;
                *(u8 *)(((u32)D_801F0E22) + section3_offset) = *(u8 *)cursor1++;
                index++;
                section3_offset += 10;
            } while (index < *section3Count);
        }
        *(s16 *)((u32)D_801F0EBA) = 0;
    } else {
        *(u8 *)((u32)D_801F0E18) = 0U;
    }
    if (cursor0 != 0) {
        count = *(u8 *)cursor0;
        cursor0 = cursor0 + 1;
        index = 0;
        if (count != 0) {
            section2_offset = 0;
            do {
                *(u8 *)(((u32)D_801F0EBE) + section2_offset) = *(u8 *)cursor0++;
                *(u8 *)(((u32)D_801F0EBF) + section2_offset) = *(u8 *)cursor0++;
                *(u8 *)(((u32)D_801F0EC0) + section2_offset) = *(u8 *)cursor0++;
                *(u8 *)(((u32)D_801F0EC1) + section2_offset) = *(u8 *)cursor0++;
                *(u8 *)(((u32)D_801F0EC2) + section2_offset) = *(u8 *)cursor0++;
                *(u8 *)(((u32)D_801F0EC3) + section2_offset) = *(u8 *)cursor0++;
                *(u8 *)(((u32)D_801F0EC4) + section2_offset) = *(u8 *)cursor0++;
                *(u8 *)(((u32)D_801F0EC5) + section2_offset) = *(u8 *)cursor0++;
                *(u8 *)(((u32)D_801F0EC6) + section2_offset) = *(u8 *)cursor0++;
                *(u8 *)(((u32)D_801F0EC7) + section2_offset) = *(u8 *)cursor0++;
                *(u8 *)(((u32)D_801F0EC8) + section2_offset) = *(u8 *)cursor0++;
                *(u8 *)(((u32)D_801F0EC9) + section2_offset) = *(u8 *)cursor0++;
                *(u8 *)(((u32)D_801F0ECA) + section2_offset) = *(u8 *)cursor0++;
                *(u8 *)(((u32)D_801F0ECB) + section2_offset) = *(u8 *)cursor0++;
                *(u8 *)(((u32)D_801F0ECC) + section2_offset) = *(u8 *)cursor0++;
                *(u8 *)(((u32)D_801F0ECD) + section2_offset) = *(u8 *)cursor0++;
                *(u8 *)(((u32)D_801F0ECE) + section2_offset) = *(u8 *)cursor0++;
                *(u8 *)(((u32)D_801F0ECF) + section2_offset) = *(u8 *)cursor0++;
                index++;
                section2_offset += 18;
            } while (index < count);
        }
    }
    if (func_00130794() != 0) {
        memset_00023780((void *)((u32)&g_player_soldier_pool), 0x16C);
        memset_00023780((void *)((u32)g_player_character_records), 0x15E0);
        memset_00023780((void *)((u32)g_squad_records), 0x2EE);
        memset_00023780((void *)((u32)g_legion_records), 0x6E);
        memset_00023780((void *)((u32)g_character_roster_order), 0x64);
        memset_00023780((void *)((u32)g_army_squad_order), 0x1E);
        memset_00023780((void *)((u32)g_army_legion_order), 0xA);
        memset_00023780((void *)((u32)g_item_inventory), 0xA0);
        memset_00023780((void *)((u32)g_equipment_inventory), 0x458);
        memset_00023780((void *)((u32)&g_scenario_soldier_pool), 0x16C);
        memset_00023780((void *)((u32)g_scenario_character_records), 0x1450);
        memset_00023780((void *)((u32)g_squad_records + 0x2EE), 0x1F4);
        memset_00023780((void *)((u32)g_map_unit_pool), 0x1680);
        memset_00023780((void *)((u32)g_map_unit_ptrs), 0x78);
        index = 0x1D;
        cursor0 = (s32 *)((u32)g_map_unit_ptrs + 0x74);
        player_unit_addr = ((u32)g_map_unit_pool + 0x15C0);
        do {
            *(s32 *)cursor0 = player_unit_addr;
            cursor0 -= 4;
            index -= 1;
            player_unit_addr -= 0xC0;
        } while (index >= 0);
        scenario_flag_val = *(u8 *)((u32)D_8018F481);
        scratch_calc = (scenario_flag_val == 0x3F) | (scenario_flag_val == 0x41);
        scenario_flag_val = 1;
        if (scratch_calc == 0) {
            scenario_flag_val = 2;
        }
        *(s8 *)((u32)D_8018A9F2) = scenario_flag_val;
    }
    resource_stream = D_80187C64;
    if (resource_stream) {
        stream_byte_val = *(u16 *)resource_stream;
    } else {
        stream_byte_val = *(u16 *)resource_stream;
    }
    healthLevel = (u16 *)D_801F1035;
    scratch_calc = *(u8 *)healthLevel;
    work_value = (s32)D_801953F2;
    *(u16 *)work_value = stream_byte_val;
    if ((u32)scratch_calc >= 2) {
        index = 0;
        if (scratch_calc - 1 > 0) {
            resource_stream = (void *)(s32)*(u8 *)(resource_stream + 2);
health_iteration:
            {
                healthValue = *(u16 *)work_value;
                index++;
                scratch_calc = *(u8 *)healthLevel;
                healthValue++;
                stream_byte_val = (s32)resource_stream + healthValue;
                scratch_calc--;
                scratch_calc = index < scratch_calc;
                *(u16 *)work_value = stream_byte_val;
            }
            if (scratch_calc) goto health_iteration;
        }
    }
    if (func_00130794() != 0) {
        *(u16 *)((u32)D_80190F82) = *(u16 *)((u32)D_801953F2);
    }
    /* Initialize slot zero with the scene's class and level inputs. */
    memset_00023780((void *)((u32)g_scenario_character_records), 0x34);
    secondary_class_id_52 = *(u8 *)((u32)D_80187CA1);
    D_80195560_copy = D_802172D0_copy_a;
    *(s8 *)((u32)D_80195571) = 1;
    if (secondary_class_id_52 == 0) {
        secondary_class_id_52 = 1;
    }
    starting_level_52 = (*(u8 *)((s8 *)((void *)((u32)D_801F1035)) + (0)));
    character_init_stats_to_level(&g_scenario_character_records[0], (*(u8 *)((u32)D_80195572) = secondary_class_id_52, *(u8 *)((u32)D_80195573) = starting_level_52));
    *(s16 *)((u32)D_8019558A) = 0;
    *(s16 *)((u32)D_8019558C) = 0;
    *(s16 *)((u32)D_8019558E) = 0;
    *(s16 *)((u32)D_80195590) = 0;
    *(s8 *)((u32)D_80195592) = 0;
    *(s8 *)((u32)D_80195593) = 0;
    if (func_00130794() != 0) {
        memset_00023780((void *)((u32)g_player_character_records), 0x38);
        secondary_class_id_56 = *(u8 *)((u32)D_80187CA1_second);
        D_80193BC0_copy = D_802172D0_copy_b;
        *(s8 *)((u32)D_80193BD1) = 1;
        if (secondary_class_id_56 == 0) {
            secondary_class_id_56 = 1;
        }
        starting_level_56 = (*(u8 *)((s8 *)((void *)((u32)D_801F1035_second)) + (0)));
        character_init_stats_to_level(&g_player_character_records[0].record, (*(u8 *)((u32)D_80193BD2) = secondary_class_id_56, *(u8 *)((u32)D_80193BD3) = starting_level_56));
    }
    enemy_unit_addr = ((u32)D_801F2700);
    memset_00023780((void *)((u32)D_801F2700), 0xF00);
    cursor0 = (s32 *)((u32)D_801F0D28);
    memset_00023780((void *)((u32)D_801F0D28), 0x50);
    index = 0x1E;
    do {
        *(s32 *)cursor0 = enemy_unit_addr;
        cursor0 += 4;
        index += 1;
        enemy_unit_addr += 0xC0;
    } while (index < 0x32);
    index = 0;
    flagComparison = 0x81;
    work_value = (s32)D_801969B9;
    do {
        legion_flags_byte = *(u8 *)work_value;
        index += 1;
        if ((legion_flags_byte & 0x81) == flagComparison) {
            *(u8 *)work_value = legion_flags_byte & 0xFE;
        }
        work_value += 0xB;
    } while (index < 0xA);
    if (section1 != 0) {
        priorGroup = 0;
        placementX = 0;
        template_stream = boot_command_stream_dispatch(0x021AE74C, 0, -3, 0U);
        raw_row_count = *section1;
        legion_slot_index = 0;
        group_slot_or_end = 0;
        count = (s32) raw_row_count;
        placement_y_or_enemy_count = 0;
        templates = template_stream;
        section1 += 1;
        active_row_count = raw_row_count & (0 - (func_0005c110(0x11) == 0));
        entry_cursor_or_index = (s32)section1;
        active_group_id = 0;
        index = 0;
        count = active_row_count;
        if (active_row_count != 0) {
            bounds = (f32 *)D_801F0D98;
            divisor = 256.0f;
            rowDrops = D_8019367C;
            cursor0 = (void *)(entry_cursor_or_index + 2);
first_row:
            {
                row_group_id = *(u8 *)entry_cursor_or_index;
                if (row_group_id != 0) {
                    if (active_group_id != row_group_id) {
                        placementX = ((u8 *)cursor0)[3];
                        placement_y_or_enemy_count = ((u8 *)cursor0)[4];
                        active_group_id = row_group_id;
                    }
                } else {
                    active_group_id = 0;
                }
                work_value = ((u8 *)cursor0)[1] << 8;
                templateId = ((u8 *)cursor0)[2] | work_value;
                scenarioId = *(u8 *)D_8018F481_check1;
                if ((scenarioId == 0x15) & (templateId == 0x1D6)) {
                    (*(u8 *)((s8 *)(cursor0) + (0))) |= 0x80;
                }
                scenarioId = *(u8 *)D_8018F481_check2;
                if ((scenarioId == 0x1B) & (templateId == 0x15E)) {
                    (*(u8 *)((s8 *)(cursor0) + (0))) |= 0x80;
                }
                scenarioId = *(u8 *)D_8018F481_check3;
                if ((scenarioId == 0x2A) & (templateId == 0x174)) {
                    (*(u8 *)((s8 *)(cursor0) + (0))) |= 0x80;
                }
                scenarioId = *(u8 *)D_8018F481_check4;
                if ((scenarioId == 4) & (templateId == 0x205)) {
                    (*(u8 *)((s8 *)(cursor0) + (0))) |= 0x80;
                }
                func_001957D0((const CharacterTemplate *)(templates + (templateId - 1) * 0x23),
                              *(u8 *)cursor0);
                unit_slot_id = (*(u8 *)((s8 *)(cursor0) + (0))) & 0x7F;
                (*(u8 *)((s8 *)(cursor0) + (0))) = unit_slot_id;
                (*(u8 *)(D_801971FC + ((unit_slot_id * 0x19)))) = (u8) (*(u8 *)((s8 *)(cursor0) + (9)));
                (*(s8 *)(D_80197207 + (((*(u8 *)((s8 *)(cursor0) + (0))) * 0x19)))) = (s8) ((*(u8 *)((s8 *)(cursor0) + (8))) - 1);
                map_unit_init_from_squad((*(u8 *)((s8 *)(cursor0) + (0))));
                cursor1 = (*(void **)((s8 *)((((*(u8 *)((s8 *)(cursor0) + (0))) * 4) + 0x801F0000)) + (0xCB0)));
                (*(u8 *)((s8 *)(cursor1) + (0xBA))) = (u8) (*(u8 *)((s8 *)(cursor0) + (6)));
                (*(u8 *)((s8 *)(cursor1) + (0xBB))) = (u8) (*(u8 *)((s8 *)(cursor0) + (7)));
                if (active_group_id == 0) {
                    if ((*(u8 *)((s8 *)(cursor0) + (4))) == 0) {
                        func_0012EA80_row((*(u8 *)((s8 *)(cursor0) + (3))) - 1, position);
                    } else {
                        firstMaxX = ((f32 *)bounds)[2];
                        bounds_min_x = ((f32 *)bounds)[0];
                        firstMaxX -= bounds_min_x;
                        firstMaxX *= (f32) (*(u8 *)((s8 *)(cursor0) + (3)));
                        firstMaxX /= divisor;
                        row_pos_x = bounds_min_x + firstMaxX;
                        firstMaxY = ((f32 *)bounds)[3];
                        bounds_min_y = ((f32 *)bounds)[1];
                        firstMaxY -= bounds_min_y;
                        position[0] = row_pos_x;
                        firstMaxY *= (f32) (*(u8 *)((s8 *)(cursor0) + (4)));
                        firstMaxY /= divisor;
                        row_pos_z = bounds_min_y + firstMaxY;
                        position[2] = row_pos_z;
                        if ((*(s32 *)((s8 *)(cursor1) + (0x70))) == 1) {
                            position[1] = func_000F3428(*(u8 *)((u32)D_800E7AB9), row_pos_x, row_pos_z);
                        } else {
                            position[1] = func_000F315C(*(u8 *)((u32)D_800E7AB9), row_pos_x, row_pos_z);
                        }
                    }
                } else if (placement_y_or_enemy_count == 0) {
                    func_0012EA80(placementX - 1, position);
                } else {
                    /* KMC barrier: preserve register allocation and float scheduling for group placement. */
                    do {
                        maxX = ((f32 *)bounds)[2];
                        group_min_x = ((f32 *)bounds)[0];
                        group_pos_x = group_min_x + (((maxX - group_min_x) * (f32) placementX) / divisor);
                        group_min_y = ((f32 *)bounds)[1];
                        maxY = ((f32 *)bounds)[3];
                        group_pos_z = group_min_y + (((maxY - group_min_y) * (f32) placement_y_or_enemy_count) / divisor);
                    } while (0);
                    position[1] = func_000F315C(*(u8 *)((u32)D_800E7AB9), position[0] = group_pos_x, position[2] = group_pos_z);
                }
                /* Always zero; these live inputs preserve seven unused KMC spill slots. */
                func_801CC480(cursor1, position[0], position[1], position[2],
                    (((u32)index << 1) | ((u32)cursor0 << 1) | ((u32)cursor1 << 1) |
                     ((u32)entry_cursor_or_index << 1) | ((u32)templates << 1) | ((u32)count << 1) |
                     ((u32)active_group_id << 1) | ((u32)bounds << 1)) & 1U);
                if (((u8) (*(u8 *)((s8 *)(cursor1) + (4))) < 0x1EU) || ((unit_behavior_id = (*(u8 *)((s8 *)(cursor1) + (0xBA))), ((unit_behavior_id < 4U) == 0)) && ((unit_behavior_id >= 0x14U) || ((unit_behavior_id -= 4), (*(u8 *)(D_801F0EBF + (((unit_behavior_id << 3) + unit_behavior_id) << 1))) == 2)))) {
                    (*(s32 *)((s8 *)(cursor1) + (0))) = (s32) ((*(s32 *)((s8 *)(cursor1) + (0))) & ~1);
                    inactive_squad_offset = (*(u8 *)((s8 *)(cursor0) + (0))) * 0x19;
                    (*(s8 *)(D_801971F1 + (inactive_squad_offset))) = (s8) ((*(u8 *)(D_801971F1 + (inactive_squad_offset))) & 0xFB);
                } else if (*(u8 *)entry_cursor_or_index == 0) {
                    func_00121DA8(cursor1);
                }
                unit_scale_code = (*(u8 *)((s8 *)(cursor0) + (5)));
                if (unit_scale_code >= 3U) {
                    unit_scale = ((f32) (unit_scale_code - 1) * 0.125f) - 0.25f;
                } else {
                    unit_scale = ((f32) (unit_scale_code - 1) * 0.125f) + 0.75f;
                }
                (*(f32 *)((s8 *)(cursor1) + (0x18))) = unit_scale;
                (*(f32 *)((s8 *)(cursor1) + (0x1C))) = unit_scale;
                func_00195D9C((*(u8 *)((s8 *)(cursor0) + (0))), (*(u8 *)((s8 *)(cursor0) + (0xD))), (*(u8 *)((s8 *)(cursor0) + (0xE))), (*(u8 *)((s8 *)(cursor0) + (0xF))));
                if ((u8) (*(u8 *)((s8 *)(cursor1) + (4))) >= 0x1EU) {
                    index += 1;
                    work_value = ((u8 *)cursor0)[0xC];
                    dropValue = work_value | (((u8 *)cursor0)[0xB] << 8);
                    ((s16 *)rowDrops)[((u8 *)cursor0)[0]] = dropValue;
                    if ((*(u8 *)((s8 *)(cursor0) + (0xA))) != 0) {
                        drop_entry_offset = (*(u8 *)((s8 *)(cursor0) + (0))) * 2;
                        (*(u16 *)((s8 *)(drop_entry_offset) + (((u32)rowDrops)))) = (u16) ((*(u16 *)((s8 *)(drop_entry_offset) + (((u32)rowDrops)))) | 0x8000);
                    }
                } else {
                    index += 1;
                }
                cursor0 += 0x12;
                entry_cursor_or_index += 0x12;
            }
            if (index < count) goto first_row;
        }
        entry_cursor_or_index = (s32)section1;
        placement_y_or_enemy_count = 9;
        player_legion_count = 0;
        index = 0;
        if (count != 0) {
            cursor1 = (void *)0xFF;
            legion_members_base = ((u32)D_801969BA);
            bounds = g_map_unit_ptrs;
            cursor0 = (void *)(entry_cursor_or_index + 2);
            do {
                legion_group_id = *(u8 *)entry_cursor_or_index;
                if (legion_group_id != 0) {
                    row_unit_slot = (*(u8 *)((s8 *)(cursor0) + (0)));
                    is_enemy_unit = row_unit_slot >= 0x1EU;
                    if (legion_group_id != priorGroup) {
                        priorGroup = (s32) legion_group_id;
                        group_slot_or_end = 0;
                        if (is_enemy_unit & 0xFF) {
                            placement_y_or_enemy_count += 1;
                        } else {
                            player_legion_count += 1;
                        }
                        work_value = 1;
                        legion_scan_offset = 0xB;
loop_105:
                        if ((*(u8 *)(D_801969B9 + (legion_scan_offset))) & 1) {
                            work_value += 1;
                            legion_scan_offset += 0xB;
                            if (work_value >= 0xA) {
                                legion_slot_index = -1;
                            } else {
                                goto loop_105;
                            }
                        } else {
                            legion_slot_index = work_value;
                        }
                        legion_scenario_id = *(u8 *)((u32)D_8018F481);
                        scratch_calc = (legion_scenario_id == 0x40) | (legion_scenario_id == 0x42);
                        if (scratch_calc != 0) {
                            legion_slot_index &= 0 - (*(u8 *)entry_cursor_or_index != 4);
                        }
                        legion_slot_twice = legion_slot_index * 2;
                        (*(u8 *)(D_801969B9 + ((((legion_slot_twice + legion_slot_index) * 4) - legion_slot_index)))) = (is_enemy_unit & 0xFF) ? 0x81 : 1;
                        legion_entry_offset = legion_slot_index * 0xB;
                        (*(s8 *)(D_801969BF + (legion_entry_offset))) = 0;
                        stream_byte_val = *(u8 *)((s8 *)cursor0 - 1);
                        (*(u8 *)(D_801969BA + (legion_entry_offset))) = (u32)cursor1;
                        (*(u8 *)(D_801969BB + (legion_entry_offset))) = (u32)cursor1;
                        (*(u8 *)(D_801969BC + (legion_entry_offset))) = (u32)cursor1;
                        (*(u8 *)(D_801969BD + (legion_entry_offset))) = (u32)cursor1;
                        (*(u8 *)(D_801969BE + (legion_entry_offset))) = (u32)cursor1;
                        (*(u8 *)(D_801969C0 + (legion_entry_offset))) = stream_byte_val;
                        *(u8 *)(legion_entry_offset + legion_members_base + group_slot_or_end) = (*(u8 *)((s8 *)(cursor0) + (0)));
                        group_slot_or_end += 1;
                        if (is_enemy_unit & 0xFF) {
                            (*(s8 *)((u8 *)g_legion_records + (legion_entry_offset))) = placement_y_or_enemy_count;
                        } else {
                            (*(s8 *)((u8 *)g_legion_records + (legion_entry_offset))) = player_legion_count;
                        }
                        leader_unit_flags = (*(s32 **)((s8 *)(((*(u8 *)((s8 *)(cursor0) + (0))) * 4)) + (((u32)bounds))));
                        *leader_unit_flags |= 0x40;
                        leader_unit_state = (*(s32 **)((s8 *)(((*(u8 *)((s8 *)(cursor0) + (0))) * 4)) + (((u32)bounds))));
                        *leader_unit_state |= 0x80;
                        leader_squad_offset = (*(u8 *)((s8 *)(cursor0) + (0))) * 0x19;
                        (*(s8 *)(D_801971F1 + (leader_squad_offset))) = (s8) ((*(u8 *)(D_801971F1 + (leader_squad_offset))) | 2);
                        if (is_enemy_unit & 0xFF) {
                            saved_legion_members_base = legion_members_base;
                            func_00121DA8((*(void **)((s8 *)(((*(u8 *)((s8 *)(cursor0) + (0))) * 4)) + (((u32)bounds)))));
                            goto block_118;
                        } else {
                            goto block_118;
                        }
                    } else {
                        *(u8 *)((legion_slot_index * 0xB) + legion_members_base + group_slot_or_end) = row_unit_slot;
                        member_unit_flags = (*(s32 **)((s8 *)(((*(u8 *)((s8 *)(cursor0) + (0))) * 4)) + (((u32)bounds))));
                        *member_unit_flags |= 0x40;
                        member_squad_offset = (*(u8 *)((s8 *)(cursor0) + (0))) * 0x19;
                        group_slot_or_end += 1;
                        (*(s8 *)(D_801971F1 + (member_squad_offset))) = (s8) ((*(u8 *)(D_801971F1 + (member_squad_offset))) & 0xFD);
                        goto block_118;
                    }
                } else {
block_118:
                    index += 1;
                }
                cursor0 += 0x12;
                entry_cursor_or_index += 0x12;
            } while (index < count);
        }
        index = 0;
        entry_cursor_or_index = (s32)g_map_unit_ptrs;
        activeValue = 0xB;
        group_row = (u8 *)g_legion_records;
        legion_stride_offset = 0;
        do {
            if ((*(u8 *)(D_801969B9 + legion_stride_offset)) & 1) {
                (*(s8 *)(D_801969C1 + (legion_stride_offset))) = stage_legion_get_movement_type(group_row);
                (*(s8 *)(D_801969C2 + (legion_stride_offset))) = (s8) (activeValue - func_0012E8EC((*(RuntimeUnit **)((s8 *)(((*(u8 *)(D_801969BA + (legion_stride_offset))) * 4)) + (((u32)entry_cursor_or_index))))));
            }
            group_row += 0xB;
            index += 1;
            legion_stride_offset += 0xB;
        } while (index < 0xA);
        boot_command_stream_resource_node_dispatch(0x021AE74C, 0, -0x11);
        if (func_00130794() != 0) {
            *(s8 *)((u32)D_80190F81) = 0x1E;
            entry_cursor_or_index = 0;
            activeValue = 0x1C;
            cursor1 = (u8 *)((u32)D_801971FD);
            squad_flag_offset = 0;
            do {
                if ((*(u8 *)(D_801971F1 + (squad_flag_offset))) & 1) {
                    item_slot_index = 0;
                    item_slot_ptr = cursor1;
loop_130:
                    item_slot_index += 1;
                    if (*item_slot_ptr == 0) {
                        *item_slot_ptr = activeValue;
                        func_00130E60(0x1C, 1);
                        cursor1 += 0x19;
                    } else {
                        item_slot_ptr += 1;
                        if (item_slot_index >= 0xA) {
                            goto block_133;
                        }
                        goto loop_130;
                    }
                } else {
block_133:
                    cursor1 += 0x19;
                }
                entry_cursor_or_index += 1;
                squad_flag_offset += 0x19;
            } while (entry_cursor_or_index < 0x1E);
            entry_cursor_or_index = 0;
            squad_members_row = (u8 *)((u32)D_801971F2);
            equip_squad_offset = 0;
            do {
                if ((*(u8 *)(D_801971F1 + (equip_squad_offset))) & 1) {
                    squad_member_ptr = squad_members_row;
                    group_slot_or_end = (u32)(squad_members_row + 5);
                    do {
                        member_char_id = *squad_member_ptr;
                        if ((member_char_id != 0) & (member_char_id < 0x64U)) {
                            char_record_offset = member_char_id * 0x38;
                            class_equip_offset = (*(u8 *)(D_80193BD1 + (char_record_offset))) * 0x48;
                            inventory_add_and_equip_equipment((*(u16 *)(D_80187C42 + (class_equip_offset))));
                            inventory_add_and_equip_equipment((*(u16 *)(D_80187C44 + (class_equip_offset))));
                            inventory_add_and_equip_equipment((*(u16 *)(D_80187C46 + (class_equip_offset))));
                            inventory_add_and_equip_equipment((*(u16 *)(D_80187C48 + (class_equip_offset))));
                            inventory_add_and_equip_equipment((*(u16 *)(D_80193BEA + (char_record_offset))));
                            inventory_add_and_equip_equipment((*(u16 *)(D_80193BEC + (char_record_offset))));
                            inventory_add_and_equip_equipment((*(u16 *)(D_80193BEE + (char_record_offset))));
                            inventory_add_and_equip_equipment((*(u16 *)(D_80193BF0 + (char_record_offset))));
                        }
                        squad_member_ptr += 1;
                    } while ((s32)squad_member_ptr < (s32)group_slot_or_end);
                }
                squad_members_row += 0x19;
                entry_cursor_or_index += 1;
                equip_squad_offset += 0x19;
            } while (entry_cursor_or_index < 0x1E);
            if ((*(u8 *)((u32)D_8018F481) == 0x41) && (*(u8 *)((u32)D_802172BC) != 0xFF)) {
                bonus_char_offset = 0;
                group_slot_or_end = (u32)D_802172BC + 1;
                bonus_class_ptr = (u8 *)((u32)D_802172BC);
                do {
                    entry_cursor_or_index = *(u8 *)group_slot_or_end;
                    bonus_class_id = *bonus_class_ptr;
                    spawn_copy_index = 0;
                    if (entry_cursor_or_index != 0) {
                        do {
                            new_character_index = 1;
                            if (*(u8 *)((u32)D_80193C09) != 0) {
                                free_char_offset = 0x38;
                                do {
                                    free_char_offset += 0x38;
                                    new_character_index += 1;
                                } while ((*(u8 *)(D_80193BD1 + (free_char_offset))) != 0);
                            }
                            new_character = &g_player_character_records[new_character_index];
                            (*(u8 *)((s8 *)(new_character) + (0x11))) = bonus_class_id;
                            (*(u8 *)((s8 *)(new_character) + (0x12))) = bonus_class_id;
                            character_init_stats_to_level(&new_character->record, (*(u8 *)((s8 *)((void *)((u32)D_801F1035)) + (0))));
                            (*(s16 *)((s8 *)(new_character) + (0x30))) = 0;
                            (*(s16 *)((s8 *)(new_character) + (0x2E))) = 0;
                            (*(s16 *)((s8 *)(new_character) + (0x2C))) = 0;
                            (*(s16 *)((s8 *)(new_character) + (0x2A))) = 0;
                            (*(s8 *)((s8 *)(new_character) + (0x32))) = 0;
                            (*(s8 *)((s8 *)(new_character) + (0x33))) = 0;
                            character_assign_name(0, new_character_index & 0xFF);
                            (*(s8 *)((s8 *)(new_character) + (0x34))) = new_character_index;
                            (*(s8 *)((s8 *)(new_character) + (0x37))) = 0;
                            (*(s8 *)((s8 *)(new_character) + (0x36))) = 0;
                            (*(s8 *)((s8 *)(new_character) + (0x35))) = 0;
                            spawn_copy_index += 1;
                            inventory_add_and_equip_equipment((*(u16 *)((u8 *)0x80187C42 + (((*(u8 *)((s8 *)(new_character) + (0x11))) * 0x48)))));
                            inventory_add_and_equip_equipment((*(u16 *)((u8 *)0x80187C44 + (((*(u8 *)((s8 *)(new_character) + (0x11))) * 0x48)))));
                            inventory_add_and_equip_equipment((*(u16 *)((u8 *)0x80187C46 + (((*(u8 *)((s8 *)(new_character) + (0x11))) * 0x48)))));
                            inventory_add_and_equip_equipment((*(u16 *)((u8 *)0x80187C48 + (((*(u8 *)((s8 *)(new_character) + (0x11))) * 0x48)))));
                        } while (spawn_copy_index < (s32) entry_cursor_or_index);
                    }
                    bonus_char_offset += 2;
                    group_slot_or_end += 2;
                    bonus_class_ptr += 2;
                } while ((*(u8 *)(D_802172BC + (bonus_char_offset))) != 0xFF);
            }
            if ((u32) (*(u8 *)((u32)D_8018F481) - 0x3F) < 2U) {
                func_00130E60(1, 0);
                func_00130E60(1, 0);
                func_00130E60(1, 0);
                func_00130E60(1, 0);
                func_00130E60(1, 0);
                func_00130E60(8, 0);
                func_00130E60(8, 0);
                func_00130E60(0x16, 0);
                final_item_id = 0x16;
            } else {
                func_00130E60(2, 0);
                func_00130E60(2, 0);
                func_00130E60(2, 0);
                func_00130E60(2, 0);
                func_00130E60(2, 0);
                func_00130E60(3, 0);
                func_00130E60(3, 0);
                func_00130E60(3, 0);
                func_00130E60(3, 0);
                func_00130E60(3, 0);
                func_00130E60(4, 0);
                func_00130E60(4, 0);
                func_00130E60(4, 0);
                func_00130E60(4, 0);
                func_00130E60(4, 0);
                func_00130E60(5, 0);
                func_00130E60(5, 0);
                func_00130E60(5, 0);
                func_00130E60(5, 0);
                func_00130E60(5, 0);
                func_00130E60(8, 0);
                func_00130E60(8, 0);
                func_00130E60(8, 0);
                func_00130E60(8, 0);
                func_00130E60(8, 0);
                func_00130E60(0x15, 0);
                func_00130E60(0x15, 0);
                func_00130E60(0x16, 0);
                func_00130E60(0x16, 0);
                func_00130E60(0x16, 0);
                func_00130E60(0x17, 0);
                final_item_id = 0x17;
            }
            func_00130E60(final_item_id, 0);
        }
    }
    func_00128E80();
}
