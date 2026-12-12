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

u8 D_801936AD;
u8 D_80196A35;
u8 D_80196A36;

extern u8 D_80196A28[];
extern u8 D_80196A32;
extern u8 D_80196A33;
extern u16 D_80193678;
extern u8 D_8019367A;
extern u8 D_8019367B;
extern u8 D_801936A7;
extern u8 g_chaos_frame;
extern u8 D_801936AA;
extern u8 D_801936AC;
extern u8 D_80196AA4;
extern TimeStamp D_80197810[];
/* The clock starts with its 16-bit hour field. */
extern u16 D_80196A2C_hours;
extern u8 g_stage_clock_minute, D_80196A2F;

void bzero(void *p, s32 n);
void *func_0002CD70(void *destination, int value, unsigned int count);
void event_flag_set(int flag, int value);
void func_00025120(u64 ticks);
u64 osGetTime(void);

static void calendar_reset_play_time(void *p);

inline s32 calendar_is_leap_year(u16 year, u8 era)
{
    s32 leap;
    if (era) {
        year += 1748;
    }
    leap = 0;
    if ((year % 4 == 0 && year % 100 != 0) || year % 400 == 0) {
        leap = 1;
    }
    return leap;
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
        if (month == 1 && extra_day == 1) ++days;
    }
    for (month = 0; ; ++month) {
        days -= D_80187000[month];
        if (month == 2 && extra_day == 1) --days;
        if (days < 0) {
            if (month == 2 && extra_day == 1) ++days;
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
        if (month == 2 && extra_day == 1) ++days;
    }
    for (month = 0; ; ++month) {
        days -= D_80187010[month];
        if (month == 1 && extra_day == 1) --days;
        if (days < 0) {
            if (month == 1 && extra_day == 1) ++days;
            days += D_80187010[month];
            break;
        }
    }
    date->month = month + 1;
    date->day = days + 1;
}

inline u8 calendar_increment_clock_second(Clock420 *clock, u8 mode)
{
    if (++clock->seconds == 60) {
        clock->minutes++;
        clock->seconds = 0;
        if (clock->minutes == 60) {
            clock->hours++;
            clock->minutes = 0;
            if (mode == 1) {
                if (clock->hours == 24) {
                    clock->hours = 0;
                    return 1;
                }
            } else if (clock->hours == 0xFFFE) {
                clock->hours--;
            }
        }
    }
    return 0;
}

s32 calendar_increment_day(Date420 *date)
{
    s32 leap = 0;
    u16 previous_year;
    if (date->day == 25) {
        if (date->month == 15 && date->year == 999) {
            return 0;
        }
    }
    if (date->month == 3 && calendar_is_leap_year(date->year, 1) == 1) {
        leap = 1;
    }
    if (++date->day > leap + D_80186FFF[date->month]) {
        date->day = 1;
        if (++date->month >= 16) {
            date->month = 1;
            previous_year = date->year;
            if ((date->year = previous_year + 1) == 999) {
                date->year = previous_year;
            }
        }
    }
    return 0;
}

s32 calendar_decrement_day(Date420 *date)
{
    s32 leap = 0;
    if (date->month == 4 && calendar_is_leap_year(date->year, 1) == 1) {
        leap = 1;
    }
    if (--date->day == 0) {
        if (--date->month == 0) {
            date->month = 15;
            date->year--;
        }
        date->day = D_80186FFF[date->month] + leap;
    }
    return 0;
}

void func_00042714(void)
{
}

void calendar_step_stage_clock(void)
{
    u8 *ticks = &D_80196A35;
    if (++*ticks >= D_80196A34) {
        *ticks = 0;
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
    g_chaos_frame = 50;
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

void calendar_read_play_time(Clock420 *clock)
{
    u64 elapsed = osGetTime() / 46875000;
    clock->seconds = elapsed % 60;
    clock->minutes = elapsed / 60 % 60;
    elapsed /= 3600;
    if (elapsed < 100) {
        clock->hours = elapsed;
    } else {
        clock->hours = 99;
        clock->seconds = 59;
        clock->minutes = 59;
    }
}

void func_00042b2c(void *value)
{
    Clock420 *time = value;
    u64 seconds = (u64)time->hours * 3600 + (u64)time->minutes * 60 + (u64)time->seconds;
    func_00025120(seconds * 46875000);
}
