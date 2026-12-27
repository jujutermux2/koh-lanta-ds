#include <3ds.h>
#include <citro2d.h>
#include <math.h>
#include <stdio.h>

#define TOP_W 400.0f
#define BOT_W 320.0f

static u32 rgb(int r, int g, int b) { return C2D_Color32(r, g, b, 255); }

static void drawText(C2D_TextBuf buf, const char *s, float x, float y, float size, u32 col) {
    C2D_Text t;
    C2D_TextParse(&t, buf, s);
    C2D_TextOptimize(&t);
    C2D_DrawText(&t, C2D_WithColor, x, y, 0.5f, size, size, col);
}

static void drawPalm(float x, float base, float h, float t) {
    u32 trunk = rgb(110, 70, 30);
    u32 leaf = rgb(30, 140, 50);
    float sway = sinf(t * 1.5f) * 4.0f;
    C2D_DrawTriangle(x - 4, base, trunk, x + 4, base, trunk, x + sway, base - h, trunk, 0.4f);
    for (int i = 0; i < 5; i++) {
        float a = -2.6f + i * 0.55f;
        float lx = x + sway + cosf(a) * 38;
        float ly = base - h + sinf(a) * 22 + 10;
        C2D_DrawTriangle(x + sway, base - h, leaf, lx, ly, leaf, lx + 6, ly + 10, rgb(20, 100, 40), 0.45f);
    }
}

int main(void) {
    gfxInitDefault();
    C3D_Init(C3D_DEFAULT_CMDBUF_SIZE);
    C2D_Init(C2D_DEFAULT_MAX_OBJECTS);
    C2D_Prepare();

    C3D_RenderTarget *top = C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT);
    C3D_RenderTarget *bot = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);
    C2D_TextBuf buf = C2D_TextBufNew(4096);

    const char *names[3] = {"Teheiura", "Moana", "Kevin"};
    int sel = 0;
    int voted = -1;
    float t = 0.0f;

    while (aptMainLoop()) {
        hidScanInput();
        u32 kDown = hidKeysDown();
        if (kDown & KEY_START) break;
        if (kDown & KEY_DOWN) sel = (sel + 1) % 3;
        if (kDown & KEY_UP) sel = (sel + 2) % 3;
        if (kDown & KEY_A) voted = sel;
        if (kDown & KEY_TOUCH) {
            touchPosition tp;
            hidTouchRead(&tp);
            for (int i = 0; i < 3; i++) {
                float by = 70 + i * 50;
                if (tp.px >= 20 && tp.px <= 300 && tp.py >= by && tp.py <= by + 40) {
                    sel = i;
                    voted = i;
                }
            }
        }
        t += 0.03f;

        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
        C2D_TextBufClear(buf);

        C2D_TargetClear(top, rgb(0, 0, 0));
        C2D_SceneBegin(top);
        C2D_DrawRectangle(0, 0, 0, TOP_W, 140, rgb(255, 170, 90), rgb(255, 190, 110), rgb(120, 200, 255), rgb(120, 200, 255));
        float sunY = 110 + sinf(t * 0.4f) * 6;
        C2D_DrawCircleSolid(300, sunY, 0.1f, 34, rgb(255, 240, 160));
        C2D_DrawCircleSolid(300, sunY, 0.1f, 26, rgb(255, 255, 210));
        C2D_DrawRectangle(0, 140, 0.2f, TOP_W, 100, rgb(30, 150, 200), rgb(30, 150, 200), rgb(10, 70, 130), rgb(10, 70, 130));
        for (int i = 0; i < 8; i++) {
            float wx = fmodf(i * 60 + t * 20, TOP_W + 40) - 20;
            C2D_DrawRectangle(wx, 150 + (i % 4) * 22, 0.25f, 30, 3, rgb(150, 220, 255), rgb(150, 220, 255), rgb(150, 220, 255), rgb(150, 220, 255));
        }
        C2D_DrawTriangle(90, 170, rgb(230, 200, 130), 270, 170, rgb(230, 200, 130), 180, 125, rgb(200, 170, 100), 0.3f);
        C2D_DrawRectangle(100, 160, 0.32f, 160, 14, rgb(240, 215, 150), rgb(240, 215, 150), rgb(210, 180, 110), rgb(210, 180, 110));
        drawPalm(150, 150, 60, t);
        drawPalm(215, 152, 48, t + 1.0f);
        drawText(buf, "KOH-LANTA", 18, 12, 1.1f, rgb(255, 255, 255));
        drawText(buf, "Jour 1 - Le camp", 20, 48, 0.6f, rgb(255, 255, 255));

        C2D_TargetClear(bot, rgb(40, 28, 18));
        C2D_SceneBegin(bot);
        C2D_DrawRectangle(0, 0, 0, BOT_W, 240, rgb(70, 48, 30), rgb(70, 48, 30), rgb(30, 20, 12), rgb(30, 20, 12));
        drawText(buf, "Conseil : qui eliminer ?", 20, 14, 0.65f, rgb(255, 230, 170));
        for (int i = 0; i < 3; i++) {
            float by = 70 + i * 50;
            u32 c = (i == sel) ? rgb(220, 120, 40) : rgb(120, 80, 50);
            C2D_DrawRectangle(20, by, 0.3f, 280, 40, c, c, c, c);
            drawText(buf, names[i], 36, by + 8, 0.7f, rgb(255, 255, 255));
        }
        if (voted >= 0) {
            char msg[64];
            snprintf(msg, sizeof(msg), "Tu as vote : %s", names[voted]);
            drawText(buf, msg, 20, 40, 0.5f, rgb(255, 255, 255));
        }

        C3D_FrameEnd(0);
    }

    C2D_TextBufDelete(buf);
    C2D_Fini();
    C3D_Fini();
    gfxExit();
    return 0;
}
