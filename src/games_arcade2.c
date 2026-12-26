// Flappy Bird, Frogger, Lunar Lander, T-Rex Runner
#include "cg.h"

static void no_key(int k, int ev) {
    (void)k;
    (void)ev;
}

// ==================== Flappy Bird ====================
typedef struct {
    float y, v;
    struct {
        float x;
        int gap;
        bool done;
    } p[3];
    bool go;
} Flap;
#define GAP 25
static void flap_init(void) {
    STATE(Flap);
    s->y = 30;
    for(int i = 0; i < 3; i++) {
        s->p[i].x = 128 + i * 50;
        s->p[i].gap = 6 + rnd(64 - GAP - 12);
    }
}
static void flap_key(int k, int ev) {
    STATE(Flap);
    if((k == KO || k == KU) && ev == E_PRESS) {
        s->v = -2.1f;
        s->go = true;
        beep(700, 15);
    }
}
static void flap_tick(void) {
    STATE(Flap);
    if(!s->go) return;
    s->v = clampf(s->v + 0.24f, -3, 3.2f);
    s->y += s->v;
    if(s->y < 3) s->y = 3, s->v = 0;
    if(s->y > 60) return finish(END_LOSE);
    float sp = 1.3f + clampi(cg.score, 0, 40) * 0.02f;
    for(int i = 0; i < 3; i++) {
        s->p[i].x -= sp;
        if(s->p[i].x < -12) {
            s->p[i].x += 150;
            s->p[i].gap = 6 + rnd(64 - GAP - 12);
            s->p[i].done = false;
        }
        int x = (int)s->p[i].x;
        if(x < 28 && x + 10 > 19 && (s->y - 3 < s->p[i].gap || s->y + 3 > s->p[i].gap + GAP))
            return finish(END_LOSE);
        if(!s->p[i].done && x + 10 < 20) {
            s->p[i].done = true;
            cg.score++;
            beep(1000, 40);
        }
    }
}
static void flap_draw(void) {
    STATE(Flap);
    static const uint8_t UP[] = {0x1C, 0x2A, 0x43, 0xC3, 0xFC, 0x78},
                         DN[] = {0x1C, 0x2A, 0xC3, 0xFB, 0x7C, 0x18};
    for(int i = 0; i < 3; i++) {
        int x = (int)s->p[i].x, g = s->p[i].gap;
        frm(x + 1, -1, 8, g - 2);
        box(x, g - 4, 10, 4);
        box(x, g + GAP, 10, 4);
        frm(x + 1, g + GAP + 4, 8, 64);
    }
    spr(20, (int)s->y - 3, s->v < 0 ? DN : UP, 6);
    box(0, 63, 128, 1);
    col(0);
    box(58, 0, 13, 12);
    col(1);
    big(true);
    char b[8];
    snprintf(b, sizeof b, "%d", (int)cg.score);
    strc(64, 10, b);
    if(!s->go) big(false), str(40, 40, "OK = lec!");
}
const Game g_flappy = {
    "Flappy Bird", "OK lub Gora: machnij\nskrzydlami", 0, false,
    flap_init, flap_key, flap_tick, flap_draw, NULL};

// ==================== Frogger ====================
typedef struct {
    float off[8];
    float x;
    int row, home, lives, level, best, time;
} Frog;
// rzad 0 dom, 1-2 rzeka, 3 trawa, 4-6 droga, 7 start
static const struct {
    int8_t speed; // 1/16 px na tick
    uint8_t period, len;
} LANE[8] = {{0, 1, 1}, {9, 58, 34}, {-11, 50, 28}, {0, 1, 1}, {-14, 52, 12}, {10, 44, 14}, {-7, 64, 20}, {0, 1, 1}};
static void frog_reset(Frog* s) {
    s->x = 60;
    s->row = s->best = 7;
    s->time = 900;
}
static void frog_init(void) {
    STATE(Frog);
    s->lives = 3;
    frog_reset(s);
}
static bool lane_at(Frog* s, int r, float x) {
    int m = (int)(x - s->off[r] + 1024) % LANE[r].period;
    return m < LANE[r].len;
}
static void frog_die(Frog* s) {
    beep(140, 200);
    if(!--s->lives) return finish(END_LOSE);
    frog_reset(s);
}
static void frog_key(int k, int ev) {
    STATE(Frog);
    if(ev != E_PRESS) return;
    if(k == KL) s->x -= 8;
    if(k == KR) s->x += 8;
    s->x = clampf(s->x, 0, 120);
    if(k == KD && s->row < 7) s->row++;
    if(k == KU || k == KO) {
        s->row--;
        beep(500, 15);
        if(s->row < s->best) s->best = s->row, cg.score += 10;
    }
    if(s->row == 0) {
        for(int i = 0; i < 5; i++)
            if(fabsf(s->x - (8 + 26 * i)) < 6 && !(s->home >> i & 1)) {
                s->home |= 1 << i;
                cg.score += 50 + s->time / 30;
                beep(990, 100);
                if(s->home == 31) {
                    s->home = 0;
                    s->level++;
                    cg.score += 200;
                }
                return frog_reset(s);
            }
        frog_die(s);
    }
}
static void frog_tick(void) {
    STATE(Frog);
    for(int r = 1; r < 7; r++) {
        float v = LANE[r].speed / 16.0f * (1 + 0.2f * clampi(s->level, 0, 6));
        s->off[r] += v;
        if(s->off[r] >= LANE[r].period) s->off[r] -= LANE[r].period;
        if(s->off[r] < 0) s->off[r] += LANE[r].period;
        if(r == s->row && r < 3) s->x += v;
    }
    if(!--s->time) return frog_die(s);
    if(s->row < 3) {
        if(!lane_at(s, s->row, s->x + 4) || s->x < -4 || s->x > 124) frog_die(s);
    } else if(s->row > 3 && s->row < 7) {
        if(lane_at(s, s->row, s->x + 1) || lane_at(s, s->row, s->x + 6)) frog_die(s);
    }
}
static void frog_draw(void) {
    STATE(Frog);
    static const uint8_t FROG[] = {0x99, 0xBD, 0x7E, 0x5A, 0x7E, 0x3C, 0xFF, 0x99};
    box(0, 0, 128, 8);
    for(int i = 0; i < 5; i++) {
        col(0);
        box(6 + 26 * i, 0, 12, 8);
        col(1);
        if(s->home >> i & 1) spr(8 + 26 * i, 0, FROG, 8);
    }
    for(int r = 1; r < 7; r++) {
        if(r == 3) {
            for(int x = 0; x < 128; x += 4) px(x, 25 + x % 3 * 2), px(x + 2, 30);
            continue;
        }
        for(int x = (int)s->off[r] - LANE[r].period; x < 128; x += LANE[r].period) {
            if(r < 3) {
                frm(x, r * 8 + 1, LANE[r].len, 7);
                box(x + 5, r * 8 + 3, LANE[r].len - 12, 1);
                box(x + 8, r * 8 + 5, LANE[r].len - 12, 1);
            } else {
                box(x + 1, r * 8 + 2, LANE[r].len - 2, 5);
                box(x + 2, r * 8 + 1, 2, 7);
                box(x + LANE[r].len - 4, r * 8 + 1, 2, 7);
            }
        }
    }
    for(int x = 0; x < 128; x += 6) px(x, 56), px(x, 32);
    int fx = (int)s->x;
    col(0);
    box(fx, s->row * 8, 8, 8);
    col(1);
    spr(fx, s->row * 8, FROG, 8);
    tiny(1, 58, cg.score);
    for(int i = 0; i < s->lives; i++) box(124 - i * 5, 59, 3, 3);
}
const Game g_frogger = {
    "Frogger", "Strzalki: skok zaby\nDojdz do 5 domkow u gory", 0, false,
    frog_init, frog_key, frog_tick, frog_draw, NULL};

// ==================== Lunar Lander ====================
typedef struct {
    uint8_t h[17];
    int pad, level, lives, wait;
    float x, y, vx, vy, fuel;
} Lun;
static void lun_level(Lun* s) {
    for(int i = 0; i < 17; i++) s->h[i] = 38 + rnd(22);
    s->pad = 1 + rnd(13);
    int w = s->level < 4 ? 2 : 1;
    for(int i = 1; i <= w; i++) s->h[s->pad + i] = s->h[s->pad];
    s->x = 64;
    s->y = 12;
    s->vx = (rnd(100) - 50) / 100.0f;
    s->vy = 0;
    s->fuel = 100;
}
static void lun_init(void) {
    STATE(Lun);
    s->lives = 3;
    lun_level(s);
}
static int lun_ground(Lun* s, int x) {
    x = clampi(x, 0, 127);
    int i = x / 8;
    return s->h[i] + (s->h[i + 1] - s->h[i]) * (x % 8) / 8;
}
static bool lun_safe(Lun* s) {
    return s->vy < 0.6f && fabsf(s->vx) < 0.35f;
}
static void lun_tick(void) {
    STATE(Lun);
    if(s->wait) {
        if(!--s->wait) lun_level(s);
        return;
    }
    s->vy += 0.012f;
    if(s->fuel > 0) {
        if(is_held(KU) || is_held(KO)) s->vy -= 0.036f, s->fuel -= 0.45f;
        if(is_held(KL)) s->vx -= 0.016f, s->fuel -= 0.15f;
        if(is_held(KR)) s->vx += 0.016f, s->fuel -= 0.15f;
        if(s->fuel < 0) s->fuel = 0;
    }
    s->x += s->vx;
    s->y += s->vy;
    if(s->x < 4) s->x = 4, s->vx = 0;
    if(s->x > 123) s->x = 123, s->vx = 0;
    if(s->y < 12) s->y = 12, s->vy = 0;
    int x = (int)s->x, y = (int)s->y + 4;
    if(y < lun_ground(s, x - 3) && y < lun_ground(s, x + 3) && y < lun_ground(s, x)) return;
    int l = s->pad * 8, r = l + (s->level < 4 ? 16 : 8);
    if(x - 3 >= l - 1 && x + 3 <= r + 1 && lun_safe(s)) {
        cg.score += 50 + (int)s->fuel + s->level * 10;
        s->level++;
        beep(880, 200);
    } else {
        beep(110, 300);
        if(!--s->lives) return finish(END_LOSE);
    }
    s->wait = 30;
}
static void lun_draw(void) {
    STATE(Lun);
    for(int i = 0; i < 16; i++) line(i * 8, s->h[i], i * 8 + 8, s->h[i + 1]);
    box(s->pad * 8, s->h[s->pad], s->level < 4 ? 17 : 9, 3);
    int x = (int)s->x, y = (int)s->y;
    circ(x, y - 1, 2);
    box(x - 2, y + 1, 5, 1);
    line(x - 2, y + 2, x - 3, y + 4);
    line(x + 2, y + 2, x + 3, y + 4);
    if(!s->wait && s->fuel > 0) {
        if(is_held(KU) || is_held(KO)) line(x, y + 3, x, y + 6 + (int)(cg.frame & 1));
        if(is_held(KL)) box(x + 4, y, 2, 1);
        if(is_held(KR)) box(x - 5, y, 2, 1);
    }
    tiny(1, 1, cg.score);
    frm(28, 1, 42, 5);
    box(29, 2, (int)(s->fuel * 0.4f), 3);
    str(74, 8, lun_safe(s) ? "OK" : "ZA SZYBKO");
    for(int i = 0; i < s->lives; i++) box(123 - i * 5, 11, 3, 3);
}
const Game g_lander = {
    "Lunar Lander", "Gora/OK: silnik glowny\nLewo/Prawo: na boki\nLaduj powoli na platformie", 0, false,
    lun_init, no_key, lun_tick, lun_draw, NULL};

// ==================== T-Rex Runner ====================
typedef struct {
    float y, v, dist;
    struct {
        float x;
        int type; // 0 brak, 1-3 kaktusy, 4 ptak nisko, 5 ptak wysoko
    } o[4];
    float next;
} Rex;
static void rex_init(void) {
    STATE(Rex);
    s->next = 60;
}
static bool rex_duck(Rex* s) {
    return is_held(KD) && s->y >= 0;
}
static void rex_key(int k, int ev) {
    STATE(Rex);
    if((k == KU || k == KO) && ev <= E_REP && s->y >= 0) {
        s->v = -4.1f;
        s->y = -0.1f;
        beep(600, 20);
    }
}
static void rex_tick(void) {
    STATE(Rex);
    float sp = clampf(2.2f + s->dist / 2500, 2.2f, 4.6f);
    s->dist += sp;
    cg.score = (int)(s->dist / 10);
    if(s->y < 0) {
        s->v += is_held(KD) ? 0.9f : 0.36f;
        s->y += s->v;
        if(s->y >= 0) s->y = 0, s->v = 0;
    }
    s->next -= sp;
    for(int i = 0; i < 4; i++) {
        if(!s->o[i].type) {
            if(s->next <= 0) {
                s->o[i].type = 1 + rnd(cg.score > 150 ? 5 : 3);
                s->o[i].x = 130;
                s->next = sp * 26 + 25 + rnd(60);
            }
            continue;
        }
        s->o[i].x -= sp;
        if(s->o[i].x < -20) {
            s->o[i].type = 0;
            continue;
        }
        static const int8_t W[] = {0, 5, 11, 8, 8, 8}, T[] = {0, 46, 46, 42, 48, 38},
                            B[] = {0, 56, 56, 56, 53, 43};
        int ty = s->o[i].type, x = (int)s->o[i].x;
        int bot = 56 + (int)s->y, dt = bot - (rex_duck(s) ? 7 : 13);
        if(x < 19 && x + W[ty] > 11 && dt < B[ty] && bot > T[ty] + 1) return finish(END_LOSE);
    }
}
static void cactus(int x, int h) {
    box(x + 2, 56 - h, 2, h);
    box(x, 56 - h + 3, 1, 4);
    box(x, 56 - h + 6, 2, 1);
    box(x + 5, 56 - h + 2, 1, 4);
    box(x + 4, 56 - h + 5, 1, 1);
}
static void rex_draw(void) {
    STATE(Rex);
    static const uint8_t HEAD[] = {0x7E, 0xDF, 0xFF, 0xF0, 0xFC},
                         BIRD[2][5] = {{0x10, 0x58, 0xFF, 0x1E, 0x00}, {0x00, 0x40, 0xFF, 0x1E, 0x18}};
    box(0, 56, 128, 1);
    for(int i = 0; i < 8; i++) box(((i * 37 - (int)s->dist) % 128 + 128) % 128, 58 + i % 3 * 2, 3, 1);
    int b = 56 + (int)s->y, leg = cg.frame / 3 % 2;
    if(rex_duck(s)) {
        box(6, b - 6, 11, 4);
        spr(16, b - 7, HEAD, 5);
    } else {
        spr(12, b - 13, HEAD, 5);
        box(9, b - 8, 7, 5);
        box(7, b - 7, 2, 3);
        box(6, b - 9, 1, 3);
        box(16, b - 7, 2, 1);
    }
    box(10, b - 3, 1, s->y < 0 || leg ? 3 : 2);
    box(14, b - 3, 1, s->y < 0 || !leg ? 3 : 2);
    for(int i = 0; i < 4; i++) {
        int x = (int)s->o[i].x;
        switch(s->o[i].type) {
        case 1: cactus(x, 10); break;
        case 2: cactus(x, 10), cactus(x + 6, 9); break;
        case 3: cactus(x, 14), box(x + 6, 50, 2, 6); break;
        case 4: spr(x, 48, BIRD[cg.frame / 5 % 2], 5); break;
        case 5: spr(x, 38, BIRD[cg.frame / 5 % 2], 5); break;
        }
    }
    strf(98, 9, "%05d", (int)cg.score);
}
const Game g_trex = {
    "T-Rex Runner", "OK/Gora: skok\nDol: schyl sie", 0, false,
    rex_init, rex_key, rex_tick, rex_draw, NULL};
