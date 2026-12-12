#include "common/os_thread.h"

void func_00028450(void);
void boot_subsystem_init_and_dispatch(void *argument);
extern Thread D_800AF440;
extern double D_800B17A0;

void func_0000FC80(void)
{
    func_00028450();
    osCreateThread(&D_800AF440, 1, boot_subsystem_init_and_dispatch, 0, &D_800B17A0, 10);
    osStartThread(&D_800AF440);
}
