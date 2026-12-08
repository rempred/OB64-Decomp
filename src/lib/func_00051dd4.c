#include "game/cutscene_panels.h"

void func_00051dd4(void) {
    Panel *n = func_000552c0();
    if (n != ((void *)0)) {
        do {
            func_000521fc(n);
            n = func_000552c0();
        } while (n != ((void *)0));
    }
}
