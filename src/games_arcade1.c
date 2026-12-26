// Snake, Tetris, Pong, Breakout, Space Invaders, Asteroids
#include "cg.h"

// ==================== Snake ====================
#define SW 31
#define SH 15
typedef struct {
    uint16_t body[SW * SH];
    int head, len, dir, next, food;
} Snake;
static bool snake_on(Snake* s, int p, int skip_tail) {
    for(int i = 0; i < s->len - skip_tail; i++)
        if(s->body[(s->head - i + SW * SH) % (SW * SH)] == p) return true;
    return false;
}
static void snake_food(Snake* s) {
    do s->food = rnd(SW * SH);
    while(snake_on(s, s->food, 0));
}
static void snake_init(void) {
    STATE(Snake);
    s->len = 4;
    s->head = 3;
    for(int i = 0; i < 4; i++) s->body[i] = 7 * SW + 5 + i;
    s->dir = s->next = KR;
    snake_food(s);
}
static void snake_key(int k, int ev) {
    STATE(Snake);
    if(ev != E_PRESS || k == KO) return;
    if((k ^ 1) != s->dir) s->next = k; // KU/KD i KL/KR roznia sie najnizszym bitem
}
static void snake_tick(void) {
    STATE(Snake);
    int period = clampi(5 - s->len / 15, 2, 5);
    if(is_held(KO)) period = 2;
    if(cg.frame % period) return;
    s->dir = s->next;
    int p = s->body[s->head], x = p % SW, y = p / SW;
    x += (s->dir == KR) - (s->dir == KL);
    y += (s->dir == KD) - (s->dir == KU);
    if(x < 0 || y < 0 || x >= SW || y >= SH) return finish(END_LOSE);
    p = y * SW + x;
    bool eat = p == s->food;
    if(snake_on(s, p, !eat)) return finish(END_LOSE);
    s->head = (s->head + 1) % (SW * SH);
    s->body[s->head] = p;
    if(eat) {
        s->len++;
        cg.score++;
        beep(660, 30);
        if(s->len >= SW * SH - 1) return finish(END_WIN);
        snake_food(s);
    }
}
static void snake_draw(void) {
    STATE(Snake);
    frm(0, 0, 128, 64);
    for(int i = 0; i < s->len; i++) {
        int p = s->body[(s->head - i + SW * SH) % (SW * SH)];
        box(2 + p % SW * 4, 2 + p / SW * 4, i ? 3 : 4, i ? 3 : 4);
    }
    int x = 2 + s->food % SW * 4, y = 2 + s->food / SW * 4;
    box(x + 1, y, 2, 4);
    box(x, y + 1, 4, 2);
}
const Game g_snake = {
    "Snake", "Strzalki: kierunek\nOK (trzymaj): szybciej", 0, false,
    snake_init, snake_key, snake_tick, snake_draw, NULL};

// ==================== Tetris ====================
typedef struct {
    uint16_t row[20];
    int p, r, x, y, next, lines, t;
} Tetris;
static const uint16_t TET[7][4] = {
    {0x0F00, 0x2222, 0x00F0, 0x4444}, {0x44C0, 0x8E00, 0x6440, 0x0E20},
    {0x4460, 0x0E80, 0xC440, 0x2E00}, {0xCC00, 0xCC00, 0xCC00, 0xCC00},
    {0x06C0, 0x8C40, 0x6C00, 0x4620}, {0x0E40, 0x4C40, 0x4E00, 0x4640},
    {0x0C60, 0x4C80, 0xC600, 0x2640}};
static bool tet_hit(Tetris* s, int r, int x, int y) {
    for(int i = 0; i < 16; i++)
        if(TET[s->p][r] & (0x8000 >> i)) {
            int cx = x + i % 4, cy = y + i / 4;
            if(cx < 0 || cx > 9 || cy > 19) return true;
            if(cy >= 0 && (s->row[cy] >> cx & 1)) return true;
        }
    return false;
}
static void tet_new(Tetris* s) {
    s->p = s->next;
    s->next = rnd(7);
    s->r = 0;
    s->x = 3;
    s->y = -1;
    s->t = 0;
    if(tet_hit(s, 0, 3, -1)) finish(END_LOSE);
}
static void tet_init(void) {
    STATE(Tetris);
    s->next = rnd(7);
    tet_new(s);
}
static void tet_lock(Tetris* s) {
    for(int i = 0; i < 16; i++)
        if(TET[s->p][s->r] & (0x8000 >> i)) {
            int cy = s->y + i / 4;
            if(cy < 0) return finish(END_LOSE);
            s->row[cy] |= 1 << (s->x + i % 4);
        }
    int n = 0;
    for(int y = 19; y >= 0; y--) {
        if(s->row[y] == 0x3FF)
            n++;
        else if(n)
            s->row[y + n] = s->row[y];
    }
    for(int y = 0; y < n; y++) s->row[y] = 0;
    static const int PTS[] = {0, 40, 100, 300, 1200};
    cg.score += PTS[n] * (s->lines / 10 + 1);
    s->lines += n;
    beep(n ? 880 : 220, n ? 90 : 20);
    tet_new(s);
}
static void tet_down(Tetris* s) {
    s->t = 0;
    if(tet_hit(s, s->r, s->x, s->y + 1))
        tet_lock(s);
    else
        s->y++;
}
static void tet_key(int k, int ev) {
    STATE(Tetris);
    if(ev > E_REP) return;
    if(k == KL && !tet_hit(s, s->r, s->x - 1, s->y)) s->x--;
    if(k == KR && !tet_hit(s, s->r, s->x + 1, s->y)) s->x++;
    if(ev != E_PRESS) return;
    if(k == KO) {
        static const int8_t KICK[] = {0, -1, 1, -2, 2};
        int r = (s->r + 1) % 4;
        for(int i = 0; i < 5; i++)
            if(!tet_hit(s, r, s->x + KICK[i], s->y)) {
                s->x += KICK[i];
                s->r = r;
                break;
            }
    }
    if(k == KU) {
        while(!tet_hit(s, s->r, s->x, s->y + 1)) s->y++;
        tet_lock(s);
    }
}
static void tet_tick(void) {
    STATE(Tetris);
    int period = clampi(20 - s->lines / 10 * 2, 2, 20);
    if(is_held(KD)) period = 2;
    if(++s->t >= period) tet_down(s);
}
static void tet_draw(void) {
    STATE(Tetris);
    str(1, 9, "Pkt");
    strf(1, 19, "%d", (int)cg.score);
    for(int i = 0; i < 16; i++)
        if(TET[s->next][0] & (0x8000 >> i)) box(44 + i % 4 * 4, 3 + i / 4 * 4, 3, 3);
    frm(5, 23, 54, 104);
    for(int y = 0; y < 20; y++)
        for(int x = 0; x < 10; x++)
            if(s->row[y] >> x & 1) box(7 + x * 5, 25 + y * 5, 4, 4);
    for(int i = 0; i < 16; i++)
        if((TET[s->p][s->r] & (0x8000 >> i)) && s->y + i / 4 >= 0)
            box(7 + (s->x + i % 4) * 5, 25 + (s->y + i / 4) * 5, 4, 4);
}
const Game g_tetris = {
    "Tetris", "Obroc Flippera pionowo!\nOK: obrot  Gora: zrzut\nDol: szybciej", 0, true,
    tet_init, tet_key, tet_tick, tet_draw, NULL};

// ==================== Pong ====================
typedef struct {
    float x, y, vx, vy, me, cpu;
    int a, b, wait;
} Pong;
static void pong_serve(Pong* s, int dir) {
    s->x = 64;
    s->y = 32;
    s->vx = 1.8f * dir;
    s->vy = (rnd(200) - 100) / 80.0f;
    s->wait = 25;
}
static void pong_init(void) {
    STATE(Pong);
    s->me = s->cpu = 32;
    pong_serve(s, rnd(2) ? 1 : -1);
}
static void no_key(int k, int ev) {
    (void)k;
    (void)ev;
}
static void pong_tick(void) {
    STATE(Pong);
    s->me = clampf(s->me + 2.4f * (is_held(KD) - is_held(KU)), 8, 55);
    float want = s->vx > 0 ? s->y : 32;
    s->cpu = clampf(s->cpu + clampf(want - s->cpu, -1.35f, 1.35f), 8, 55);
    if(s->wait) {
        s->wait--;
        return;
    }
    s->x += s->vx;
    s->y += s->vy;
    if(s->y < 2) s->y = 2, s->vy = fabsf(s->vy);
    if(s->y > 61) s->y = 61, s->vy = -fabsf(s->vy);
    bool left = s->vx < 0;
    float pad = left ? s->me : s->cpu;
    if((left ? (s->x <= 6 && s->x > 0) : (s->x >= 121 && s->x < 127)) &&
       fabsf(s->y - pad) < 9.5f) {
        s->vx = clampf(-s->vx * 1.06f, -4.5f, 4.5f);
        s->vy = clampf(s->vy + (s->y - pad) * 0.16f, -2.6f, 2.6f);
        s->x = left ? 6 : 121;
        beep(440, 20);
    }
    if(s->x < 0 || s->x > 127) {
        if(s->x < 0)
            s->b++;
        else
            s->a++, cg.score++;
        beep(200, 120);
        if(s->a == 7) return finish(END_WIN);
        if(s->b == 7) return finish(END_LOSE);
        pong_serve(s, s->x < 0 ? 1 : -1);
    }
}
static void pong_draw(void) {
    STATE(Pong);
    for(int y = 1; y < 64; y += 6) box(63, y, 1, 3);
    big(true);
    strf(48, 11, "%d", s->a);
    strf(73, 11, "%d", s->b);
    box(2, (int)s->me - 8, 3, 16);
    box(123, (int)s->cpu - 8, 3, 16);
    box((int)s->x - 1, (int)s->y - 1, 3, 3);
}
const Game g_pong = {
    "Pong", "Gora/Dol: paletka\nGrasz z lewej, do 7 pkt", 0, false,
    pong_init, no_key, pong_tick, pong_draw, NULL};

// ==================== Breakout ====================
typedef struct {
    uint16_t br[5];
    float x, y, vx, vy, pad;
    int lives, level;
    bool stuck;
} Brk;
static void brk_level(Brk* s) {
    for(int i = 0; i < 5; i++) s->br[i] = 0x3FFF;
    s->stuck = true;
}
static void brk_init(void) {
    STATE(Brk);
    s->lives = 3;
    s->pad = 64;
    brk_level(s);
}
static void brk_key(int k, int ev) {
    STATE(Brk);
    if(k == KO && ev == E_PRESS && s->stuck) {
        s->stuck = false;
        s->vx = rnd(2) ? 0.9f : -0.9f;
        s->vy = -1.5f - 0.2f * clampi(s->level, 0, 5);
    }
}
static bool brk_hit(Brk* s, float fx, float fy) {
    int x = (int)fx - 1, y = (int)fy - 9;
    if(x < 0 || y < 0) return false;
    x /= 9;
    y /= 5;
    if(x > 13 || y > 4 || !(s->br[y] >> x & 1)) return false;
    s->br[y] &= ~(1 << x);
    cg.score += 5 - y;
    beep(500 + 60 * y, 20);
    return true;
}
static void brk_tick(void) {
    STATE(Brk);
    s->pad = clampf(s->pad + 3.2f * (is_held(KR) - is_held(KL)), 11, 116);
    if(s->stuck) {
        s->x = s->pad;
        s->y = 57;
        return;
    }
    for(int i = 0; i < 2; i++) { // dwa podkroki, zeby nie przeskoczyc cegly
        s->x += s->vx / 2;
        if(s->x < 1 || s->x > 126) s->vx = -s->vx, s->x = clampf(s->x, 1, 126);
        if(brk_hit(s, s->x, s->y)) s->vx = -s->vx, s->x += s->vx / 2;
        s->y += s->vy / 2;
        if(s->y < 9) s->vy = fabsf(s->vy), s->y = 9;
        if(brk_hit(s, s->x, s->y)) s->vy = -s->vy, s->y += s->vy / 2;
        if(s->vy > 0 && s->y >= 58 && s->y < 62 && fabsf(s->x - s->pad) < 12) {
            s->vy = -s->vy;
            s->vx = clampf((s->x - s->pad) * 0.2f, -2.2f, 2.2f);
            if(fabsf(s->vx) < 0.2f) s->vx = s->vx < 0 ? -0.2f : 0.2f;
            s->y = 58;
            beep(330, 20);
        }
    }
    if(s->y > 66) {
        beep(150, 150);
        if(!--s->lives) return finish(END_LOSE);
        s->stuck = true;
    }
    int any = 0;
    for(int i = 0; i < 5; i++) any |= s->br[i];
    if(!any) {
        s->level++;
        cg.score += 50;
        brk_level(s);
    }
}
static void brk_draw(void) {
    STATE(Brk);
    tiny(1, 1, cg.score);
    for(int i = 0; i < s->lives; i++) box(122 - i * 6, 2, 4, 3);
    box(0, 7, 128, 1);
    for(int y = 0; y < 5; y++)
        for(int x = 0; x < 14; x++)
            if(s->br[y] >> x & 1) box(1 + x * 9, 9 + y * 5, 8, 4);
    box((int)s->pad - 11, 60, 22, 3);
    disc((int)s->x, (int)s->y, 1);
}
const Game g_breakout = {
    "Breakout", "Lewo/Prawo: paletka\nOK: wypusc pilke", 0, false,
    brk_init, brk_key, brk_tick, brk_draw, NULL};

// ==================== Space Invaders ====================
typedef struct {
    uint8_t al[4];
    uint16_t sh[4][4];
    int ax, ay, dir, lives, wave, inv, t;
    float px;
    int bx, by; // pocisk gracza, by<0 = brak
    struct {
        int x, y;
    } bomb[3];
    bool anim;
} Inv;
static const uint8_t INV_S[2][2][5] = {
    {{0x3C, 0x5A, 0x7E, 0x24, 0x42}, {0x3C, 0x5A, 0x7E, 0x24, 0x18}},
    {{0x24, 0x7E, 0xDB, 0x7E, 0x42}, {0xA5, 0x7E, 0x5A, 0x7E, 0x24}}};
static void inv_wave(Inv* s) {
    memset(s->al, 0xFF, 4);
    s->ax = 4;
    s->ay = 8 + clampi(s->wave, 0, 3) * 2;
    s->dir = 1;
    s->by = -1;
    for(int i = 0; i < 3; i++) s->bomb[i].y = -1;
    for(int i = 0; i < 4; i++) {
        s->sh[i][0] = 0x7FE;
        s->sh[i][1] = s->sh[i][2] = 0xFFF;
        s->sh[i][3] = 0xF0F;
    }
}
static void inv_init(void) {
    STATE(Inv);
    s->lives = 3;
    s->px = 60;
    inv_wave(s);
}
static void inv_key(int k, int ev) {
    STATE(Inv);
    if(k == KO && ev <= E_REP && s->by < 0) {
        s->bx = (int)s->px + 3;
        s->by = 56;
        beep(900, 20);
    }
}
static bool inv_shield(Inv* s, int x, int y) {
    for(int i = 0; i < 4; i++) {
        int cx = x - (13 + i * 30), cy = y - 50;
        if(cx < 0 || cx > 11 || cy < 0 || cy > 3 || !(s->sh[i][cy] >> cx & 1)) continue;
        for(int j = 0; j < 4; j++)
            if(abs(j - cy) < 2) s->sh[i][j] &= ~((7 << cx) >> 1);
        return true;
    }
    return false;
}
static void inv_tick(void) {
    STATE(Inv);
    s->px = clampf(s->px + 1.8f * (is_held(KR) - is_held(KL)), 0, 120);
    if(s->inv) s->inv--;
    for(int i = 0; i < 4 && s->by >= 0; i++) {
        s->by--;
        if(inv_shield(s, s->bx, s->by)) s->by = -1;
        int c = s->bx - s->ax, r = s->by - s->ay;
        if(s->by >= 0 && c >= 0 && r >= 0 && c / 11 < 8 && r / 7 < 4 && c % 11 < 8 &&
           r % 7 < 5 && (s->al[r / 7] >> (c / 11) & 1)) {
            s->al[r / 7] &= ~(1 << (c / 11));
            cg.score += (4 - r / 7) * 10;
            s->by = -1;
            beep(300, 40);
        }
    }
    int n = 0, lo = 8, hi = -1, bot = -1;
    for(int r = 0; r < 4; r++)
        for(int c = 0; c < 8; c++)
            if(s->al[r] >> c & 1) {
                n++;
                if(c < lo) lo = c;
                if(c > hi) hi = c;
                bot = r;
            }
    if(!n) {
        s->wave++;
        cg.score += 100;
        inv_wave(s);
        return;
    }
    if(++s->t >= clampi(n / 2 - s->wave, 1, 16)) {
        s->t = 0;
        s->anim = !s->anim;
        int nx = s->ax + s->dir * 2;
        if(nx + lo * 11 < 0 || nx + hi * 11 + 8 > 128) {
            s->dir = -s->dir;
            s->ay += 3;
            if(s->ay + bot * 7 + 5 >= 56) return finish(END_LOSE);
        } else
            s->ax = nx;
    }
    for(int i = 0; i < 3; i++) {
        if(s->bomb[i].y < 0) {
            int c = rnd(8);
            if(rnd(50)) continue;
            for(int r = 3; r >= 0; r--)
                if(s->al[r] >> c & 1) {
                    s->bomb[i].x = s->ax + c * 11 + 4;
                    s->bomb[i].y = s->ay + r * 7 + 5;
                    break;
                }
            continue;
        }
        s->bomb[i].y++;
        if(inv_shield(s, s->bomb[i].x, s->bomb[i].y) || s->bomb[i].y > 63)
            s->bomb[i].y = -1;
        else if(s->bomb[i].y >= 58 && !s->inv && abs(s->bomb[i].x - (int)s->px - 3) < 4) {
            s->bomb[i].y = -1;
            s->inv = 40;
            beep(120, 200);
            if(!--s->lives) return finish(END_LOSE);
        }
    }
}
static void inv_draw(void) {
    STATE(Inv);
    tiny(1, 1, cg.score);
    for(int i = 0; i < s->lives; i++) box(122 - i * 6, 2, 4, 3);
    for(int r = 0; r < 4; r++)
        for(int c = 0; c < 8; c++)
            if(s->al[r] >> c & 1) spr(s->ax + c * 11, s->ay + r * 7, INV_S[r < 2][s->anim], 5);
    for(int i = 0; i < 4; i++)
        for(int j = 0; j < 4; j++)
            for(int x = 0; x < 12; x++)
                if(s->sh[i][j] >> x & 1) px(13 + i * 30 + x, 50 + j);
    int p = (int)s->px;
    if(!(s->inv & 2)) box(p, 60, 7, 3), box(p + 3, 58, 1, 2);
    if(s->by >= 0) box(s->bx, s->by, 1, 4);
    for(int i = 0; i < 3; i++)
        if(s->bomb[i].y >= 0) box(s->bomb[i].x, s->bomb[i].y - 2, 2, 3);
}
const Game g_invaders = {
    "Space Invaders", "Lewo/Prawo: ruch\nOK: strzal", 0, false,
    inv_init, inv_key, inv_tick, inv_draw, NULL};

// ==================== Asteroids ====================
#define ROCKS 20
typedef struct {
    float x, y, vx, vy, a;
    int lives, inv, level, cool;
    struct {
        float x, y, vx, vy;
        int r;
    } k[ROCKS];
    struct {
        float x, y, vx, vy;
        int t;
    } b[4];
} Ast;
static void wrap(float* x, float* y) {
    if(*x < 0) *x += 128;
    if(*x >= 128) *x -= 128;
    if(*y < 0) *y += 64;
    if(*y >= 64) *y -= 64;
}
static void ast_rock(Ast* s, float x, float y, int r) {
    for(int i = 0; i < ROCKS; i++)
        if(!s->k[i].r) {
            float a = rnd(628) / 100.0f, v = (0.25f + 0.04f * clampi(s->level, 0, 8)) * (12 - r) / 6;
            s->k[i].x = x;
            s->k[i].y = y;
            s->k[i].vx = v * fcos(a);
            s->k[i].vy = v * fsin(a);
            s->k[i].r = r;
            return;
        }
}
static void ast_level(Ast* s) {
    s->level++;
    s->inv = 60;
    for(int i = 0; i < clampi(s->level + 1, 2, 5); i++)
        ast_rock(s, rnd(2) ? rnd(30) : 98 + rnd(30), rnd(64), 7);
}
static void ast_init(void) {
    STATE(Ast);
    s->x = 64;
    s->y = 32;
    s->a = -1.57f;
    s->lives = 3;
    ast_level(s);
}
static void ast_key(int k, int ev) {
    STATE(Ast);
    if(k != KO || ev > E_REP) return;
    for(int i = 0; i < 4; i++)
        if(!s->b[i].t) {
            float c = fcos(s->a), n = fsin(s->a);
            s->b[i].x = s->x + c * 4;
            s->b[i].y = s->y + n * 4;
            s->b[i].vx = c * 3 + s->vx;
            s->b[i].vy = n * 3 + s->vy;
            s->b[i].t = 22;
            beep(900, 20);
            break;
        }
}
static void ast_tick(void) {
    STATE(Ast);
    s->a += 0.17f * (is_held(KR) - is_held(KL));
    if(is_held(KU)) {
        s->vx += 0.09f * fcos(s->a);
        s->vy += 0.09f * fsin(s->a);
    }
    s->vx = clampf(s->vx * 0.985f, -2.5f, 2.5f);
    s->vy = clampf(s->vy * 0.985f, -2.5f, 2.5f);
    s->x += s->vx;
    s->y += s->vy;
    wrap(&s->x, &s->y);
    if(s->inv) s->inv--;
    for(int i = 0; i < 4; i++)
        if(s->b[i].t) {
            s->b[i].t--;
            s->b[i].x += s->b[i].vx;
            s->b[i].y += s->b[i].vy;
            wrap(&s->b[i].x, &s->b[i].y);
        }
    int n = 0;
    for(int i = 0; i < ROCKS; i++) {
        if(!s->k[i].r) continue;
        n++;
        s->k[i].x += s->k[i].vx;
        s->k[i].y += s->k[i].vy;
        wrap(&s->k[i].x, &s->k[i].y);
        float x = s->k[i].x, y = s->k[i].y;
        int r = s->k[i].r;
        for(int j = 0; j < 4; j++) {
            float dx = s->b[j].x - x, dy = s->b[j].y - y;
            if(s->b[j].t && dx * dx + dy * dy < (r + 1.5f) * (r + 1.5f)) {
                s->b[j].t = 0;
                s->k[i].r = 0;
                cg.score += r == 7 ? 20 : r == 4 ? 50 : 100;
                beep(200 + 40 * (8 - r), 50);
                if(r > 2) {
                    ast_rock(s, x, y, r == 7 ? 4 : 2);
                    ast_rock(s, x, y, r == 7 ? 4 : 2);
                }
                break;
            }
        }
        float dx = s->x - x, dy = s->y - y;
        if(s->k[i].r == r && !s->inv && dx * dx + dy * dy < (r + 2) * (r + 2)) {
            beep(120, 250);
            if(!--s->lives) return finish(END_LOSE);
            s->x = 64;
            s->y = 32;
            s->vx = s->vy = 0;
            s->inv = 70;
        }
    }
    if(!n) ast_level(s);
}
static void ast_draw(void) {
    STATE(Ast);
    tiny(1, 1, cg.score);
    for(int i = 0; i < s->lives; i++) box(122 - i * 6, 2, 4, 3);
    for(int i = 0; i < ROCKS; i++) {
        int r = s->k[i].r, ox = 0, oy = 0;
        if(!r) continue;
        for(int j = 0; j <= 8; j++) {
            float q = r * (((j + i) % 8 % 3) ? 1.0f : 0.72f), a = j * 0.7854f;
            int x = (int)(s->k[i].x + q * fcos(a)), y = (int)(s->k[i].y + q * fsin(a));
            if(j) line(ox, oy, x, y);
            ox = x;
            oy = y;
        }
    }
    for(int i = 0; i < 4; i++)
        if(s->b[i].t) box((int)s->b[i].x, (int)s->b[i].y, 2, 2);
    if(!(s->inv & 4)) {
        int p[3][2];
        for(int i = 0; i < 3; i++) {
            float a = s->a + (i == 1 ? 2.5f : i == 2 ? -2.5f : 0), l = i ? 4.5f : 6;
            p[i][0] = (int)(s->x + l * fcos(a));
            p[i][1] = (int)(s->y + l * fsin(a));
        }
        for(int i = 0; i < 3; i++) line(p[i][0], p[i][1], p[(i + 1) % 3][0], p[(i + 1) % 3][1]);
        if(is_held(KU))
            line((int)s->x, (int)s->y, (int)(s->x - 7 * fcos(s->a)), (int)(s->y - 7 * fsin(s->a)));
    }
}
const Game g_asteroids = {
    "Asteroids", "Lewo/Prawo: obrot\nGora: ciag  OK: strzal", 0, false,
    ast_init, ast_key, ast_tick, ast_draw, NULL};
