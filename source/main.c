#include <nds.h>
#include <stdio.h>

static volatile int frame = 0;

static void Vblank(void) {
    frame++;
}

int main(void) {
    irqSet(IRQ_VBLANK, Vblank);
    consoleDemoInit();

    iprintf("\n\n   === KOH-LANTA DS ===\n\n");
    iprintf("   Jour 1 - Le camp\n\n");
    iprintf("   Appuie sur A\n");

    while (pmMainLoop()) {
        swiWaitForVBlank();
        scanKeys();
        int keys = keysDown();
        if (keys & KEY_A) iprintf("   A presse !\n");
        iprintf("\x1b[20;3HFrame = %d", frame);
    }
    return 0;
}
