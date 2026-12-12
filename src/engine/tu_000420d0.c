#include "common/types.h"
#include "game/clock420.h"
#include "game/cutscene_panel_timestamp.h"

typedef struct {
    u16 year;
    u8 month;
    u8 day;
} Date420;

typedef unsigned long long u64;

extern u8 D_80187010[], D_80187000[];
extern u8 D_80186FFF[];
extern Clock420 g_stage_clock_hour;
extern Date420 g_calendar_date;
extern u8 D_80196A34;
extern u8 D_80196A35;
extern u8 D_80196A28[];
extern u8 D_80196A32;
extern u8 D_80196A33;
extern u8 D_80196A36;
extern u16 D_80193678;
extern u8 D_8019367A;
extern u8 D_8019367B;
extern u8 D_801936A7;
extern u8 g_chaos_frame;
extern u8 D_801936AA;
extern u8 D_801936AC;
extern u8 D_801936AD;
extern u8 D_80196AA4;
extern TimeStamp D_80197810[];
/* The clock starts with its 16-bit hour field. */
extern u16 D_80196A2C_hours;
extern u8 g_stage_clock_minute, D_80196A2F;

void bzero(void *p, s32 n);
void *func_0002CD70(void *destination, int value, unsigned int count);
void event_flag_set(int flag, int value);
void func_00025120(u64 t);
u64 osGetTime(void);

static void calendar_reset_play_time(void *p);

inline s32 calendar_is_leap_year(u16 year, u8 era)
{
    s32 r;
    if (era) {
        year += 1748;
    }
    r = 0;
    if ((year % 4 == 0 && year % 100 != 0) || year % 400 == 0) {
        r = 1;
    }
    return r;
}

void calendar_gregorian_to_game_date(Date420 *date)
{
    u8 extra_day = 0;
    s16 days = date->day - 1;
    u8 month;
    if (calendar_is_leap_year(date->year, 0) == 1)
        extra_day = 1;
    date->year -= 1748;
    for (month = 0; month < date->month - 1; ++month) {
        days += D_80187010[month];
        if ((month == 1) && extra_day == 1) ++days;
    }
    for (month = 0; ; ++month) {
        days -= D_80187000[month];
        if ((month == 2) && extra_day == 1) --days;
        if (days < 0) {
            if ((month == 2) && extra_day == 1) ++days;
            days += D_80187000[month];
            break;
        }
    }
    date->month = month + 1;
    date->day = days + 1;
}

void calendar_game_to_gregorian_date(Date420 *date)
{
    u8 extra_day = 0;
    s16 days = date->day - 1;
    u8 month;
    if (calendar_is_leap_year(date->year, 1) == 1)
        extra_day = 1;
    date->year += 1748;
    for (month = 0; month < date->month - 1; ++month) {
        days += D_80187000[month];
        if ((month == 2) && extra_day == 1) ++days;
    }
    for (month = 0; ; ++month) {
        days -= D_80187010[month];
        if ((month == 1) && extra_day == 1) --days;
        if (days < 0) {
            if ((month == 1) && extra_day == 1) ++days;
            days += D_80187010[month];
            break;
        }
    }
    date->month = month + 1;
    date->day = days + 1;
}

inline u8 calendar_increment_clock_second(Clock420 *c, u8 mode)
{
    if (++c->seconds == 60) {
        c->minutes++;
        c->seconds = 0;
        if (c->minutes == 60) {
            c->hours++;
            c->minutes = 0;
            if (mode == 1) {
                if (c->hours == 24) {
                    c->hours = 0;
                    return 1;
                }
            } else if (c->hours == 0xFFFE) {
                c->hours--;
            }
        }
    }
    return 0;
}

s32 calendar_increment_day(Date420 *d)
{
    s32 leap = 0;
    u16 y;
    if (d->day == 25) {
        if (d->month == 15) {
            if (d->year == 999) {
                return 0;
            }
        }
    }
    if (d->month == 3) {
        if (calendar_is_leap_year(d->year, 1) == 1) {
            leap = 1;
        }
    }
    if (++d->day > leap + D_80186FFF[d->month]) {
        d->day = 1;
        if (++d->month >= 16) {
            d->month = 1;
            y = d->year;
            if ((d->year = y + 1) == 999) {
                d->year = y;
            }
        }
    }
    return 0;
}

s32 calendar_decrement_day(Date420 *d)
{
    s32 leap = 0;
    if (d->month == 4) {
        if (calendar_is_leap_year(d->year, 1) == 1) {
            leap = 1;
        }
    }
    if (--d->day == 0) {
        if (--d->month == 0) {
            d->month = 15;
            d->year--;
        }
        d->day = D_80186FFF[d->month] + leap;
    }
    return 0;
}

void func_00042714(void)
{
}

void calendar_step_stage_clock(void)
{
    u8 *t = &D_80196A35;
    if (++*t >= D_80196A34) {
        *t = 0;
        if (calendar_increment_clock_second(&g_stage_clock_hour, 1) == 1) {
            calendar_increment_day(&g_calendar_date);
        }
    }
}

void func_00042800(void)
{
    u16 *p;
    calendar_reset_play_time(D_80196A28);
    p = &D_80193678;
    g_calendar_date.year = 0xFB;
    D_80196A36 = 0;
    D_80196A32 = 4;
    D_80196A33 = 1;
    g_stage_clock_hour.hours = 6;
    g_stage_clock_hour.minutes = 0;
    g_stage_clock_hour.seconds = 0;
    bzero(p, 0x3A);
    D_801936AA = 7;
    g_chaos_frame = 50;
    D_801936A7 = 0;
    *p = 0xF9;
    D_8019367A = 1;
    D_8019367B = 1;
    D_801936AD = 4;
    D_801936AC = 2;
    D_80196AA4 = 2;
    func_0002CD70(D_80197810, 0xFF, 0x2D6);
}

void func_000428fc(void)
{
    calendar_reset_play_time(D_80196A28);
    g_calendar_date.year = 0xFB;
    D_80196A36 = 0;
    D_80196A32 = 4;
    D_80196A33 = 1;
    D_80196A2C_hours = 6;
    g_stage_clock_minute = 0;
    D_80196A2F = 0;
    bzero(&D_80193678, 0x3A);
    D_801936AA = 7;
    g_chaos_frame = 0x32;
    D_80193678 = 0xF9;
    D_801936A7 = 0;
    D_8019367A = 1;
    D_8019367B = 1;
    D_801936AD = 4;
    D_801936AC = 2;
    D_80196AA4 = 2;
    func_0002CD70(D_80197810, 0xFF, 0x2D6);
    event_flag_set(0x19, 1);
    D_80196A2C_hours = 7;
}

static void calendar_reset_play_time(void *p)
{
    func_00025120(0);
    bzero(p, 4);
}

void calendar_read_play_time(Clock420 *c)
{
    u64 s = osGetTime() / 46875000;
    c->seconds = s % 60;
    c->minutes = s / 60 % 60;
    s /= 3600;
    if (s < 100) {
        c->hours = s;
    } else {
        c->hours = 99;
        c->seconds = 59;
        c->minutes = 59;
    }
}

void func_00042b2c(void *value)
{
    Clock420 *time = value;
    u64 seconds = (u64)time->hours * 3600 + (u64)time->minutes * 60 + (u64)time->seconds;
    func_00025120(seconds * 46875000);
}
