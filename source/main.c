#include <calico.h>
#include <nds.h>
#include <stdio.h>

int main(void) {
    PrintConsole top, bottom;
    videoSetMode(MODE_0_2D);
    videoSetModeSub(MODE_0_2D);
    vramSetBankA(VRAM_A_MAIN_BG);
    vramSetBankC(VRAM_C_SUB_BG);
    consoleInit(&top, 3, BgType_Text4bpp, BgSize_T_256x256, 31, 0, true, true);
    consoleInit(&bottom, 3, BgType_Text4bpp, BgSize_T_256x256, 31, 0, false, true);

    const char *names[3] = {"Teheiura", "Moana", "Kevin"};
    int sel = 0;
    int voted = -1;

    while (1) {
        scanKeys();
        int down = keysDown();
        if (down & KEY_DOWN) sel = (sel + 1) % 3;
        if (down & KEY_UP) sel = (sel + 2) % 3;
        if (down & KEY_A) voted = sel;

        consoleSelect(&top);
        consoleClear();
        iprintf("\n\n   === KOH-LANTA DS ===\n\n");
        iprintf("   Jour 1 - Le camp\n\n");
        iprintf("   Conseil : qui eliminer ?\n");

        consoleSelect(&bottom);
        consoleClear();
        iprintf("\n  Vote (haut/bas puis A)\n\n");
        for (int i = 0; i < 3; i++)
            iprintf("  %s %s\n", i == sel ? ">" : " ", names[i]);
        if (voted >= 0)
            iprintf("\n  Tu as vote : %s\n", names[voted]);

        swiWaitForVBlank();
    }
    return 0;
}
