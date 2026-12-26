// 2048, Minesweeper, Sokoban, Simon, Memory, Tower of Hanoi, Mastermind
#include "cg.h"

static void no_tick(void) {
}

// ==================== 2048 ====================
typedef struct {
    uint8_t b[16];
    bool won;
} T48;
static void t48_add(T48* s) {
    int n = 0;
    for(int i = 0; i < 16; i++) n += !s->b[i];
    if(!n) return;
    n = rnd(n);
    for(int i = 0; i < 16; i++)
        if(!s->b[i] && !n--) {
            s->b[i] = rnd(10) ? 1 : 2;
            return;
        }
}
static void t48_init(void) {
    STATE(T48);
    t48_add(s);
    t48_add(s);
}
static bool t48_move(uint8_t* b, int k, int32_t* pts) {
    bool ch = false;
    for(int l = 0; l < 4; l++) {
        int idx[4], w = 0;
        bool merged = false;
        for(int i = 0; i < 4; i++) {
            int j = (k == KR || k == KD) ? 3 - i : i;
            idx[i] = (k == KL || k == KR) ? l * 4 + j : j * 4 + l;
        }
        for(int i = 0; i < 4; i++) {
            int v = b[idx[i]];
            if(!v) continue;
            b[idx[i]] = 0;
            if(w && !merged && b[idx[w - 1]] == v) {
                b[idx[w - 1]]++;
                *pts += 2 << v;
                merged = true;
                ch = true;
            } else {
                b[idx[w]] = v;
                if(w != i) ch = true;
                w++;
                merged = false;
            }
        }
    }
    return ch;
}
static void t48_key(int k, int ev) {
    STATE(T48);
    if(ev != E_PRESS || k > KR) return;
    int32_t pts = 0;
    if(!t48_move(s->b, k, &pts)) return;
    cg.score += pts;
    if(pts) beep(500, 20);
    t48_add(s);
    for(int i = 0; i < 16; i++)
        if(s->b[i] == 11 && !s->won) s->won = true, beep(1200, 300);
    for(int d = 0; d < 4; d++) {
        uint8_t t[16];
        memcpy(t, s->b, 16);
        if(t48_move(t, d, &pts)) return;
    }
    finish(s->won ? END_WIN : END_LOSE);
}
static void t48_draw(void) {
    STATE(T48);
    for(int i = 0; i < 16; i++) {
        int x = i % 4 * 21, y = i / 4 * 16, v = s->b[i];
        frm(x, y, 20, 15);
        if(!v) continue;
        if(v > 6) box(x, y, 20, 15), col(0);
        int n = 1 << v, w = n < 10 ? 3 : n < 100 ? 7 : n < 1000 ? 11 : n < 10000 ? 15 : 19;
        if(n < 1000) {
            char b[12];
            snprintf(b, sizeof b, "%d", n);
            strc(x + 10, y + 11, b);
        } else
            tiny(x + (21 - w) / 2, y + 5, n);
        col(1);
    }
    str(88, 10, "Punkty");
    strf(88, 21, "%d", (int)cg.score);
    if(s->won) str(88, 40, "Jest 2048!");
}
const Game g_2048 = {
    "2048", "Strzalki: przesun kafelki\nLacz takie same, zrob 2048", 0, false,
    t48_init, t48_key, no_tick, t48_draw, NULL};

// ==================== Minesweeper ====================
#define MW 16
#define MH 8
#define MINES 18
typedef struct {
    bool mine[128], open[128], flag[128], placed;
    int c, left;
} Mine;
static void mine_init(void) {
    STATE(Mine);
    s->c = 3 * MW + 7;
    s->left = MW * MH - MINES;
}
static int mine_cnt(const bool* a, int c) {
    int n = 0;
    for(int d = 0; d < 9; d++) {
        int x = c % MW + d % 3 - 1, y = c / MW + d / 3 - 1;
        if(x >= 0 && y >= 0 && x < MW && y < MH) n += a[y * MW + x];
    }
    return n;
}
static void mine_open(Mine* s, int c0) {
    uint8_t st[128];
    int n = 0;
    if(s->open[c0]) return;
    s->open[c0] = true;
    st[n++] = c0;
    while(n) {
        int c = st[--n];
        s->flag[c] = false;
        s->left--;
        cg.score++;
        if(mine_cnt(s->mine, c)) continue;
        for(int d = 0; d < 9; d++) {
            int x = c % MW + d % 3 - 1, y = c / MW + d / 3 - 1, e = y * MW + x;
            if(x < 0 || y < 0 || x >= MW || y >= MH || s->open[e]) continue;
            s->open[e] = true;
            st[n++] = e;
        }
    }
}
static void mine_key(int k, int ev) {
    STATE(Mine);
    if(k != KO) {
        if(ev > E_REP) return;
        int x = s->c % MW + (k == KR) - (k == KL), y = s->c / MW + (k == KD) - (k == KU);
        s->c = (y + MH) % MH * MW + (x + MW) % MW;
        return;
    }
    if(s->open[s->c]) return;
    if(ev == E_LONG) {
        s->flag[s->c] = !s->flag[s->c];
        beep(400, 30);
    }
    if(ev != E_SHORT || s->flag[s->c]) return;
    if(!s->placed) { // pierwszy ruch zawsze bezpieczny
        s->placed = true;
        for(int n = 0; n < MINES;) {
            int c = rnd(128);
            if(s->mine[c] || (abs(c % MW - s->c % MW) < 2 && abs(c / MW - s->c / MW) < 2))
                continue;
            s->mine[c] = true;
            n++;
        }
    }
    if(s->mine[s->c]) return finish(END_LOSE);
    mine_open(s, s->c);
    if(!s->left) {
        cg.score += 100;
        finish(END_WIN);
    }
}
static void mine_draw(void) {
    STATE(Mine);
    static const uint8_t FLAG[] = {0x18, 0x38, 0x78, 0x08, 0x3C},
                         BOMB[] = {0x54, 0x38, 0x7C, 0x38, 0x54};
    for(int c = 0; c < 128; c++) {
        int x = c % MW * 8, y = c / MW * 8;
        if(s->open[c]) {
            int n = mine_cnt(s->mine, c);
            if(n) tiny(x + 2, y + 1, n);
        } else {
            frm(x, y, 7, 7);
            if(cg.end && s->mine[c])
                spr(x, y + 1, BOMB, 5);
            else if(s->flag[c])
                spr(x, y + 1, FLAG, 5);
            else
                box(x + 3, y + 3, 1, 1);
        }
    }
    if(cg.frame % 16 < 11) {
        col(2);
        box(s->c % MW * 8, s->c / MW * 8, 7, 7);
        col(1);
    }
}
const Game g_mines = {
    "Minesweeper", "Strzalki: kursor\nOK: odkryj\nOK dlugo: flaga", 0, false,
    mine_init, mine_key, no_tick, mine_draw, NULL};

// ==================== Sokoban ====================
// Plansze wygenerowane i sprawdzone programem rozwiazujacym (tests/test.c)
const char* const SOKO[] = {
    "#########|#      ##|#      ##|#.#  ####|#  #$####|##.$@####|#########",
    "#########|#       #|# #  $ ##|### $  .#|####@#. #|#########",
    "#########|#      ##|## .  $.#|#### $$ #|#### #+ #|#########",
    "#########|#      ##|## $$  .#|###@$   #|#### ..##|#########",
    "#########|#     $+#|#   # $ #|#    .###|#  ######|#########",
    "#########|#     ###|#    .###|#.  .####|#$$$ ####|#@ ######|#########",
    "#########|#     .##|# $ .$ ##|##@#$.###|####  ###|#########",
    "#########|#    ####|# $ . $+#|# $  ####|# .######|#########",
    "#########|#     ###|#  $$.###|###@ $ ##|### .. ##|#########",
    "#########|#   ..###|#     $@#|#  $ $ ##|#. ######|#########",
    "#########|#   #####|#. .   ##|#  $$$  #|# . #@###|#########",
    "#########|####    #|##@$    #|###.$$  #|##.  ####|###.#####|#########",
    "#########|## ##  ##|#     $ #|#  .$$ .#|# ###@.##|#########",
    "#########|#  . ..##|#  #    #|# $ $ $ #|##@ #####|#########",
    "#########|#+###  ##|# . $  ##|#   $ $ #|#####  .#|#########",
    "########|### .  #|#      #|#  #.# #|##$$ $.#|##@ ####|########",
};
#define SOKO_N ((int)(sizeof(SOKO) / sizeof(*SOKO)))
int soko_count(void) {
    return SOKO_N;
}
typedef struct {
    char m[8][16];
    int w, h, x, y, level, moves, undo_n;
    uint8_t undo[256]; // kierunek | 4 gdy pchnieto
} Soko;
static void soko_load(Soko* s) {
    memset(s->m, '#', sizeof s->m);
    s->w = s->x = s->y = s->moves = s->undo_n = 0;
    int x = 0, y = 0;
    for(const char* p = SOKO[s->level]; *p; p++) {
        if(*p == '|') {
            x = 0;
            y++;
            continue;
        }
        char c = *p;
        if(c == '@' || c == '+') {
            s->x = x;
            s->y = y;
            c = c == '+' ? '.' : ' ';
        }
        s->m[y][x++] = c;
        if(x > s->w) s->w = x;
    }
    s->h = y + 1;
}
static void soko_init(void) {
    STATE(Soko);
    soko_load(s);
}
static bool is_box(char c) {
    return c == '$' || c == '*';
}
static void soko_mv(char* a, char* b) { // przenies skrzynie a -> b
    *a = *a == '*' ? '.' : ' ';
    *b = *b == '.' ? '*' : '$';
}
static void soko_key(int k, int ev) {
    STATE(Soko);
    if(k == KO) {
        if(ev == E_LONG) soko_load(s);
        if(ev != E_SHORT || !s->undo_n) return;
        int u = s->undo[--s->undo_n], d = u & 3;
        int dx = (d == KR) - (d == KL), dy = (d == KD) - (d == KU);
        if(u & 4) soko_mv(&s->m[s->y + dy][s->x + dx], &s->m[s->y][s->x]);
        s->x -= dx;
        s->y -= dy;
        return;
    }
    if(ev > E_REP) return;
    int dx = (k == KR) - (k == KL), dy = (k == KD) - (k == KU);
    char *a = &s->m[s->y + dy][s->x + dx], push = 0;
    if(*a == '#') return;
    if(is_box(*a)) {
        char* b = &s->m[s->y + 2 * dy][s->x + 2 * dx];
        if(*b == '#' || is_box(*b)) return;
        soko_mv(a, b);
        push = 4;
        beep(250, 20);
    }
    s->x += dx;
    s->y += dy;
    s->moves++;
    if(s->undo_n == 256) memmove(s->undo, s->undo + 1, 255), s->undo_n--;
    s->undo[s->undo_n++] = k | push;
    for(int i = 0; i < 128; i++)
        if(s->m[i / 16][i % 16] == '$') return;
    cg.score += 100;
    beep(880, 200);
    if(++s->level == SOKO_N) {
        s->level--;
        return finish(END_WIN);
    }
    soko_load(s);
}
static void soko_draw(void) {
    STATE(Soko);
    static const uint8_t MAN[] = {0x38, 0x38, 0x10, 0x7C, 0x10, 0x28, 0x44};
    int oy = (64 - s->h * 8) / 2;
    for(int y = 0; y < s->h; y++)
        for(int x = 0; x < s->w; x++) {
            int X = x * 8, Y = oy + y * 8;
            char c = s->m[y][x];
            if(c == '#') {
                for(int i = 0; i < 32; i++) px(X + i % 4 * 2 + (i / 4 & 1), Y + i / 4);
            } else if(c == '.')
                box(X + 3, Y + 3, 2, 2);
            else if(is_box(c)) {
                frm(X, Y, 8, 8);
                if(c == '*')
                    box(X + 2, Y + 2, 4, 4);
                else
                    line(X, Y, X + 7, Y + 7), line(X + 7, Y, X, Y + 7);
            }
        }
    spr(s->x * 8, oy + s->y * 8, MAN, 7);
    strf(78, 10, "Plansza %d", s->level + 1);
    strf(78, 21, "Ruchy %d", s->moves);
    str(78, 46, "OK cofnij");
    str(78, 57, "dlugo: reset");
}
const Game g_sokoban = {
    "Sokoban", "Przepchnij skrzynie na kropki\nOK: cofnij ruch\nOK dlugo: od nowa", 0, false,
    soko_init, soko_key, no_tick, soko_draw, NULL};

// ==================== Simon ====================
typedef struct {
    uint8_t seq[100];
    int len, pos, t, lit;
    bool input;
} Simon;
static const int SIM_F[] = {660, 262, 392, 523};
static void sim_next(Simon* s) {
    s->seq[s->len++] = rnd(4);
    s->pos = 0;
    s->input = false;
    s->t = -20;
    s->lit = -1;
}
static void sim_init(void) {
    STATE(Simon);
    sim_next(s);
}
static void sim_key(int k, int ev) {
    STATE(Simon);
    if(ev != E_PRESS || k > KR || !s->input) return;
    s->lit = k;
    s->t = 6;
    if(s->seq[s->pos] != k) return finish(END_LOSE);
    beep(SIM_F[k], 200);
    if(++s->pos == s->len) {
        cg.score = s->len;
        if(s->len == 100) return finish(END_WIN);
        sim_next(s);
        s->lit = k;
    }
}
static void sim_tick(void) {
    STATE(Simon);
    if(s->input) {
        if(s->t && !--s->t) s->lit = -1;
        return;
    }
    int on = clampi(13 - s->len / 2, 5, 13);
    if(++s->t < 0) {
        if(s->t == -12) s->lit = -1;
        return;
    }
    int p = s->t % (on + 4);
    if(p == 0) {
        if(s->pos == s->len) {
            s->pos = 0;
            s->t = 0;
            s->input = true;
            return;
        }
        s->lit = s->seq[s->pos++];
        beep(SIM_F[s->lit], on * 33);
    }
    if(p == on) s->lit = -1;
}
static void sim_draw(void) {
    STATE(Simon);
    static const int8_t P[4][2] = {{23, 1}, {23, 43}, {2, 22}, {44, 22}};
    for(int i = 0; i < 4; i++) {
        int x = P[i][0], y = P[i][1];
        frm(x, y, 20, 20);
        bool on = s->lit == i;
        if(on) box(x, y, 20, 20), col(0);
        for(int j = 0; j < 6; j++) {
            if(i < 2)
                box(x + 10 - j - (i ? 0 : 0), i ? y + 12 - j : y + 7 + j, j * 2 + 1, 1);
            else
                box(i == 2 ? x + 7 + j : x + 12 - j, y + 10 - j, 1, j * 2 + 1);
        }
        col(1);
    }
    strf(72, 14, "Runda %d", s->len);
    big(true);
    str(72, 36, s->input ? "Powtorz!" : "Patrz...");
}
const Game g_simon = {
    "Simon", "Zapamietaj kolejnosc\ni powtorz ja strzalkami", 0, false,
    sim_init, sim_key, sim_tick, sim_draw, NULL};

// ==================== Memory ====================
typedef struct {
    uint8_t card[18], up[18]; // up: 1 odkryta, 2 zdobyta
    int c, first, second, t, moves, left;
} Memo;
static const uint8_t PIC[9][8] = {
    {0x66, 0xFF, 0xFF, 0xFF, 0x7E, 0x3C, 0x18, 0x00}, // serce
    {0x18, 0x18, 0xFF, 0x7E, 0x3C, 0x7E, 0x66, 0xC3}, // gwiazda
    {0x3C, 0x42, 0xA5, 0x81, 0xA5, 0x99, 0x42, 0x3C}, // buzka
    {0x18, 0x3C, 0x7E, 0xFF, 0x42, 0x5A, 0x5A, 0x7E}, // dom
    {0x0E, 0x0A, 0x08, 0x08, 0x38, 0x78, 0x78, 0x30}, // nuta
    {0x1E, 0x3C, 0x78, 0x7E, 0x1C, 0x38, 0x60, 0x80}, // piorun
    {0x18, 0x3C, 0x7E, 0xFF, 0xFF, 0x18, 0x18, 0x3C}, // drzewo
    {0x3C, 0x7E, 0xE0, 0xC0, 0xC0, 0xE0, 0x7E, 0x3C}, // ksiezyc
    {0xC3, 0xE7, 0x7E, 0x3C, 0x3C, 0x7E, 0xE7, 0xC3}}; // krzyz
static void memo_init(void) {
    STATE(Memo);
    for(int i = 0; i < 18; i++) s->card[i] = i / 2;
    for(int i = 17; i > 0; i--) {
        int j = rnd(i + 1), t = s->card[i];
        s->card[i] = s->card[j];
        s->card[j] = t;
    }
    s->first = s->second = -1;
    s->left = 9;
}
static void memo_key(int k, int ev) {
    STATE(Memo);
    if(ev > E_REP) return;
    int x = s->c % 6, y = s->c / 6;
    if(k == KO) {
        if(ev != E_PRESS || s->second >= 0 || s->up[s->c]) return;
        s->up[s->c] = 1;
        if(s->first < 0) {
            s->first = s->c;
            return;
        }
        s->moves++;
        if(s->card[s->first] == s->card[s->c]) {
            s->up[s->first] = s->up[s->c] = 2;
            s->first = -1;
            beep(880, 80);
            if(!--s->left) {
                cg.score = clampi(118 - 2 * s->moves, 1, 100);
                finish(END_WIN);
            }
        } else {
            s->second = s->c;
            s->t = 25;
        }
        return;
    }
    x = (x + 6 + (k == KR) - (k == KL)) % 6;
    y = (y + 3 + (k == KD) - (k == KU)) % 3;
    s->c = y * 6 + x;
}
static void memo_tick(void) {
    STATE(Memo);
    if(s->second >= 0 && !--s->t) {
        s->up[s->first] = s->up[s->second] = 0;
        s->first = s->second = -1;
    }
}
static void memo_draw(void) {
    STATE(Memo);
    for(int i = 0; i < 18; i++) {
        int x = 1 + i % 6 * 15, y = 1 + i / 6 * 21;
        if(s->up[i] == 2)
            spr(x + 3, y + 6, PIC[s->card[i]], 8);
        else {
            frm(x, y, 14, 20);
            if(s->up[i])
                spr(x + 3, y + 6, PIC[s->card[i]], 8);
            else
                for(int j = 0; j < 40; j++) px(x + 3 + j % 5 * 2, y + 3 + j / 5 * 2);
        }
        if(s->c == i) {
            col(2);
            box(x, y, 14, 20);
            col(1);
        }
    }
    str(95, 10, "Proby");
    strf(95, 21, "%d", s->moves);
    str(95, 38, "Pary");
    strf(95, 49, "%d/9", 9 - s->left);
}
const Game g_memory = {
    "Memory", "Znajdz pary obrazkow\nStrzalki i OK", 0, false,
    memo_init, memo_key, memo_tick, memo_draw, NULL};

// ==================== Tower of Hanoi ====================
typedef struct {
    uint8_t peg[3][8];
    int n[3], c, held_disc, discs, moves;
} Han;
static void han_level(Han* s) {
    memset(s->n, 0, sizeof s->n);
    for(int i = s->discs; i > 0; i--) s->peg[0][s->n[0]++] = i;
    s->held_disc = s->moves = s->c = 0;
}
static void han_init(void) {
    STATE(Han);
    s->discs = 3;
    han_level(s);
}
static void han_key(int k, int ev) {
    STATE(Han);
    if(ev != E_PRESS) return;
    if(k == KL) s->c = (s->c + 2) % 3;
    if(k == KR) s->c = (s->c + 1) % 3;
    if(k < KO) return;
    int* n = &s->n[s->c];
    if(!s->held_disc) {
        if(*n) s->held_disc = s->peg[s->c][--*n];
        return;
    }
    if(*n && s->peg[s->c][*n - 1] < s->held_disc) return beep(130, 100);
    s->peg[s->c][(*n)++] = s->held_disc;
    s->held_disc = 0;
    s->moves++;
    beep(400, 20);
    if(s->n[2] == s->discs) {
        cg.score += 100 * ((1 << s->discs) - 1) / s->moves;
        if(s->discs == 7) return finish(END_WIN);
        s->discs++;
        beep(880, 200);
        han_level(s);
    }
}
static void han_draw(void) {
    STATE(Han);
    for(int p = 0; p < 3; p++) {
        int x = 21 + p * 43;
        box(x, 26, 1, 35);
        for(int i = 0; i < s->n[p]; i++) {
            int w = s->peg[p][i] * 5 + 4;
            box(x - w / 2, 57 - i * 5, w | 1, 4);
        }
    }
    box(0, 61, 128, 3);
    int x = 21 + s->c * 43;
    if(s->held_disc) {
        int w = s->held_disc * 5 + 4;
        box(x - w / 2, 19, w | 1, 4);
    } else
        for(int i = 0; i < 4; i++) box(x - i, 23 - i, i * 2 + 1, 1);
    strf(2, 9, "Krazki: %d", s->discs);
    strf(74, 9, "Ruchy: %d", s->moves);
}
const Game g_hanoi = {
    "Tower of Hanoi", "Przenies wieze na prawo\nLewo/Prawo: wybor slupka\nOK: wez / poloz krazek", 0, false,
    han_init, han_key, no_tick, han_draw, NULL};

// ==================== Mastermind ====================
typedef struct {
    uint8_t code[4], g[10][4], hit[10], near_[10];
    int row, c;
} Mast;
static void mast_init(void) {
    STATE(Mast);
    for(int i = 0; i < 4; i++) {
        s->code[i] = 1 + rnd(6);
        s->g[0][i] = 1;
    }
}
static void mast_key(int k, int ev) {
    STATE(Mast);
    if(ev > E_REP) return;
    uint8_t* g = s->g[s->row];
    if(k == KU) g[s->c] = g[s->c] % 6 + 1;
    if(k == KD) g[s->c] = (g[s->c] + 4) % 6 + 1;
    if(k == KL) s->c = (s->c + 3) % 4;
    if(k == KR) s->c = (s->c + 1) % 4;
    if(k != KO || ev != E_PRESS) return;
    int hit = 0, same = 0;
    for(int i = 0; i < 4; i++) hit += g[i] == s->code[i];
    for(int v = 1; v < 7; v++) {
        int a = 0, b = 0;
        for(int i = 0; i < 4; i++) a += g[i] == v, b += s->code[i] == v;
        same += a < b ? a : b;
    }
    s->hit[s->row] = hit;
    s->near_[s->row] = same - hit;
    beep(300 + hit * 150, 60);
    if(hit == 4) {
        cg.score = (10 - s->row) * 10;
        return finish(END_WIN);
    }
    if(s->row == 9) return finish(END_LOSE);
    s->row++;
    memcpy(s->g[s->row], g, 4);
}
static void mast_draw(void) {
    STATE(Mast);
    for(int r = 0; r <= s->row; r++) {
        int x = r % 5 * 26, y = r / 5 * 27;
        for(int i = 0; i < 4; i++) {
            if(r == s->row && !cg.end && i == s->c) box(x + i * 6, y, 5, 9), col(0);
            tiny(x + 1 + i * 6, y + 2, s->g[r][i]);
            col(1);
        }
        if(r < s->row || cg.end)
            for(int i = 0; i < 4; i++) {
                if(i < s->hit[r])
                    box(x + i * 6, y + 11, 4, 4);
                else if(i < s->hit[r] + s->near_[r])
                    frm(x + i * 6, y + 11, 4, 4);
                else
                    px(x + i * 6 + 1, y + 13);
            }
    }
    if(cg.end) {
        str(2, 63, "Kod:");
        for(int i = 0; i < 4; i++) tiny(26 + i * 6, 57, s->code[i]);
        return;
    }
    box(1, 57, 4, 4);
    str(8, 63, "na miejscu");
    frm(64, 57, 4, 4);
    str(71, 63, "zle miejsce");
}
const Game g_mastermind = {
    "Mastermind", "Zgadnij kod z cyfr 1-6\nGora/Dol: cyfra\nLewo/Prawo  OK: sprawdz", 0, false,
    mast_init, mast_key, no_tick, mast_draw, NULL};
