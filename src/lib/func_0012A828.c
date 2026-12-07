#include "game/unit_cleanup.h"

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed int s32;

typedef struct { u32 flags; u8 source_index; } RuntimeUnit;
typedef struct { u8 bytes[25]; } SourceRecord25;
typedef struct { u8 bytes[52]; } MemberRecord52;

extern SourceRecord25 g_squad_records[];
extern MemberRecord52 g_scenario_character_records[];
extern u16 D_8019532C[];
extern u8 D_80195480[];
extern RuntimeUnit *g_map_unit_ptrs[];
extern void func_80093380(void *destination, s32 bytes);

/* Clear a source's 0x34-byte characters and reset its runtime unit. */
void func_0012A828(s32 source_index)
{
    SourceRecord25 *source_record = &g_squad_records[source_index];
    RuntimeUnit *unit = g_map_unit_ptrs[source_index];
    s32 slot;

    if (source_record->bytes[1] & 1) {
        for (slot = 0; slot < 5; slot++) {
            s32 member_index = source_record->bytes[slot + 2];
            if (member_index != 0) {
                if (member_index >= 100) {
                    D_8019532C[member_index] = 0;
                    D_80195480[member_index] = 0;
                } else {
                    func_80093380(&g_scenario_character_records[member_index], 52);
                }
            }
        }
        func_80093380(source_record, 25);
    }
    source_record->bytes[1] = 0x80;
    func_0010746C(unit);
    unit->flags &= ~1;
    unit->flags &= ~0x10;
    unit->flags &= ~8;
}
