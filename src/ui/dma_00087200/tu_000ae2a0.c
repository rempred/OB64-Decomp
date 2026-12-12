#include "game/army_org.h"
#include "game/menu_cursor_stack.h"

typedef struct {
    u8 reserved_000[0xA6];
    u16 depth;
    u16 saved[20][3];
    u16 current[3];
} ArmyOrgCursorStack;

typedef struct {
    u16 v[3];
} Cursor3;

typedef struct {
    u8 unk0000[0xA6];
    u16 sp;
    Cursor3 stack[20];
    Cursor3 cur;
} Menu87;

void func_000AE2A0(void)
{
    ArmyOrgCursorStack *cursor = (ArmyOrgCursorStack *)g_army_org_workspace;

    cursor->saved[cursor->depth][0] = cursor->current[0];
    cursor->saved[cursor->depth][1] = cursor->current[1];
    cursor->saved[cursor->depth][2] = cursor->current[2];
    cursor->depth++;
}

void func_000ae30c(u16 a, u16 b, u16 c) {
    Menu87 *m = (Menu87 *)g_army_org_workspace;
    m->stack[m->sp].v[0] = m->cur.v[0];
    m->stack[m->sp].v[1] = m->cur.v[1];
    m->stack[m->sp].v[2] = m->cur.v[2];
    m->cur.v[0] = a;
    m->cur.v[1] = b;
    m->cur.v[2] = c;
    m->sp++;
}

void func_000ae384(void) {
    Menu87 *m = (Menu87 *)g_army_org_workspace;
    m->sp--;
    m->cur.v[0] = m->stack[m->sp].v[0];
    m->cur.v[1] = m->stack[m->sp].v[1];
    m->cur.v[2] = m->stack[m->sp].v[2];
}
