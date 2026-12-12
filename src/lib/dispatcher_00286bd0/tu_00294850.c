#include "common/types.h"
#include "game/boot_memory_copy.h"
#include "game/cutscene_panels.h"
#include "game/resource_arena.h"
#include "game/clock420.h"
#include "common/ob64_runtime_strings.h"
#include "game/cutscene_panel_timestamp.h"
#include "game/ovl14_names.h"
#include "game/ovl02_dialogue.h"
#include "common/bcopy.h"

typedef PanelSlot PtrTbl28;

typedef Panel Win28;

extern Clock420 D_80196A28;
extern u8 D_80196A2A;
extern u8 D_80196A2B;

static signed char *D_8023E0B0[10] = {
    (signed char *)0x8023E300, (signed char *)0x8023E2FC, (signed char *)0x8023E2F8,
    (signed char *)0x8023E2F4, (signed char *)0x8023E2F0, (signed char *)0x8023E2EC,
    (signed char *)0x8023E2E8, (signed char *)0x8023E2E4, (signed char *)0x8023E2E0,
    (signed char *)0x8023E2DC,
};
static signed char *D_8023E0D8 = (signed char *)0x8023E2D8;

extern s8 *D_8023E060[];

static const char D_8023E304[28] = "   {C2}%s{X81}%2d{C0} %4d";
static const char D_8023E320[24] = "   {C2}%s{X81}%2d{C0}";
static const char D_8023E338[8] = "%s %4d.";
static const char D_8023E340[20] = "{C2}%s {X54}%4d{C0}";
static const char D_8023E354[12] = "{C2}%s{C0}";
static const char D_8023E360[16] = "   %2d{X40}%s";
static const char D_8023E370[8] = "{X40}%s";
static const char D_8023E378[20] = " %s %4d    %s %2d";
static const char D_8023E38C[8] = "{X%d}";
static const char D_8023E394[8] = "\"%s\"";

extern signed char D_8023E0A0[];
extern u8 D_8023E0DC[];
extern s8 D_8023E040[];
extern s8 D_80196A58[];

extern void *cutscene_load_archive_entry(s32 id, s32 mode);
extern void bzero(void *dst, s32 bytes);
extern void *resource_free(void *ptr);
extern u32 resource_read_header_size(u32 key);
extern void *resource_dma_read(void *buffer, u32 key);
extern u32 func_8007A7E0(const u8 *source);
extern void *resource_alloc(u32 bytes);
extern u32 boot_lzss_decompress(u8 *destination, const u8 *source);
extern s32 func_0028a814(s16 index);
void *func_00001330(unsigned int size);
extern s32 sprintf(char *destination, const char *format, ...);
extern int strlen(const signed char *text);
int func_000238B0(char *, const char *, ...);
extern u16 func_0004f3c8(s8 *text);
extern void *cutscene_find_character_by_class(s32 class_id);
extern s16 func_0028a8c4(s16 id);
u16 D_801794C8(signed char *s);
void *func_000016C4(void *ptr);
u8 *D_80227A18(s32 id, s32 n);
s32 func_0028abfc(s32 id);
extern u8 *func_00296CE0(s16);
extern unsigned char *func_8009C550(unsigned char *destination, const unsigned char *source);
extern u8 *func_8009C620(u8 *, const u8 *);

static s32 func_002962D8(s32 n, signed char *str, signed char *p);

void func_00294850(u8 *dst, u16 paragraph, u8 mode) {
    s16 wanted;
    u8 *message;
    s32 start;
    s32 count;
    s32 offset;

    wanted = paragraph & 255;
    message = cutscene_load_archive_entry(0x018855FE, mode);
    count = 0;
    start = 0;
    for (offset = 0; offset < 0x0FFFFFFF; offset++) {
        if (message[offset] == '\r' && message[offset + 1] == '\n' &&
            message[offset + 2] == '\r' && message[offset + 3] == '\n') {
            count++;
            if ((u16)wanted == count) {
                s32 length = offset - start;
                bzero(dst, length + 2);
                memcpy_aligned(dst, message + start, length);
                break;
            }
            start = offset + 4;
        }
    }
    resource_free(message);
}

void *func_00294940(s32 entry, u16 *count, PanelSlot *slot) {
    u8 row_indices[256];
    u32 *archive = resource_alloc_tree_scan(resource_read_header_size(0x018855FE));
    s32 offset;
    s32 length;
    u8 *compressed;
    u8 *text;
    s16 rows = 1;
    s16 line = 1;

    resource_dma_read(archive, 0x018855FE);
    offset = archive[entry];
    length = resource_read_header_size(offset);
    resource_free(archive);
    compressed = resource_alloc_tree_scan(length);
    resource_dma_read(compressed, offset);
    length = func_8007A7E0(compressed);
    text = resource_alloc(length);
    boot_lzss_decompress(text, compressed);
    resource_free(compressed);
    slot->field04 = resource_alloc(0x1F40);
    ((u8 **)slot->field04)[0] = text;
    row_indices[0] = 0;
    for (offset = 0; offset < length; offset++) {
        u8 *p = text + offset;
        if (p[0] == 13 && p[1] == 10 && p[2] == 13 && p[3] == 10) {
            p[0] = 0;
            row_indices[rows] = line;
            break;
        }
        if (p[0] == 13 && p[1] == 10) {
            p[0] = 0;
            if ((u8)func_0028a814(line - 1) == 0 && entry != 1) {
                ((u8 **)slot->field04)[rows] = 0;
            } else {
                ((u8 **)slot->field04)[rows] = text + (offset + 2);
                row_indices[rows] = line;
                rows++;
            }
            line++;
        }
    }
    *count = rows;
    slot->field10 = resource_alloc(rows + 2);
    memcpy_aligned(slot->field10, row_indices, rows);
    return text;
}

void func_00294B8C(PanelContent *o, u16 idx, PtrTbl28 *t) {
    u8 *src = ((u8 **)t->field04)[idx];
    s16 n = o->field5F4;
    s32 i;
    bzero(o, 0x500);
    memcpy_aligned(o, src, 0x500);
    for (i = 0; i < n; i++) {
        o->rows[i] = o->text + (((u8 **)t->field04)[idx + i] - ((u8 **)t->field04)[idx]);
    }
}

void *func_00294C54(s32 entry, s32 paragraph, u16 *count, PanelSlot *slot) {
    s16 line_count;
    s32 start;
    s32 section;
    u8 *message = cutscene_load_archive_entry(0x018855FE, entry);
    u8 *text;
    s32 offset;

    line_count = 1;
    start = 0;
    section = 0;
    slot->field04 = resource_alloc(0x1F40);
    text = resource_alloc(0x500);
    bzero(text, 0x500);
    ((u8 **)slot->field04)[0] = text;
    for (offset = 0; offset < 0x0FFFFFFF; offset++) {
        if (message[offset] == '\r' && message[offset + 1] == '\n' &&
            message[offset + 2] == '\r' && message[offset + 3] == '\n') {
            section++;
            if (paragraph == section) {
                start = offset + 4;
            } else if (paragraph + 1 == section) {
                memcpy_aligned(text, message + start, offset - start);
                break;
            }
            offset += 3;
        } else if (message[offset] == '\r' && message[offset + 1] == '\n') {
            if (paragraph == section) {
                message[offset] = 0x81;
                message[offset + 1] = 0x97;
                ((u8 **)slot->field04)[line_count] = text + ((long long)offset - (long long)(start - 2));
                line_count++;
            }
            offset++;
        }
    }
    *count = line_count;
    resource_free(message);
    return text;
}

void func_00294E04(void *p) {
    s32 h;
    s32 m;
    s32 s;
    if (D_80196A28.hours >= 100) {
        h = 99;
        m = 59;
        s = 59;
    } else {
        h = D_80196A28.hours;
        m = D_80196A2A;
        s = D_80196A2B;
    }
    *(u8 *)p = 0;
    func_0002C950(p, (const unsigned char *)D_8023E0B0[h / 10]);
    strcat_0002ca20(p, (const unsigned char *)D_8023E0B0[h % 10]);
    strcat_0002ca20(p, (const unsigned char *)D_8023E0D8);
    strcat_0002ca20(p, (const unsigned char *)D_8023E0B0[m / 10]);
    strcat_0002ca20(p, (const unsigned char *)D_8023E0B0[m % 10]);
    strcat_0002ca20(p, (const unsigned char *)D_8023E0D8);
    strcat_0002ca20(p, (const unsigned char *)D_8023E0B0[s / 10]);
    strcat_0002ca20(p, (const unsigned char *)D_8023E0B0[s % 10]);
}

void *func_00294FAC(void) {
    void *p = func_00001330(0x500);
    bzero(p, 0x500);
    func_00294E04(p);
    return p;
}

s16 func_00294FEC(s32 n) {
    s32 g = 0;
    u8 mid = 0;
    u16 hi = 0;
    s32 i;
    TimeStamp *t;
    for (i = 0; i < 121; i++) {
        t = func_0028ab74(i);
        if (t == ((void *)0)) {
            break;
        }
        if (hi != t->hi) {
            hi = t->hi;
            mid = t->mid;
            g++;
        } else if (mid != t->mid) {
            g++;
            mid = t->mid;
        }
        if (n == g - 1) {
            return i;
        }
    }
    return g;
}

static inline s16 group_start(s32 section) {
    s32 group = 0;
    u8 mid = 0;
    u16 hi = 0;
    s32 index;
    TimeStamp *stamp;

    for (index = 0; index < 121; index++) {
        stamp = func_0028ab74(index);
        if (stamp == 0) {
            break;
        }
        if (hi != stamp->hi) {
            hi = stamp->hi;
            mid = stamp->mid;
            group++;
        } else if (mid != stamp->mid) {
            group++;
            mid = stamp->mid;
        }
        if (section == group - 1) {
            return index;
        }
    }
    return group;
}

s16 func_002950A0(PanelContent *content, s32 section, PanelSlot *slot) {
    s8 buffer[100];
    s32 last_hi = 0;
    s32 last_mid = 1;
    s32 offset = 0;
    u8 *text = slot->field08;
    s32 index;
    s32 first;
    s32 rows;
    s32 has_room;
    TimeStamp *stamp;

    bzero(text, 0x500);
    bzero(content->text, 0x500);
    first = group_start(section);
    if (first > 0) {
        last_hi = func_0028ab74(first - 1)->hi;
    }
    index = 0;
    rows = 0;
    do {
        bzero(buffer, sizeof(buffer));
        stamp = func_0028ab74(first + index);
        if (!stamp) {
            break;
        }
        if (last_hi != stamp->hi) {
            last_mid = stamp->mid;
            last_hi = stamp->hi;
            sprintf((char *)buffer, D_8023E304, D_8023E060[last_mid], last_mid, last_hi);
        } else if (last_mid != stamp->mid) {
            sprintf((char *)buffer, D_8023E320, D_8023E060[stamp->mid], stamp->mid);
            last_mid = stamp->mid;
        } else {
            has_room = rows < 5;
            goto next_stamp;
        }
        ((u8 **)slot->field04)[rows] = text + offset;
        content->rows[rows] = content->text + offset;
        strcpy_0002c950((unsigned char *)text + offset, (const unsigned char *)buffer);
        offset += strlen(buffer);
        offset += 2;
        rows++;
        /* The KMC barrier keeps the row limit check in the branch that appends text. */
        do {
            has_room = rows < 5;
        } while (0);
next_stamp:
        index++;
    } while (has_room);
    memcpy_aligned(content->text, text, offset);
    return rows;
}

PanelContent *func_002952D4(PanelContent *w, s32 n) {
    signed char buf[0x64];
    TimeStamp *e;
    bzero(w, 0x500);
    e = func_0028ab74(group_start(n));
    bzero(buf, 0x64);
    func_000238B0((char *)buf, D_8023E338, D_8023E0A0, e->hi);
    (*(u8 * *)((u8 *)(w) + (0x530))) = (u8 *)w;
    func_0002C950((unsigned char *)w, (const unsigned char *)buf);
    return w;
}

s16 func_002953E0(s32 line) {
    s32 k = 0;
    u8 lastB = 0;
    u16 lastH = 0;
    s32 i;
    u8 *e;
    for (i = 0; i < 121; i++) {
        e = (u8 *)func_0028ab74(i);
        if (e == ((void *)0)) {
            break;
        }
        if (lastH != *(u16 *)(e + 2)) {
            lastB = e[4];
            if (line == k) {
                return i;
            }
            lastH = *(u16 *)(e + 2);
            k++;
        } else if (lastB != e[4]) {
            if (line == k) {
                return i;
            }
            k++;
            lastB = e[4];
        }
        if (line == k) {
            return i;
        }
        k++;
    }
    return k;
}

s32 func_002954B0(s32 n) {
    s32 g = 0;
    u8 mid = 0;
    u16 hi = 0;
    s32 r = 0;
    s32 i;
    TimeStamp *t;
    for (i = 0; i < 121; i++) {
        t = func_0028ab74(i);
        if (t == ((void *)0)) {
            break;
        }
        if (hi != t->hi) {
            hi = t->hi;
            mid = t->mid;
            g++;
            r++;
        } else if (mid != t->mid) {
            g++;
            r++;
            mid = t->mid;
        }
        if (n + 1 == g) {
            break;
        }
        r++;
    }
    /* The caller consumes the complete sign-extended result. */
    return (s16)r;
}

s32 func_00295574(s32 n) {
    s32 k = 0;
    u8 mid = 0;
    u16 hi = 0;
    s32 i;
    TimeStamp *t;
    for (i = 0; i < 121; i++) {
        t = func_0028ab74(i);
        if (t == ((void *)0)) {
            return 0;
        }
        if (hi != t->hi) {
            mid = t->mid;
            hi = t->hi;
            if (n == k) {
                return 1;
            }
            k++;
        } else if (mid != t->mid) {
            if (n == k) {
                return 1;
            }
            k++;
            mid = t->mid;
        }
        if (n == k) {
            return 0;
        }
        k++;
    }
    return 0;
}

s32 func_00295630(s32 n) {
    s32 k = 0;
    u8 mid = 0;
    u16 hi = 0;
    s32 i;
    TimeStamp *t;
    for (i = 0; i < 121; i++) {
        t = func_0028ab74(i);
        if (t == ((void *)0)) {
            return 0;
        }
        if (hi != t->hi) {
            mid = t->mid;
            hi = t->hi;
            if (n == k) {
                return 0;
            }
            k++;
            if (n == k) {
            last:
                return 1;
            }
        } else {
            if (mid != t->mid) {
                if (n == k) {
                    return 0;
                }
                k++;
                mid = t->mid;
                if (n == k) {
                    goto last;
                }
            }
            if (n == k) {
                return 0;
            }
        }
        k++;
    }
    return 0;
}

static inline s16 first_stamp_for_line(s32 line) {
    s32 row = 0;
    u8 last_mid = 0;
    u16 last_hi = 0;
    s32 index;
    TimeStamp *record;

    for (index = 0; index < 121; index++) {
        record = func_0028ab74(index);
        if (record == 0) {
            break;
        }
        if (last_hi != record->hi) {
            last_mid = record->mid;
            last_hi = record->hi;
            if (line == row) {
                return index;
            }
            row++;
        } else if (last_mid != record->mid) {
            if (line == row) {
                return index;
            }
            row++;
            last_mid = record->mid;
        }
        if (line == row) {
            return index;
        }
        row++;
    }
    return row;
}

static inline s32 line_is_heading(s32 line) {
    s32 row = 0;
    u8 mid = 0;
    u16 hi = 0;
    s32 index;
    TimeStamp *stamp;

    for (index = 0; index < 121; index++, row++) {
        stamp = func_0028ab74(index);
        if (stamp == 0) {
            return 0;
        }
        if (hi != stamp->hi) {
            mid = stamp->mid;
            hi = stamp->hi;
            if (line == row) {
                break;
            }
            row++;
            if (line == row) {
                return 1;
            }
            continue;
        }
        if (mid != stamp->mid) {
            if (line == row) {
                break;
            }
            row++;
            if (line == row) {
                return 1;
            }
            mid = stamp->mid;
        }
        if (line == row) {
            return 0;
        }
    }
    return 0;
}

s16 func_002956F8(PanelContent *content, s32 line, PanelSlot *slot) {
    s8 buffer[100];
    s32 last_hi = 0;
    s32 last_mid = 1;
    s32 last_lo = 0;
    s32 offset = 0;
    s32 first;
    s32 started;
    s32 index;
    s32 rows;
    TimeStamp *stamp;
    s8 *title;
    u8 *row_base;

    bzero(content->text, 0x500);
    first = first_stamp_for_line(line);
    if (first > 0) {
        stamp = func_0028ab74(first - 1);
        last_hi = stamp->hi;
        last_mid = stamp->mid;
        last_lo = stamp->lo;
    }
    index = 0;
    rows = 0;
    started = 0;
    row_base = (u8 *)content;
    do {
        bzero(buffer, sizeof(buffer));
        stamp = func_0028ab74(first + index);
        if (!stamp) {
            break;
        }
        title = ((s8 **)slot->field04)[stamp->unk00[0]];
        if (last_hi != stamp->hi) {
            last_hi = stamp->hi;
            last_mid = stamp->mid;
            last_lo = 0;
            sprintf((char *)buffer, D_8023E340, D_8023E060[last_mid], last_hi);
            index--;
        } else if (last_mid != stamp->mid) {
            last_mid = stamp->mid;
            last_lo = 0;
            sprintf((char *)buffer, D_8023E354, D_8023E060[last_mid]);
            index--;
        } else if (last_lo != stamp->lo) {
            last_lo = stamp->lo;
            sprintf((char *)buffer, D_8023E360, last_lo, title);
        } else {
            sprintf((char *)buffer, D_8023E370, title);
        }
        if ((rows == 0) & (started == 0)) {
            s32 heading = line_is_heading(line);
            if (heading != 1) {
                goto copy_record;
            }
            started = 1;
        } else {
copy_record:
            *(u8 **)(row_base + (u32)&((PanelContent *)0)->rows[0]) = content->text + offset;
            strcpy_0002c950((unsigned char *)content->text + offset, (const unsigned char *)buffer);
            offset += strlen(buffer);
            offset += 2;
            row_base += sizeof(content->rows[0]);
            rows++;
        }
        index++;
    } while (rows < 8);
    return rows;
}

PanelContent *func_00295A54(PanelContent *w, s32 line) {
    signed char buf[0x64];
    TimeStamp *e;
    bzero(w, 0x500);
    e = func_0028ab74(first_stamp_for_line(line));
    bzero(buf, 0x64);
    func_000238B0((char *)buf, D_8023E378, D_8023E0A0, e->hi, D_8023E060[e->mid], e->lo);
    (*(u8 * *)((u8 *)(w) + (0x530))) = (u8 *)w;
    func_0002C950((unsigned char *)w, (const unsigned char *)buf);
    return w;
}

PanelContent *func_00295B9C(PanelContent *content, s32 line) {
    s8 buffer[100];
    TimeStamp *stamp;
    s32 width;
    s32 offset;
    s32 selected;
    s32 row = 0;
    u8 last_mid = 0;
    u16 last_hi = 0;
    s32 index;
    TimeStamp *record;

    for (index = 0; index < 121; index++) {
        record = func_0028ab74(index);
        if (record == 0) {
            break;
        }
        if (last_hi != record->hi) {
            last_mid = record->mid;
            last_hi = record->hi;
            if (line == row) {
                goto matched;
            }
            row++;
        } else if (last_mid != record->mid) {
            if (line == row) {
                goto matched;
            }
            row++;
            last_mid = record->mid;
        }
        if (line == row) {
            selected = index;
            goto use_stamp;
        }
        row++;
    }
    selected = row;
use_stamp:
    stamp = func_0028ab74(selected);
    bzero(content->text, sizeof(content->text));
    bzero(buffer, sizeof(buffer));
    sprintf((char *)buffer, D_8023E378, D_8023E0A0, stamp->hi, D_8023E060[stamp->mid], stamp->lo);
    content->rows[0] = content->text;
    strcpy_0002c950((unsigned char *)content->text, (const unsigned char *)buffer);
    offset = strlen((s8 *)content->text) + 1;
    bzero(buffer, sizeof(buffer));
    width = func_0004f3c8((s8 *)g_cutscene_panel_params->field24);
    width = (242 - width) / 2;
    if (width > 0) {
        goto center_title;
    }
    goto append_title;

matched:
    selected = index;
    goto use_stamp;

center_title:
    sprintf((char *)buffer, D_8023E38C, width);
append_title:
    sprintf((char *)buffer + strlen(buffer), D_8023E394, g_cutscene_panel_params->field24);
    content->rows[1] = content->text + offset;
    strcpy_0002c950((unsigned char *)content->text + offset, (const unsigned char *)buffer);
    return content;
}

void func_00295D70(s32 n, signed char *out) {
    signed char buf[20];
    u8 *d = D_8023E0DC;
    s32 i;
    s32 q;
    for (i = 0; i < 20; i++) {
        if (n == 0) {
            out[i] = 0;
            break;
        }
        q = n % 10;
        n /= 10;
        buf[i] = d[q];
    }
    for (n = 0; n < i; n++) {
        *out++ = buf[i - n - 1];
    }
}

#define TEXT_LIMIT 0x500
#define ROWS_OFFSET ((s32)(u32)&((PanelContent *)0)->rows)
#define ROW_SLOT(bias) (*(u8 **)(data + row_offset + (ROWS_OFFSET + (bias))))
#define END_TEXT_LINE() { \
    *cursor = 0; \
    cursor += 2; \
    ROW_SLOT(0) = cursor; \
    row_offset += sizeof(u8 *); \
    row_count++; \
    offset += 2; \
    if (row_count >= 48) { \
        offset = TEXT_LIMIT; \
    } \
}
#define INSERT_TEXT(text) { \
    memcpy_aligned(remaining, cursor + 2, TEXT_LIMIT - offset); \
    strcpy_0002c950((unsigned char *)cursor, (const unsigned char *)(text)); \
    strcat_0002ca20(cursor, (const unsigned char *)remaining); \
}

static inline void write_decimal(s32 value, s8 *buffer) {
    s8 *out;
    u8 *digits;
    s32 number;
    s8 reversed[20];
    s32 count;
    s32 digit;

    out = buffer;
    digits = D_8023E0DC;
    number = value;
    for (count = 0; count < 20; count++) {
        if (number == 0) {
            out[count] = 0;
            break;
        }
        digit = number % 10;
        number /= 10;
        reversed[count] = digits[digit];
    }
    for (number = 0; number < count; number++) {
        out[number] = reversed[count - number - 1];
    }
}

u8 func_00295E20(u8 mode, u8 *data, s16 id) {
    PanelContent *content = (PanelContent *)data;
    s8 remaining[TEXT_LIMIT];
    s8 digits[16];
    u8 *cursor = data;
    s8 *name;
    u8 *next;
    u8 line_action;
    s32 row_offset;
    s32 row_count;
    s32 offset;

    row_count = 1;
    row_offset = sizeof(u8 *);
    offset = 0;
    content->rows[0] = data;
    while (offset < TEXT_LIMIT) {
        s32 code = cursor[1] | (cursor[0] << 8);
        switch (code) {
        case 0:
            offset = TEXT_LIMIT;
            break;
        case 0x8197:
            END_TEXT_LINE();
            break;
        case 0x0D0A:
            END_TEXT_LINE();
            break;
        case 0x83C4:
            name = cutscene_find_character_by_class(0x51);
            if (!name) {
                name = cutscene_find_character_by_class(0x52);
            }
            if (!name) {
                name = cutscene_find_character_by_class(0x53);
            }
            if (name) {
                INSERT_TEXT(name);
            }
            break;
        case 0x83C3:
            name = D_80196A58;
            if (name) {
                INSERT_TEXT(name);
            }
            break;
        case 0x814F: {
            s32 row;
            PanelParameters *params;

            *cursor++ = 0;
            row = row_count;
            while (row_count % 7 != 0) {
                row_count++;
                content->rows[row] = cursor;
                row++;
                row_offset += sizeof(u8 *);
            }
            *cursor++ = 0;
            strcpy_0002c950((unsigned char *)cursor, (const unsigned char *)D_8023E040);
            params = g_cutscene_panel_params;
            ROW_SLOT(-(s32)sizeof(u8 *)) = cursor;
            offset = TEXT_LIMIT;
            params->field64 = 1;
            break;
        }
        case 0x81E3: {
            s32 number = func_0028a8c4(id);
            if (number >= 100) {
                number = 99;
            }
            memset_00023780(digits, sizeof(digits));
            write_decimal(number, digits);
            INSERT_TEXT(digits);
            break;
        }
        default:
            if (*cursor == '{') {
                u8 *delimiter;
                s32 count;

                delimiter = cursor + 1;
                count = 0;
                while (*delimiter != '}') {
                    delimiter++;
                    count++;
                }
                cursor += count + 2;
                offset += 2 + count;
            } else {
                line_action = 1;
                if (func_00051450(*cursor)) {
                    next = cursor + 2;
                } else {
                    next = cursor + 1;
                }
                if (((row_count < 4) & ((u8)mode == 1)) &&
                    func_002962D8(18, (s8 *)ROW_SLOT(-(s32)sizeof(u8 *)), (s8 *)next)) {
                    line_action = 2;
                } else if (func_002962D8(23, (s8 *)ROW_SLOT(-(s32)sizeof(u8 *)), (s8 *)next)) {
                    line_action = 2;
                }
                if (line_action == 2) {
                    strcpy_0002c950((unsigned char *)remaining, (const unsigned char *)cursor);
                    *cursor++ = 0;
                    strcpy_0002c950((unsigned char *)cursor, (const unsigned char *)remaining);
                    ROW_SLOT(0) = cursor;
                    row_offset += sizeof(u8 *);
                    row_count++;
                    offset++;
                    if (row_count >= 48) {
                        offset = TEXT_LIMIT;
                    }
                } else if (func_00051450(*cursor)) {
                    cursor += 2;
                    offset += 2;
                } else {
                    cursor++;
                    offset++;
                }
            }
        }
    }
    return (u8)row_count;
}

#undef TEXT_LIMIT
#undef ROWS_OFFSET
#undef ROW_SLOT
#undef END_TEXT_LINE
#undef INSERT_TEXT

static s32 func_002962D8(s32 n, signed char *str, signed char *p) {
    u8 saved = *p;
    s32 w;
    s32 len;
    *p = 0;
    len = strlen(str);
    w = 0;
    if (len != 0) {
        w = D_801794C8(str);
    }
    *p = saved;
    if (len != 0) {
        return n * 11 < w;
    }
    return 0;
}

PanelContent *func_0029636C(Panel *o, s32 mode) {
    u8 buf[0x500];
    u8 *bp;
    u8 *t;
    u8 *e;
    u16 n;
    u8 *msg;
    s32 start;
    s32 k;
    s32 i;
    {
        u8 *w = func_00001330(0x604);
        (*(u8 * *)((u8 *)(o) + (0xD0))) = w;
        bzero(w, 0x604);
    }
    bzero(buf, 0x500);
    t = (*(u8 * *)((u8 *)(o) + (0xD0)));
    t[0x5F3] = 0x3F;
    t[0x5F6] = 0x11;
    t[0x5F0] = 0;
    t[0x5FE] = 2;
    {
        u8 *d = (u8 *)g_cutscene_panel_position_state;
        (*(s32 *)((u8 *)(t) + (0x600))) = mode;
        e = ((u8 **)d)[d[0x23D]];
    }
    bp = buf;
    start = 0;
    n = func_0028abfc(e[0x2D]) & 0xFF;
    msg = D_80227A18(0x018855FE, 2);
    k = 0;
    for (i = 0; i < 0x0FFFFFFF; i++) {
        if (msg[i] == '\r' && msg[i + 1] == '\n' && msg[i + 2] == '\r' && msg[i + 3] == '\n') {
            k++;
            if (n == k) {
                s32 len = i - start;
                bzero(bp, len + 2);
                memcpy_aligned(bp, msg + start, len);
                break;
            }
            start = i + 4;
        }
    }
    func_000016C4(msg);
    bcopy((s32 *)buf, t, 0x500);
    o->field25 = 1;
    t[0x5F4] = 1;
    t[0x5F5] = func_00295E20(1, t, (*(s16 *)((u8 *)(e) + (0x2C))));
    return (PanelContent *)t;
}

PanelContent *cutscene_panel_load_content(Panel *panel, s32 key)
{
    u8 scratch[0x500];
    PanelContent *content;
    u8 *archive;
    u8 *scan;
    u8 *buffer;
    s32 offset;
    s32 start;
    u16 section;
    s32 seen;
    u32 kind = (u32)key >> 16;
    s32 rows;
    s32 index;
    u8 *rowCursor;
    s32 stopMarker;
    s32 newlineMarker;
    s32 initialFlag;

    panel->content = resource_alloc(sizeof(PanelContent));
    bzero(panel->content, sizeof(PanelContent));
    bzero(scratch, sizeof(scratch));
    buffer = scratch;
    section = key & 0xFF;
    content = panel->content;
    /* Write the key first to reproduce KMC's scheduling before the archive call. */
    content->key = key;
    content->field5F3 = 0x3F;
    content->field5F0 = 0;
    content->field5FE = 2;
    archive = cutscene_load_archive_entry(0x018855FE, 0);
    start = 0;
    seen = 0;
    offset = 0;
    do {
        u8 *cursor = archive + offset;
        u8 cr = cursor[0];
        u8 lf;

        if (cr == 13 && (lf = cursor[1], lf == 10) && cursor[2] == cr && cursor[3] == lf) {
            seen++;
            if (section == seen) {
                goto found;
            }
            start = offset + 4;
        }
    } while (++offset <= 0x0FFFFFFE);

release:
    resource_free(archive);

    if ((kind << 16) == 0x20000) {
        goto alternate;
    }
    goto fill;

found:
    {
        u8 *destination = buffer;
        s32 length = offset - start;

        bzero(destination, length + 2);
        func_80080998(destination, archive + start, length);
    }
    goto release;

alternate:
    content->field5F0 = 6;
fill:
    bcopy(scratch, content->text, 0x500);

    /* The last two-byte lookahead can reach offset 0x500 in the content object. */
    scan = (u8 *)content;
    rows = 1;
    index = 0;
    stopMarker = 0x818F;
    newlineMarker = 0x8197;
    initialFlag = 1;
    rowCursor = (u8 *)content + 4;
    content->rows[0] = scan;
    panel->field25 = 1;
    content->field5F4 = 1;
    do {
        s32 marker = scan[1] | (scan[0] << 8);

        if (marker == stopMarker) {
            goto control;
        }
        if (marker != newlineMarker) {
            goto normal;
        }
        {
            scan[0] = 0;
            scan += 2;
            *(u8 **)(rowCursor + 0x530) = scan;
            rowCursor += 4;
            panel->field25++;
            rows++;
            content->field5F4++;
            index += 2;
            if (rows >= 48) {
                index = 0x500;
            }
            goto scan_next;
        }

control:
        scan[0] = 0;
        scan += 2;
        index += 2;
        content->field5F7 = initialFlag;
        panel->field22 = 0;
normal:
        scan++;
        index++;
scan_next:
        ;
    } while (index < 0x500);
    content->field5F5 = rows;
    content->field5F6 = 17;
    return content;
}

PanelContent *cutscene_panel_load_section(Panel *panel, s32 section)
{
    u8 scratch[0x500];
    u8 *buffer;
    PanelContent *content;
    u8 *archive;
    u8 *scan;
    s32 offset;
    s32 seen;
    s32 start;
    s32 rows;
    s32 subjectMarker;
    s32 bufferSize;
    u16 wanted;
    s32 index;
    u8 *rowCursor;
    const u8 *name;

    bzero(scratch, sizeof(scratch));
    buffer = scratch;
    wanted = section & 0xff;
    content = panel->content;
    archive = cutscene_load_archive_entry(0x018855FE, 0);
    seen = 0;
    start = 0;
    offset = 0;
    do {
        u8 *cursor = archive + offset;
        u8 cr = cursor[0];
        u8 lf;

        if (cr == 13 && (lf = cursor[1], lf == 10) && cursor[2] == cr && cursor[3] == lf) {
            seen++;
            if (wanted == seen) {
                u8 *destination = buffer;
                s32 length = offset - start;

                bzero(destination, length + 2);
                func_80080998(destination, archive + start, length);
                break;
            }
            start = offset + 4;
        }
    } while (++offset <= 0x0FFFFFFE);
    resource_free(archive);

    bcopy(scratch, content->text, 0x500);
    /* The last two-byte lookahead can reach offset 0x500 in the content object. */
    scan = (u8 *)content;
    content->rows[0] = scan;
    rows = 1;
    index = 0;
    subjectMarker = 0x878D;
    bufferSize = 0x500;
    rowCursor = (u8 *)content + 4;

    do {
        s32 marker = scan[1] | (scan[0] << 8);

        if (marker == subjectMarker) {
            goto subject;
        }
        if (marker > subjectMarker) {
            goto high_marker;
        }
        if (marker == 0x8197) {
            goto newline;
        }
        scan++;
        goto advance;

high_marker:
        if (marker > 0x878F) {
            goto ordinary;
        }
        goto selected;

subject:
        {
            PanelPositionState *state = g_cutscene_panel_position_state;
            s16 id = state->subjects[state->field23D]->field2C;

            name = func_00296CE0(id);
        }
        func_80080998(scratch, scan + 2, bufferSize - index);
        func_8009C550(scan, name);
        goto append;

selected:
        func_80080998(scratch, scan + 2, bufferSize - index);
        func_8009C550(scan, g_cutscene_panel_params->field24);
append:
        func_8009C620(scan, scratch);
        goto next;

newline:
        scan[0] = 0;
        scan += 2;
        *(u8 **)(rowCursor + 0x530) = scan;
        rowCursor += 4;
        rows++;
        index += 2;
        if (rows >= 48) {
            index = 0x500;
        }
        goto next;
ordinary:
        scan++;
advance:
        index++;
next:
        ;
    } while (index < 0x500);

    panel->field25 = rows;
    content->field5F4 = rows;
    content->field5F5 = rows;
    return content;
}

struct PanelContent *func_002969B0(struct Panel *panel, s32 kind, void *src, unsigned short selection) {
    u8 *o = (u8 *)panel;
    u8 *p;
    (void)selection;
    *(u8 **)(o + 0xD0) = func_00001330(0x604);
    bzero(*(u8 **)(o + 0xD0), 0x604);
    p = *(u8 **)(o + 0xD0);
    p[0x5F3] = 0x3F;
    p[0x5F6] = 0xF;
    *(s32 *)(p + 0x600) = kind;
    p[0x5F0] = 0;
    p[0x5FE] = 2;
    bzero(p, 0x500);
    memcpy_aligned(p, src, 0x500);
    o[0x25] = 0;
    switch ((u32)(kind & 0xFF)) {
        case 13:
            p[0x5F4] = 1;
            break;
        case 12:
        case 18:
            p[0x5F4] = 7;
            break;
    }
    g_cutscene_panel_params->field64 = 0;
    p[0x5F5] = func_00295E20(0, p, 0);
    return (struct PanelContent *)p;
}

PanelContent *func_00296AB4(Panel *panel, s32 key, PanelSlot *slot) {
    PanelContent *content;
    s32 row;
    u32 kind;

    panel->content = resource_alloc(sizeof(PanelContent));
    bzero(panel->content, sizeof(PanelContent));
    /* The KMC barrier keeps the key setup ordered before the byte initializers. */
    do {
        content = panel->content;
        content->key = key;
        kind = (u8)key;
        content->field5F0 = 6;
    } while (0);
    content->field5F3 = 20;
    content->field5F6 = 17;
    content->field5FE = 2;
    content->field5FD = kind;
    switch (kind) {
    case 6:
        slot->field08 = resource_alloc(0x500);
        slot->field04 = resource_alloc(0x1F40);
        content->field5F4 = 5;
        func_002950A0(content, 0, slot);
        break;
    case 11: {
        u8 *text;
        s16 visible;
        content->field5F4 = 7;
        text = *(u8 **)slot->field04;
        visible = content->field5F4;
        bzero(content->text, sizeof(content->text));
        memcpy_aligned(content->text, text, sizeof(content->text));
        for (row = 0; row < visible; row++) {
            u8 **lines = slot->field04;
            content->rows[row] = content->text + (lines[row] - lines[0]);
        }
        break;
    }
    case 16:
        content->field5F4 = 8;
        func_002956F8(content, 0, slot);
        content->field5FC = 1;
        break;
    }
    panel->field25 = 5;
    content->field5F5 = 5;
    content->field5F2 = 0x30;
    return content;
}

PanelContent *cutscene_panel_alloc_content(Win28 *w, s32 a, u8 b) {
    PanelContent *t;
    w->content = t = func_00001330(0x604);
    bzero(t, 0x604);
    t = w->content;
    t->key = a;
    t->field5F3 = 0x3F;
    t->field5F6 = 0xF;
    t->field5F0 = 0;
    t->field5FE = 2;
    bzero(t, 0x500);
    t->field5F4 = b;
    t->field5F5 = b;
    return t;
}
