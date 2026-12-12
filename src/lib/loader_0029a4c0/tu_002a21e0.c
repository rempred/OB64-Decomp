#include "common/bcopy.h"
#include "game/cutscene_scene.h"
#include "game/boot_memory_copy.h"

typedef struct {
    s32 id;
    s32 chunk;
    s32 *p08;
    s32 kind;
    u32 n;
    void *p14;
    u8 unk18[4];
    void **list;
    u32 *age;
    u8 *p24;
    u8 *w28;
    u8 *w2C;
    u8 *w30;
    u8 *p34;
    void *p38;
} Rec2A;

extern Rec2A *g_cutscene_pose_dir;

void *func_00001330(u32 size);
void bzero(void *p, s32 n);
void *func_000016C4(void *p);
u32 D_8009DAF4(u32 id);
void *D_8009DBB8(void *dst, u32 id);
void *D_8009DD38(u32 id);
void *resource_alloc_tree_scan(u32 size);
u32 func_0000ABE0(const u8 *p);
u32 func_0000A510(u8 *dst, const u8 *src);
s32 D_801C2304(void);
void *D_801C15E0(u8 *img, u32 pal, u8 *palData, u8 *out, s32 flag);
u32 D_801BE9A8(s32 siz, u32 w);
void func_00019e10(void);
void D_801BFBA0(void *p);

static Rec2A *func_002A2458(s32 id, s32 kind);

void func_002A21E0(void) {
    Rec2A *p = func_00001330(0x960);
    g_cutscene_pose_dir = p;
    bzero(p, 0x960);
}

void func_002A2210(s32 keep) {
    u32 i;
    u32 k;
    if (g_cutscene_pose_dir == ((void *)0)) {
        return;
    }
    for (i = 0; i < 40; i++) {
        for (k = 0; k < g_cutscene_pose_dir[i].n; k++) {
            if (g_cutscene_pose_dir[i].list[k] != ((void *)0)) {
                func_000016C4(g_cutscene_pose_dir[i].list[k]);
            }
        }
        func_000016C4(g_cutscene_pose_dir[i].age);
        func_000016C4(g_cutscene_pose_dir[i].p08);
        func_000016C4(g_cutscene_pose_dir[i].w2C);
        func_000016C4(g_cutscene_pose_dir[i].w28);
        func_000016C4(g_cutscene_pose_dir[i].p38);
        func_000016C4(g_cutscene_pose_dir[i].p14);
    }
    if (!keep) {
        func_000016C4(g_cutscene_pose_dir);
        g_cutscene_pose_dir = ((void *)0);
    }
}

static inline void Rec2AFree(s32 id, s32 kind) {
    Rec2A *r;
    u32 i;
    u32 k;
    if (g_cutscene_pose_dir == ((void *)0)) {
        return;
    }
    r = g_cutscene_pose_dir;
    for (i = 0; i < 40; r++, i++) {
        if (r->id == id && r->kind == kind) {
            for (k = 0; k < r->n; k++) {
                if (r->list[k] != ((void *)0)) {
                    func_000016C4(r->list[k]);
                    r->list[k] = ((void *)0);
                }
            }
            func_000016C4(r->age);
            func_000016C4(r->p08);
            func_000016C4(r->w2C);
            func_000016C4(r->w28);
            func_000016C4(r->p38);
            func_000016C4(r->p14);
            bzero(r, 0x3C);
            return;
        }
    }
}

void func_002A2350(s32 id, s32 kind) {
    Rec2AFree(id, kind);
}

static Rec2A *func_002A2458(s32 id, s32 kind) {
    Rec2A *r = g_cutscene_pose_dir;
    s32 i = 39;
    s32 *tbl;
    u32 *hdr;
    u32 a;
    u32 b;
    u8 *m;
    while (1) {
        if (r->id == 0) {
            break;
        }
        r++;
        if (i-- == 0) {
            break;
        }
    }
    r->id = id;
    tbl = func_00001330(D_8009DAF4(0x109F95E));
    D_8009DBB8(tbl, 0x109F95E);
    r->chunk = tbl[r->id - 1];
    r->p08 = func_00001330(D_8009DAF4(r->chunk));
    D_8009DBB8(r->p08, r->chunk);
    func_000016C4(tbl);
    r->w2C = D_8009DD38(r->p08[0]);
    r->w28 = D_8009DD38(r->p08[1]);
    hdr = D_8009DD38(r->p08[2]);
    r->p38 = D_8009DD38(r->p08[3]);
    r->kind = kind;
    r->n = hdr[0];
    b = (r->n + 7) & ~7;
    a = (r->n * 4 + 7) & ~7;
    m = func_00001330(b * 3 + a);
    r->p14 = m;
    r->list = (void **)m;
    r->w30 = m + a;
    r->p24 = m + a + b;
    r->p34 = m + a + b + b;
    r->age = func_00001330(a);
    bzero(r->age, a);
    bzero(r->list, a);
    bzero(r->p24, b);
    bcopy(hdr + 8, r->w30, r->n);
    bcopy((u8 *)hdr + hdr[7], r->p34, r->n);
    func_000016C4(hdr);
    return r;
}

u8 *func_002A2610(s32 id, s32 kind)
{
  Rec2A *r = g_cutscene_pose_dir;
  s32 i;
  for (i = 40; (i--) != 0; r++)
  {
    if ((r->id == id) && (r->kind == kind))
    {
      return r->w2C;
    }
  }
  r = func_002A2458(id, kind);
  return r->w2C;
}

u8 *cutscene_resolve_pose_program_table(s32 id, s32 kind)
{
  Rec2A *r = g_cutscene_pose_dir;
  s32 i;
  for (i = 40; (i--) != 0; r++)
  {
    if ((r->id == id) && (r->kind == kind))
    {
      return r->w28;
    }
  }
  r = func_002A2458(id, kind);
  return r->w28;
}

u8 func_002A26D8(s32 id, s32 k) {
    Rec2A *r = g_cutscene_pose_dir;
    s32 i;
    for (i = 40; i-- != 0; r++) {
        if (r->id == id) {
            return r->w30[k];
        }
    }
    return 0;
}

void *func_002A2718(s32 id, u32 *idx, u8 *outPal, s32 side, u8 kind) {
    u32 n = *idx;
    u32 i;
    Rec2A *r;
    u8 *raw;
    u8 *img;
    u8 *pal;
    void *res;
    s32 flag;
    u32 size;
    for (i = 0; i < 40; i++) {
        r = &g_cutscene_pose_dir[i];
        if (r->id != id || r->kind != kind) {
            continue;
        }
        if (r->list[n] == ((void *)0)) {
            raw = resource_alloc_tree_scan(D_8009DAF4(r->p08[n + 4]));
            D_8009DBB8(raw, r->p08[n + 4]);
            img = resource_alloc_tree_scan(func_0000ABE0(raw));
            func_0000A510(img, raw);
            func_000016C4(raw);
            if (*(u16 *)img == 0x5554) {
                flag = 0;
                pal = (u8 *)r->p38 + (r->p34[n] << 9);
                if (g_cutscene_scene_manager->grid != ((void *)0) &&
                    (*(s16 *)((u8 *)(g_cutscene_scene_manager->grid) + (4))) != side) {
                    flag = D_801C2304() & 1;
                }
                if (g_cutscene_scene_manager->field_1CA4 != ((void *)0)) {
                    flag &= -(*(u8 *)(g_cutscene_scene_manager->field_1CA4) != 3);
                }
                res = D_801C15E0(img, kind < img[2] ? kind : 0, pal, r->p24 + n, flag);
                func_000016C4(img);
            } else if (*(u16 *)(res = img) == 0x3634) {
                size = D_801BE9A8(((u8 *)res)[3], *(u16 *)((u8 *)res + 4)) * *(u16 *)((u8 *)res + 6) + 8;
                res = func_00001330(size);
                memcpy_aligned(res, img, size);
            } else {
                goto done;
            }
            r->list[n] = res;
        }
    done:
        if (outPal != ((void *)0)) {
            *outPal = r->p24[n];
        }
        r->age[n] = 0;
        return r->list[n];
    }
    return ((void *)0);
}

void func_002A2964(s32 id, s32 w, s32 kind) {
    u32 i;
    u8 *u;
    func_00019e10();
    for (i = 0; i < 28; i++) {
        u = (u8 *)g_cutscene_scene_manager->actors[i];
        if (u != ((void *)0) && (*(s32 *)((u8 *)(u) + (0xE8))) == id && kind == u[0x146] && w != (*(s32 *)((u8 *)(u) + (0xE4)))) {
            break;
        }
    }
    if (i == 28) {
        Rec2AFree(id, kind);
    }
}

void func_002A2AD0(void) {
    Rec2A *r;
    u32 i;
    u32 k;
    if (g_cutscene_pose_dir == ((void *)0)) {
        return;
    }
    for (i = 0; i < 40; i++) {
        r = &g_cutscene_pose_dir[i];
        for (k = 0; k < g_cutscene_pose_dir[i].n; k++) {
            if (r->list[k] != ((void *)0)) {
                r->age[k]++;
                if (r->age[k] >= 3) {
                    func_000016C4(r->list[k]);
                    r->list[k] = ((void *)0);
                }
            }
        }
    }
}

void func_002A2BC8(void) {
    Rec2A *r;
    u32 i;
    u32 k;
    if (g_cutscene_pose_dir == ((void *)0)) {
        return;
    }
    for (i = 0; i < 40; i++) {
        r = &g_cutscene_pose_dir[i];
        for (k = 0; k < g_cutscene_pose_dir[i].n; k++) {
            if (r->list[k] != ((void *)0)) {
                D_801BFBA0(r->list[k]);
            }
        }
    }
}

void func_002A2C78(void) {
    s16 side = (*(s16 *)((u8 *)(g_cutscene_scene_manager->grid) + (4)));
    u8 *u;
    Rec2A *r;
    s32 id;
    s32 kind;
    u32 i;
    u32 k;
    if (side == -1) {
        return;
    }
    u = (u8 *)g_cutscene_scene_manager->actors[side];
    if (u == ((void *)0)) {
        return;
    }
    id = (*(s32 *)((u8 *)(u) + (0xE8)));
    kind = u[0x146];
    if (g_cutscene_pose_dir == ((void *)0)) {
        return;
    }
    r = g_cutscene_pose_dir;
    for (i = 0; i < 40; r++, i++) {
        if (r->id == id && r->kind == kind) {
            for (k = 0; k < r->n; k++) {
                if (r->list[k] != ((void *)0)) {
                    func_000016C4(r->list[k]);
                    r->list[k] = ((void *)0);
                }
            }
            func_000016C4(r->age);
            func_000016C4(r->p08);
            func_000016C4(r->w2C);
            func_000016C4(r->w28);
            func_000016C4(r->p38);
            func_000016C4(r->p14);
            bzero(r, 0x3C);
            return;
        }
    }
}

void func_002A2DB0(void) {
    u8 i;
    u8 *o;
    func_00019e10();
    for (i = 0; i < 28; i++) {
        o = (u8 *)g_cutscene_scene_manager->actors[i];
        if (o != ((void *)0)) {
            Rec2AFree((*(s32 *)((u8 *)(o) + (0xE8))), o[0x146]);
        }
    }
    for (i = 0; i < 30; i++) {
        o = (u8 *)g_cutscene_scene_manager->edge_records[i];
        if (o != ((void *)0)) {
            Rec2AFree((*(s32 *)((u8 *)(o) + (0x30))), o[0x4C]);
        }
    }
}
