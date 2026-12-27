#include <3ds.h>
#include <citro2d.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define TOP_W 400.0f

typedef enum { S_TITLE, S_CAMP, S_INTRO, S_PLAY, S_RESULT, S_VOTE, S_ELIM, S_END } State;

static const char *NAMES[8] = {"Toi", "Teheiura", "Moana", "Kevin", "Lola", "Maxime", "Awa", "Hugo"};
static int alive[8];
static int votes[8];
static int day, food, energy, cohesion;
static int immune, elim, win, taps, timer, thresh, score;
static C2D_TextBuf tbuf;

static u32 rgb(int r, int g, int b) { return C2D_Color32(r, g, b, 255); }

static void rect(float x, float y, float w, float h, u32 c) { C2D_DrawRectSolid(x, y, 0.5f, w, h, c); }

static void text(const char *s, float x, float y, float size, u32 col) {
    C2D_Text t;
    C2D_TextParse(&t, tbuf, s);
    C2D_TextOptimize(&t);
    C2D_DrawText(&t, C2D_WithColor, x, y, 0.6f, size, size, col);
}

static void textS(const char *s, float x, float y, float size, u32 col) {
    text(s, x + 1.5f, y + 1.5f, size, rgb(0, 0, 0));
    text(s, x, y, size, col);
}

static void textC(const char *s, float cx, float y, float size, u32 col) {
    C2D_Text t;
    float w, h;
    C2D_TextParse(&t, tbuf, s);
    C2D_TextOptimize(&t);
    C2D_TextGetDimensions(&t, size, size, &w, &h);
    C2D_DrawText(&t, C2D_WithColor, cx - w / 2, y, 0.6f, size, size, col);
}

static void button(float x, float y, float w, float h, const char *label, int sel) {
    rect(x - 2, y - 2, w + 4, h + 4, rgb(20, 12, 6));
    rect(x, y, w, h, sel ? rgb(225, 125, 40) : rgb(125, 85, 52));
    rect(x, y, w, 3, sel ? rgb(255, 180, 90) : rgb(160, 115, 75));
    textC(label, x + w / 2, y + h / 2 - 11, 0.6f, rgb(255, 255, 255));
}

static void bar(float x, float y, float w, int val, u32 col) {
    if (val < 0) val = 0;
    if (val > 100) val = 100;
    rect(x - 1, y - 1, w + 2, 9, rgb(0, 0, 0));
    rect(x, y, w, 7, rgb(60, 60, 60));
    rect(x, y, w * val / 100.0f, 7, col);
}

static int hit(int tx, int ty, float x, float y, float w, float h) {
    return tx >= x && tx <= x + w && ty >= y && ty <= y + h;
}

static int clamp100(int v) { return v < 0 ? 0 : (v > 100 ? 100 : v); }

static int aliveCount(void) {
    int n = 0;
    for (int i = 0; i < 8; i++) n += alive[i];
    return n;
}

static void drawPalm(float x, float base, float h, float t) {
    u32 trunk = rgb(110, 70, 30);
    u32 leaf = rgb(30, 140, 50);
    float sway = sinf(t * 1.5f) * 4.0f;
    C2D_DrawTriangle(x - 4, base, trunk, x + 4, base, trunk, x + sway, base - h, trunk, 0.4f);
    for (int i = 0; i < 6; i++) {
        float a = -2.9f + i * 0.5f;
        float lx = x + sway + cosf(a) * 40;
        float ly = base - h + sinf(a) * 24 + 12;
        C2D_DrawTriangle(x + sway, base - h, leaf, lx, ly, leaf, lx + 6, ly + 10, rgb(20, 100, 40), 0.45f);
    }
}

static void scene(float t) {
    static const int pal[4][6] = {
        {255, 170, 90, 120, 200, 255},
        {255, 120, 100, 110, 160, 235},
        {20, 25, 70, 70, 60, 130},
        {250, 205, 120, 140, 210, 255}};
    int p = (day - 1) % 4;
    int night = (p == 2);
    C2D_DrawRectangle(0, 0, 0, TOP_W, 140, rgb(pal[p][0], pal[p][1], pal[p][2]), rgb(pal[p][0], pal[p][1], pal[p][2]),
                      rgb(pal[p][3], pal[p][4], pal[p][5]), rgb(pal[p][3], pal[p][4], pal[p][5]));
    if (night) {
        for (int i = 0; i < 25; i++) {
            float sx = (i * 53) % 400;
            float sy = (i * 29) % 110;
            if (((int)(t * 3) + i) % 5 != 0) rect(sx, sy, 2, 2, rgb(255, 255, 220));
        }
    }
    float sunX = 330 - ((day - 1) % 5) * 55;
    float sunY = 105 + sinf(t * 0.4f) * 5;
    u32 sc1 = night ? rgb(210, 215, 240) : rgb(255, 240, 160);
    u32 sc2 = night ? rgb(240, 245, 255) : rgb(255, 255, 215);
    C2D_DrawCircleSolid(sunX, sunY, 0.1f, 34, sc1);
    C2D_DrawCircleSolid(sunX, sunY, 0.1f, 26, sc2);
    for (int i = 0; i < 3; i++) {
        float cx = fmodf(t * 6 + i * 170, 480) - 40;
        float cy = 40 + i * 22;
        u32 cc = night ? rgb(60, 60, 110) : rgb(255, 255, 255);
        C2D_DrawCircleSolid(cx, cy, 0.15f, 14, cc);
        C2D_DrawCircleSolid(cx + 16, cy + 3, 0.15f, 12, cc);
        C2D_DrawCircleSolid(cx - 15, cy + 4, 0.15f, 11, cc);
    }
    C2D_DrawRectangle(0, 140, 0.2f, TOP_W, 100, rgb(30, 150, 200), rgb(30, 150, 200), rgb(10, 70, 130), rgb(10, 70, 130));
    for (int i = 0; i < 9; i++) {
        float wx = fmodf(i * 55 + t * 20, TOP_W + 40) - 20;
        rect(wx, 150 + (i % 4) * 22, 30, 3, rgb(150, 220, 255));
    }
    C2D_DrawTriangle(90, 170, rgb(230, 200, 130), 270, 170, rgb(230, 200, 130), 180, 125, rgb(200, 170, 100), 0.3f);
    C2D_DrawRectangle(100, 160, 0.32f, 160, 14, rgb(240, 215, 150), rgb(240, 215, 150), rgb(210, 180, 110), rgb(210, 180, 110));
    drawPalm(150, 150, 60, t);
    drawPalm(215, 152, 48, t + 1.0f);
    float f = sinf(t * 12) * 3;
    rect(172, 162, 20, 4, rgb(90, 55, 25));
    C2D_DrawTriangle(175, 162, rgb(255, 120, 20), 189, 162, rgb(255, 120, 20), 182, 146 + f, rgb(255, 225, 70), 0.5f);
}

static void newGame(void) {
    for (int i = 0; i < 8; i++) alive[i] = 1;
    day = 1;
    food = 80;
    energy = 80;
    cohesion = 30;
}

static void resolveVote(int choice) {
    memset(votes, 0, sizeof(votes));
    if (immune) {
        elim = choice;
    } else {
        votes[choice]++;
        int pct = 30 - cohesion / 4;
        if (pct < 5) pct = 5;
        for (int i = 1; i < 8; i++) {
            if (!alive[i]) continue;
            int tgt;
            if (rand() % 100 < pct) {
                tgt = 0;
            } else {
                int tries = 0;
                do {
                    tgt = 1 + rand() % 7;
                    tries++;
                } while ((!alive[tgt] || tgt == i) && tries < 50);
                if (!alive[tgt] || tgt == i) tgt = 0;
            }
            votes[tgt]++;
        }
        int mx = 0;
        for (int i = 0; i < 8; i++)
            if (alive[i] && votes[i] > mx) mx = votes[i];
        int c[8], n = 0;
        for (int i = 0; i < 8; i++)
            if (alive[i] && votes[i] == mx) c[n++] = i;
        elim = c[rand() % n];
    }
    alive[elim] = 0;
}

int main(void) {
    gfxInitDefault();
    C3D_Init(C3D_DEFAULT_CMDBUF_SIZE);
    C2D_Init(C2D_DEFAULT_MAX_OBJECTS);
    C2D_Prepare();
    C3D_RenderTarget *top = C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT);
    C3D_RenderTarget *bot = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);
    tbuf = C2D_TextBufNew(8192);
    srand((unsigned)time(NULL));
    newGame();

    State st = S_TITLE;
    int sel = 0, cur = 0, nc = 0;
    int cand[8];
    float t = 0.0f;
    char buf[96];

    while (aptMainLoop()) {
        hidScanInput();
        u32 kd = hidKeysDown();
        if (kd & KEY_START) break;
        int tap = 0, tx = 0, ty = 0;
        if (kd & KEY_TOUCH) {
            touchPosition tp;
            hidTouchRead(&tp);
            tap = 1;
            tx = tp.px;
            ty = tp.py;
        }
        int go = tap || (kd & KEY_A);
        t += 0.03f;

        switch (st) {
        case S_TITLE:
            if (go) {
                newGame();
                sel = 0;
                st = S_CAMP;
            }
            break;
        case S_CAMP: {
            if (kd & KEY_DOWN) sel = (sel + 1) % 3;
            if (kd & KEY_UP) sel = (sel + 2) % 3;
            int pick = -1;
            if (kd & KEY_A) pick = sel;
            if (tap)
                for (int i = 0; i < 3; i++)
                    if (hit(tx, ty, 20, 60 + i * 55, 280, 45)) pick = i;
            if (pick >= 0) {
                if (pick == 0) { food += 25; energy -= 10; }
                if (pick == 1) { energy += 30; food -= 8; }
                if (pick == 2) { cohesion += 20; food -= 5; energy -= 5; }
                food = clamp100(food);
                energy = clamp100(energy);
                cohesion = clamp100(cohesion);
                st = S_INTRO;
            }
            break;
        }
        case S_INTRO:
            if (go) {
                thresh = 30 + day * 2 + rand() % 10;
                taps = 0;
                timer = 480;
                st = S_PLAY;
            }
            break;
        case S_PLAY:
            if (go) taps++;
            timer--;
            if (timer <= 0) {
                score = taps * (50 + energy / 2) / 100;
                immune = score >= thresh;
                st = S_RESULT;
            }
            break;
        case S_RESULT:
            if (go) {
                nc = 0;
                for (int i = 1; i < 8; i++)
                    if (alive[i]) cand[nc++] = i;
                cur = 0;
                st = S_VOTE;
            }
            break;
        case S_VOTE: {
            if (kd & KEY_DOWN) cur = (cur + 1) % nc;
            if (kd & KEY_UP) cur = (cur + nc - 1) % nc;
            int pick = -1;
            if (kd & KEY_A) pick = cur;
            if (tap)
                for (int i = 0; i < nc; i++)
                    if (hit(tx, ty, 20, 34 + i * 29, 280, 26)) { cur = i; pick = i; }
            if (pick >= 0) {
                resolveVote(cand[pick]);
                st = S_ELIM;
            }
            break;
        }
        case S_ELIM:
            if (go) {
                if (!alive[0]) {
                    win = 0;
                    st = S_END;
                } else if (aliveCount() <= 2) {
                    win = 1;
                    st = S_END;
                } else {
                    day++;
                    food = clamp100(food - 8);
                    energy = clamp100(energy - 8);
                    cohesion = clamp100(cohesion - 5);
                    sel = 0;
                    st = S_CAMP;
                }
            }
            break;
        case S_END:
            if (go) st = S_TITLE;
            break;
        }

        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
        C2D_TextBufClear(tbuf);

        C2D_TargetClear(top, rgb(0, 0, 0));
        C2D_SceneBegin(top);
        scene(t);
        u32 white = rgb(255, 255, 255);
        u32 gold = rgb(255, 225, 120);
        if (st != S_TITLE) {
            snprintf(buf, sizeof(buf), "Jour %d", day);
            textS(buf, 318, 6, 0.6f, white);
            textS("Faim", 318, 26, 0.4f, white);
            bar(350, 31, 42, food, rgb(230, 160, 40));
            textS("Forme", 318, 40, 0.4f, white);
            bar(350, 45, 42, energy, rgb(90, 200, 90));
            textS("Équipe", 318, 54, 0.4f, white);
            bar(350, 59, 42, cohesion, rgb(90, 160, 230));
        }
        switch (st) {
        case S_TITLE:
            textS("KOH-LANTA", 18, 10, 1.3f, white);
            textS("Édition 3DS", 22, 62, 0.6f, gold);
            break;
        case S_CAMP:
            textS("Le camp", 18, 10, 1.0f, white);
            snprintf(buf, sizeof(buf), "Il reste %d aventuriers", aliveCount());
            textS(buf, 20, 50, 0.5f, gold);
            break;
        case S_INTRO:
            textS("Épreuve d'immunité", 18, 10, 0.9f, white);
            textS("Tape le plus vite possible !", 20, 46, 0.5f, gold);
            break;
        case S_PLAY: {
            int sc = taps * (50 + energy / 2) / 100;
            snprintf(buf, sizeof(buf), "Score : %d / %d", sc, thresh);
            textS(buf, 18, 10, 0.9f, white);
            bar(20, 50, 200, timer * 100 / 480, rgb(230, 80, 60));
            break;
        }
        case S_RESULT:
            if (immune) {
                textS("Immunité gagnée !", 18, 10, 1.0f, gold);
            } else {
                textS("Épreuve perdue...", 18, 10, 1.0f, white);
            }
            snprintf(buf, sizeof(buf), "Ton score : %d (objectif %d)", score, thresh);
            textS(buf, 20, 50, 0.5f, white);
            break;
        case S_VOTE:
            textS("Le conseil", 18, 10, 1.0f, white);
            textS(immune ? "Tu es immunisé : choisis qui éliminer" : "Vote contre un aventurier", 20, 50, 0.5f, gold);
            break;
        case S_ELIM:
            if (elim == 0) snprintf(buf, sizeof(buf), "Tu es éliminé(e)");
            else snprintf(buf, sizeof(buf), "%s est éliminé(e)", NAMES[elim]);
            textS(buf, 18, 10, 0.9f, white);
            textS("Son aventure s'arrête ici.", 20, 50, 0.5f, gold);
            break;
        case S_END:
            textS(win ? "VICTOIRE !" : "Aventure terminée", 18, 10, 1.2f, win ? gold : white);
            textS(win ? "Tu atteins la finale !" : "Tu as été éliminé(e).", 20, 58, 0.55f, white);
            break;
        }

        C2D_TargetClear(bot, rgb(40, 28, 18));
        C2D_SceneBegin(bot);
        C2D_DrawRectangle(0, 0, 0, 320, 240, rgb(70, 48, 30), rgb(70, 48, 30), rgb(30, 20, 12), rgb(30, 20, 12));
        u32 cream = rgb(255, 230, 170);
        switch (st) {
        case S_TITLE:
            button(60, 100, 200, 50, "JOUER", 1);
            textC("Touche l'écran ou appuie sur A", 160, 175, 0.45f, cream);
            break;
        case S_CAMP:
            textC("Que fais-tu aujourd'hui ?", 160, 16, 0.6f, cream);
            button(20, 60, 280, 45, "Pêcher (+ nourriture)", sel == 0);
            button(20, 115, 280, 45, "Se reposer (+ forme)", sel == 1);
            button(20, 170, 280, 45, "Entretenir le feu (+ équipe)", sel == 2);
            break;
        case S_INTRO:
            textC("Prêt ?", 160, 70, 0.9f, cream);
            textC("Touche l'écran ou appuie sur A", 160, 120, 0.5f, white);
            textC("pour lancer l'épreuve", 160, 145, 0.5f, white);
            break;
        case S_PLAY: {
            float pulse = (taps % 2) ? 8.0f : 0.0f;
            rect(20 - pulse, 50 - pulse, 280 + 2 * pulse, 150 + 2 * pulse, rgb(220, 110, 35));
            textC("TAPE !", 160, 105, 1.2f, white);
            snprintf(buf, sizeof(buf), "Temps : %d s", timer / 60 + 1);
            textC(buf, 160, 14, 0.6f, cream);
            break;
        }
        case S_RESULT:
            textC(immune ? "Tu es à l'abri ce soir" : "Tu risques l'élimination", 160, 90, 0.6f, cream);
            textC("Touche pour continuer", 160, 150, 0.5f, white);
            break;
        case S_VOTE:
            textC(immune ? "Qui élimines-tu ?" : "Pour qui votes-tu ?", 160, 8, 0.5f, cream);
            for (int i = 0; i < nc; i++) button(20, 34 + i * 29, 280, 26, NAMES[cand[i]], i == cur);
            break;
        case S_ELIM: {
            if (!immune) {
                textC("Résultat du vote", 160, 8, 0.55f, cream);
                int row = 0;
                for (int i = 0; i < 8; i++) {
                    if (votes[i] > 0) {
                        snprintf(buf, sizeof(buf), "%s : %d voix", NAMES[i], votes[i]);
                        text(buf, 40, 36 + row * 22, 0.5f, i == elim ? rgb(255, 120, 90) : white);
                        row++;
                    }
                }
            }
            textC("Touche pour continuer", 160, 205, 0.5f, white);
            break;
        }
        case S_END:
            textC("Touche pour revenir au menu", 160, 120, 0.55f, cream);
            break;
        }

        C3D_FrameEnd(0);
    }

    C2D_TextBufDelete(tbuf);
    C2D_Fini();
    C3D_Fini();
    gfxExit();
    return 0;
}
