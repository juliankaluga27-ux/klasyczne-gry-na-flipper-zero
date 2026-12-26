// Gry z klodka. Maly ekran: Pac-Man, Chess, Sudoku. Zyroskop: Labyrinth, Doodle Jump.
#include "cg.h"
#include "chess.h"

static void no_key(int k, int ev) {
    (void)k;
    (void)ev;
}
static void no_tick(void) {
}

// ==================== Pac-Man ====================
#define PW 21
#define PH 11
const char* const PAC_MAP[PH] = {
    "#####################", "#o........#........o#", "#.###.###.#.###.###.#",
    "#...................#", "#.###.#.##-##.#.###.#", " .....#.#   #.#..... ",
    "#.###.#.#####.#.###.#", "#.........P.........#", "#.###.###.#.###.###.#",
    "#o........#........o#", "#####################"};
typedef struct {
    int x, y, d; // pole i kierunek
    int f; // przesuniecie 0..4 px w strone d
    int wait; // duch: czas w domku
} Actor;
typedef struct {
    uint8_t dot[PH][PW];
    Actor p, g[4];
    int want, left, lives, scare, combo, level, ready;
} Pac;
static const int8_t DX[] = {0, 0, -1, 1}, DY[] = {-1, 1, 0, 0};
static bool pac_wall(int x, int y, bool ghost) {
    char c = PAC_MAP[y][(x + PW) % PW];
    return c == '#' || (c == '-' && !ghost);
}
static void pac_place(Pac* s) {
    s->p = (Actor){10, 7, KL, 0, 0};
    s->want = KL;
    for(int i = 0; i < 4; i++) s->g[i] = (Actor){10, i ? 5 : 3, i ? KU : KL, 0, i * 60};
    s->scare = 0;
    s->ready = 40;
}
static void pac_level(Pac* s) {
    s->left = 0;
    for(int y = 0; y < PH; y++)
        for(int x = 0; x < PW; x++) {
            char c = PAC_MAP[y][x];
            s->dot[y][x] = c == '.' ? 1 : c == 'o' ? 2 : 0;
            s->left += s->dot[y][x] > 0;
        }
    pac_place(s);
}
static void pac_init(void) {
    STATE(Pac);
    s->lives = 3;
    pac_level(s);
}
static void pac_key(int k, int ev) {
    STATE(Pac);
    if(ev == E_PRESS && k <= KR) s->want = k;
}
static void pac_step(Actor* a) {
    if(++a->f == 5) {
        a->f = 0;
        a->x = (a->x + DX[a->d] + PW) % PW;
        a->y += DY[a->d];
    }
}
static void pac_ghost(Pac* s, int i) {
    Actor* g = &s->g[i];
    if(g->wait) {
        g->wait--;
        return;
    }
    if(!g->f) {
        int tx = s->p.x, ty = s->p.y, best = 1 << 20, bd = g->d ^ 1;
        bool home = g->y == 5 && g->x > 8 && g->x < 12;
        if(i == 1) tx += DX[s->p.d] * 4, ty += DY[s->p.d] * 4;
        if(i == 2 && cg.frame % 600 < 200) tx = 1, ty = 9;
        if(home) tx = 10, ty = 3;
        for(int d = 0; d < 4; d++) {
            if(!home && d == (g->d ^ 1)) continue;
            int x = g->x + DX[d], y = g->y + DY[d];
            if(pac_wall(x, y, home)) continue;
            int v = (x - tx) * (x - tx) + (y - ty) * (y - ty);
            if(!home && (s->scare || (i == 3 && rnd(2)))) v = rnd(1000);
            if(v < best) best = v, bd = d;
        }
        g->d = bd;
    }
    pac_step(g);
}
static void pac_tick(void) {
    STATE(Pac);
    if(s->ready) {
        s->ready--;
        return;
    }
    Actor* p = &s->p;
    if(!p->f) {
        int d = s->dot[p->y][p->x];
        if(d) {
            s->dot[p->y][p->x] = 0;
            cg.score += d == 2 ? 50 : 10;
            beep(d == 2 ? 300 : 700, 10);
            if(d == 2) s->scare = clampi(200 - s->level * 20, 60, 200), s->combo = 0;
            if(!--s->left) {
                s->level++;
                cg.score += 500;
                return pac_level(s);
            }
        }
        if(!pac_wall(p->x + DX[s->want], p->y + DY[s->want], false)) p->d = s->want;
        if(!pac_wall(p->x + DX[p->d], p->y + DY[p->d], false)) pac_step(p);
    } else {
        if(s->want == (p->d ^ 1)) { // natychmiastowe zawrocenie
            p->x = (p->x + DX[p->d] + PW) % PW;
            p->y += DY[p->d];
            p->d = s->want;
            p->f = 5 - p->f;
        }
        pac_step(p);
    }
    if(s->scare) s->scare--;
    int skip = s->scare ? 2 : clampi(6 + s->level * 2, 6, 14);
    for(int i = 0; i < 4; i++) {
        if(cg.frame % skip) pac_ghost(s, i);
        Actor* g = &s->g[i];
        int dx = (g->x - p->x) * 5 + DX[g->d] * g->f - DX[p->d] * p->f;
        int dy = (g->y - p->y) * 5 + DY[g->d] * g->f - DY[p->d] * p->f;
        if(abs(dx) + abs(dy) > 3) continue;
        if(s->scare) {
            cg.score += 200 << clampi(s->combo++, 0, 3);
            beep(1000, 80);
            *g = (Actor){10, 5, KU, 0, 60};
        } else {
            beep(130, 300);
            if(!--s->lives) return finish(END_LOSE);
            return pac_place(s);
        }
    }
}
static void pac_draw(void) {
    STATE(Pac);
    const int oy = 4;
    for(int y = 0; y < PH; y++)
        for(int x = 0; x < PW; x++) {
            int X = x * 5, Y = oy + y * 5;
            if(PAC_MAP[y][x] == '#') { // tylko krawedzie scian
                for(int d = 0; d < 4; d++) {
                    int nx = x + DX[d], ny = y + DY[d];
                    if(nx < 0 || ny < 0 || nx >= PW || ny >= PH || PAC_MAP[ny][nx] == '#') continue;
                    if(d < 2)
                        box(X, Y + d * 4, 5, 1);
                    else
                        box(X + (d - 2) * 4, Y, 1, 5);
                }
            } else if(PAC_MAP[y][x] == '-')
                box(X, Y + 2, 5, 1);
            else if(s->dot[y][x] == 1)
                px(X + 2, Y + 2);
            else if(s->dot[y][x] == 2 && cg.frame % 10 < 7)
                box(X + 1, Y + 1, 3, 3);
        }
    Actor* p = &s->p;
    int X = p->x * 5 + DX[p->d] * p->f + 2, Y = oy + p->y * 5 + DY[p->d] * p->f + 2;
    disc(X, Y, 2);
    if(cg.frame % 6 < 4) {
        col(0);
        px(X + DX[p->d], Y + DY[p->d]);
        px(X + DX[p->d] * 2, Y + DY[p->d] * 2);
        col(1);
    }
    for(int i = 0; i < 4; i++) {
        Actor* g = &s->g[i];
        int gx = g->x * 5 + DX[g->d] * g->f, gy = oy + g->y * 5 + DY[g->d] * g->f;
        col(0);
        box(gx, gy, 5, 5);
        col(1);
        bool hollow = s->scare > 40 || (s->scare & 4);
        if(hollow)
            frm(gx, gy, 5, 5);
        else {
            box(gx + 1, gy, 3, 1);
            box(gx, gy + 1, 5, 3);
            for(int j = 0; j < 3; j++) px(gx + j * 2, gy + 4);
            col(0);
            px(gx + 1, gy + 1);
            px(gx + 3, gy + 1);
            col(1);
        }
    }
    tiny(107, 5, cg.score);
    for(int i = 0; i < s->lives; i++) disc(109 + i * 7, 18, 2);
    tiny(107, 54, s->level + 1);
    if(s->ready) {
        col(0);
        box(30, 26, 46, 11);
        col(1);
        str(37, 35, "Gotowy!");
    }
}
const Game g_pacman = {
    "Pac-Man", "Strzalki: kierunek\nZjedz wszystkie kropki", LOCK_SCREEN, false,
    pac_init, pac_key, pac_tick, pac_draw, NULL};

// ==================== Chess ====================
typedef struct {
    Pos p;
    int cur, from, cap, nomove;
    uint16_t last;
    bool check;
    volatile bool think;
} Chs;
static void chs_init(void) {
    STATE(Chs);
    chess_start(&s->p);
    s->cur = 52;
    s->from = -1;
}
static void chs_apply(Chs* s, uint16_t m) {
    int v = abs(s->p.b[m >> 6]), pawn = abs(s->p.b[m & 63]) == 1;
    static const uint8_t P[] = {0, 1, 3, 3, 5, 9, 0};
    if(s->p.side == 1) cg.score += P[v];
    chess_do(&s->p, m);
    s->last = m;
    s->nomove = v || pawn ? 0 : s->nomove + 1;
    s->check = chess_check(&s->p, s->p.side);
    beep(s->check ? 900 : 450, 50);
    if(!chess_any_legal(&s->p)) {
        if(!s->check) return finish(END_DRAW);
        if(s->p.side == -1) cg.score += 100;
        return finish(s->p.side == -1 ? END_WIN : END_LOSE);
    }
    int mat = 0;
    for(int i = 0; i < 64; i++) mat += abs(s->p.b[i]) == 6 ? 0 : abs(s->p.b[i]);
    if(s->nomove >= 100 || !mat) return finish(END_DRAW);
    s->think = s->p.side == -1;
}
static void chs_key(int k, int ev) {
    STATE(Chs);
    if(ev > E_REP) return;
    if(k != KO) {
        int x = (s->cur % 8 + 8 + (k == KR) - (k == KL)) % 8;
        int y = (s->cur / 8 + 8 + (k == KD) - (k == KU)) % 8;
        s->cur = y * 8 + x;
        return;
    }
    if(ev != E_PRESS || s->think) return;
    if(s->p.b[s->cur] > 0) {
        s->from = s->from == s->cur ? -1 : s->cur;
        return;
    }
    if(s->from < 0) return;
    uint16_t mv[MAX_MOVES], m = (uint16_t)(s->from | s->cur << 6);
    int n = chess_moves(&s->p, mv, false);
    for(int i = 0; i < n; i++) {
        Pos q = s->p;
        if(mv[i] == m && chess_do(&q, m)) {
            s->from = -1;
            chs_apply(s, m);
            return;
        }
    }
    beep(140, 80);
}
static void chs_bg(void) { // poza mutexem: ekran odswieza sie w trakcie liczenia
    STATE(Chs);
    if(!s->think || cg.frame % 4) return;
    Pos p = s->p;
    uint16_t m = chess_best(&p, 2, plat_rand);
    if(m) {
        s->cur = m >> 6;
        chs_apply(s, m);
    }
}
static void chs_draw(void) {
    STATE(Chs);
    static const uint8_t PC[7][7] = {
        {0},
        {0x00, 0x00, 0x18, 0x3C, 0x18, 0x3C, 0x7E},
        {0x10, 0x3C, 0x6E, 0x7E, 0x1C, 0x3C, 0x7E},
        {0x18, 0x34, 0x3C, 0x18, 0x18, 0x3C, 0x7E},
        {0x5A, 0x7E, 0x3C, 0x3C, 0x3C, 0x7E, 0x7E},
        {0x5A, 0x5A, 0x7E, 0x3C, 0x3C, 0x3C, 0x7E},
        {0x18, 0x3C, 0x18, 0x7E, 0x7E, 0x3C, 0x7E}};
    for(int i = 0; i < 64; i++) {
        int x = i % 8 * 8, y = i / 8 * 8, v = s->p.b[i];
        const uint8_t* q = PC[abs(v)];
        if((i % 8 + i / 8) & 1)
            for(int j = 0; j < 32; j++) px(x + j % 4 * 2 + (j / 4 & 1), y + j / 4);
        if(!v) continue;
        // biala obwodka oddziela figure od szachownicy
        col(0);
        for(int d = (i % 8 + i / 8) & 1 ? 0 : 9; d < 9; d++)
            for(int r = 0; r < 7; r++)
                for(int c = 0; c < 8; c++) {
                    int X = c + d % 3 - 1, Y = r + d / 3 - 1;
                    if((q[r] & (0x80 >> c)) && X >= 0 && X < 8 && Y >= 0 && Y < 8) px(x + X, y + Y);
                }
        col(1);
        for(int r = 0; r < 7; r++)
            for(int c = 0; c < 8; c++) {
                if(!(q[r] & (0x80 >> c))) continue;
                bool inner = r > 0 && r < 6 && (q[r - 1] & (0x80 >> c)) && (q[r + 1] & (0x80 >> c)) &&
                             (q[r] & (0x100 >> c)) && (q[r] & (0x40 >> c));
                if(v < 0 || !inner) px(x + c, y + r);
            }
    }
    box(64, 0, 1, 64);
    if(s->from >= 0) frm(s->from % 8 * 8, s->from / 8 * 8, 8, 8);
    if(cg.frame % 14 < 9) {
        col(2);
        frm(s->cur % 8 * 8, s->cur / 8 * 8, 8, 8);
        col(1);
    }
    str(69, 10, s->think ? "Mysle..." : "Twoj ruch");
    if(s->check) str(69, 21, "SZACH!");
    if(s->last) {
        char b[12];
        snprintf(b, sizeof b, "%c%d-%c%d", 'a' + (s->last & 7), 8 - (s->last >> 3 & 7),
                 'a' + (s->last >> 6 & 7), 8 - (s->last >> 9 & 7));
        str(69, 34, b);
    }
    static const char* const N[] = {"", "pion", "skoczek", "goniec", "wieza", "hetman", "krol"};
    str(69, 50, N[abs(s->p.b[s->cur])]);
    if(s->p.b[s->cur]) str(69, 60, s->p.b[s->cur] > 0 ? "(bialy)" : "(czarny)");
}
const Game g_chess = {
    "Chess", "Grasz bialymi\nOK: wez figure, OK: postaw\nPion zmienia sie w hetmana", LOCK_SCREEN, false,
    chs_init, chs_key, no_tick, chs_draw, chs_bg};

// ==================== Sudoku ====================
typedef struct {
    uint8_t v[81];
    bool fix[81], edit;
    int c, t;
} Sud;
static void shuffle3(uint8_t* o) { // permutacja wierszy w pasach i pasow
    uint8_t band[3] = {0, 1, 2};
    for(int i = 2; i > 0; i--) {
        int j = rnd(i + 1), t = band[i];
        band[i] = band[j];
        band[j] = t;
    }
    for(int b = 0; b < 3; b++) {
        uint8_t in[3] = {0, 1, 2};
        for(int i = 2; i > 0; i--) {
            int j = rnd(i + 1), t = in[i];
            in[i] = in[j];
            in[j] = t;
        }
        for(int i = 0; i < 3; i++) o[b * 3 + i] = band[b] * 3 + in[i];
    }
}
static uint16_t sud_cand(const uint8_t* v, int i) {
    uint16_t m = 0;
    int r = i / 9, c = i % 9, b = r / 3 * 27 + c / 3 * 3;
    for(int j = 0; j < 9; j++) {
        if(r * 9 + j != i) m |= 1 << v[r * 9 + j];
        if(j * 9 + c != i) m |= 1 << v[j * 9 + c];
        int k = b + j / 3 * 9 + j % 3;
        if(k != i) m |= 1 << v[k];
    }
    return ~m & 0x3FE;
}
// Czy pole da sie odtworzyc sama logika? Rozwiazuje "pojedynczymi" kandydatami,
// wiec zagadka ma zawsze dokladnie jedno rozwiazanie i nie wymaga zgadywania.
static bool sud_solvable(const uint8_t* src) {
    uint8_t v[81];
    memcpy(v, src, 81);
    bool ch = true, full = false;
    while(ch) {
        ch = false;
        full = true;
        for(int i = 0; i < 81; i++) {
            if(v[i]) continue;
            uint16_t m = sud_cand(v, i);
            if(m && !(m & (m - 1))) {
                v[i] = __builtin_ctz(m);
                ch = true;
            } else
                full = false;
        }
    }
    return full;
}
static void sud_init(void) {
    STATE(Sud);
    uint8_t r[9], c[9], d[9], ord[81];
    shuffle3(r);
    shuffle3(c);
    shuffle3(d);
    for(int i = 0; i < 81; i++) {
        int y = r[i / 9], x = c[i % 9];
        s->v[i] = d[(y * 3 + y / 3 + x) % 9] + 1;
        ord[i] = i;
    }
    for(int i = 80; i > 0; i--) {
        int j = rnd(i + 1), t = ord[i];
        ord[i] = ord[j];
        ord[j] = t;
    }
    int removed = 0;
    for(int i = 0; i < 81 && removed < 46; i++) {
        int old = s->v[ord[i]];
        s->v[ord[i]] = 0;
        if(sud_solvable(s->v))
            removed++;
        else
            s->v[ord[i]] = old;
    }
    for(int i = 0; i < 81; i++) s->fix[i] = s->v[i];
    s->c = 40;
}
static bool sud_bad(const uint8_t* v, int i) {
    return v[i] && !(sud_cand(v, i) >> v[i] & 1);
}
static void sud_key(int k, int ev) {
    STATE(Sud);
    if(ev == E_LONG && k == KO && !s->fix[s->c]) s->v[s->c] = 0, s->edit = false;
    if(ev > E_REP) return;
    if(k == KO) {
        if(ev != E_PRESS) return;
        if(s->fix[s->c]) return beep(140, 60);
        s->edit = !s->edit;
        if(s->edit) return;
        for(int i = 0; i < 81; i++)
            if(!s->v[i] || sud_bad(s->v, i)) return;
        cg.score = clampi(1000 - s->t / 30, 100, 1000);
        return finish(END_WIN);
    }
    if(s->edit) {
        int d = (k == KU || k == KR) ? 1 : 9;
        s->v[s->c] = (s->v[s->c] + d) % 10;
        return;
    }
    int x = (s->c % 9 + 9 + (k == KR) - (k == KL)) % 9;
    int y = (s->c / 9 + 9 + (k == KD) - (k == KU)) % 9;
    s->c = y * 9 + x;
}
static void sud_tick(void) {
    STATE(Sud);
    s->t++;
}
static void sud_draw(void) {
    STATE(Sud);
    for(int i = 0; i < 4; i++) box(i * 21, 0, 1, 64), box(0, i * 21, 64, 1);
    for(int i = 0; i < 81; i++) {
        int x = 1 + i % 9 * 7, y = 1 + i / 9 * 7;
        if(s->v[i]) {
            tiny(x + 1, y, s->v[i]);
            if(!s->fix[i]) px(x + 5, y + 5);
        }
        if(i == s->c && (s->edit || cg.frame % 14 < 9)) {
            col(2);
            box(x, y - 0, 6, 6);
            col(1);
        }
    }
    int v = s->v[s->c], left = 0;
    for(int i = 0; i < 81; i++) left += !s->v[i];
    str(70, 9, s->edit ? "Gora/Dol:" : "OK: wpisz");
    str(70, 19, s->edit ? "zmien, OK" : "dlugo: czysc");
    big(true);
    if(v) strf(70, 36, sud_bad(s->v, s->c) ? "%d !" : "%d", v);
    big(false);
    strf(70, 50, "Puste: %d", left);
    char b[24];
    snprintf(b, sizeof b, "%d:%02d", s->t / 1800, s->t / 30 % 60);
    str(70, 61, b);
}
const Game g_sudoku = {
    "Sudoku", "OK: wpisz / zatwierdz\nGora/Dol: zmien cyfre\nKropka = twoja cyfra", LOCK_SCREEN, false,
    sud_init, sud_key, sud_tick, sud_draw, NULL};

// ==================== Labyrinth ====================
#define LW 16
#define LH 8
const char* const LAB[][LH] = {
    {"################", "#S   #    O    #", "#  O #  #      #", "#    #  #  #####", "#  ###  #      #",
     "#       #O     #", "#O      #     G#", "################"},
    {"################", "#S  #     #   G#", "#   #  O  #    #", "#   #     #  O #", "#      #       #",
     "#  O   #       #", "#      #   O   #", "################"},
    {"################", "#S     O       #", "#####      ##  #", "#O     #####   #", "#   ####O      #",
     "#   #      #####", "#       O     G#", "################"},
    {"################", "#    O     #  G#", "#  #    #  #   #", "#  ######  # O #", "#S #    O  #   #",
     "####  #        #", "#O        #   O#", "################"},
    {"################", "#S  #O     #   #", "#   #  ##    O #", "# O #  #O  #   #", "#   #  #   #  ##",
     "#      #  O#   #", "#O     #     OG#", "################"}};
int lab_count(void) {
    return (int)(sizeof(LAB) / sizeof(*LAB));
}
typedef struct {
    float x, y, vx, vy;
    int level, lives, t, sx, sy;
} Lab;
static void lab_spawn(Lab* s) {
    s->x = s->sx * 8 + 4;
    s->y = s->sy * 8 + 4;
    s->vx = s->vy = 0;
}
static void lab_level(Lab* s) {
    for(int i = 0; i < LW * LH; i++)
        if(LAB[s->level][i / LW][i % LW] == 'S') s->sx = i % LW, s->sy = i / LW;
    s->t = 0;
    lab_spawn(s);
}
static void lab_init(void) {
    STATE(Lab);
    s->lives = 5;
    lab_level(s);
}
static bool lab_wall(Lab* s, float x, float y) {
    for(int i = 0; i < 4; i++) {
        int cx = (int)(x + (i & 1 ? 2.4f : -2.4f)) / 8, cy = (int)(y + (i & 2 ? 2.4f : -2.4f)) / 8;
        if(cx < 0 || cy < 0 || cx >= LW || cy >= LH || LAB[s->level][cy][cx] == '#') return true;
    }
    return false;
}
static void lab_tick(void) {
    STATE(Lab);
    s->t++;
    s->vx = clampf((s->vx + cg.tx * 0.14f) * 0.965f, -2, 2);
    s->vy = clampf((s->vy + cg.ty * 0.14f) * 0.965f, -2, 2);
    if(lab_wall(s, s->x + s->vx, s->y))
        s->vx *= -0.3f;
    else
        s->x += s->vx;
    if(lab_wall(s, s->x, s->y + s->vy))
        s->vy *= -0.3f;
    else
        s->y += s->vy;
    int cx = (int)s->x / 8, cy = (int)s->y / 8;
    char c = LAB[s->level][cy][cx];
    float dx = s->x - (cx * 8 + 4), dy = s->y - (cy * 8 + 4), d = dx * dx + dy * dy;
    if(c == 'O' && d < 9) {
        beep(130, 250);
        if(!--s->lives) return finish(END_LOSE);
        lab_spawn(s);
    }
    if(c == 'G' && d < 12) {
        cg.score += 100 + clampi(300 - s->t / 10, 0, 300);
        beep(880, 250);
        if(++s->level == lab_count()) return finish(END_WIN);
        lab_level(s);
    }
}
static void lab_draw(void) {
    STATE(Lab);
    if(s->level >= lab_count()) return;
    for(int i = 0; i < LW * LH; i++) {
        int x = i % LW * 8, y = i / LW * 8;
        char c = LAB[s->level][i / LW][i % LW];
        if(c == '#')
            for(int j = 0; j < 32; j++) px(x + j % 4 * 2 + (j / 4 & 1), y + j / 4);
        if(c == 'O') disc(x + 4, y + 4, 3);
        if(c == 'G') frm(x, y, 8, 8), frm(x + 2, y + 2, 4, 4);
    }
    col(0);
    box(0, 0, 8 * s->lives + 2, 7);
    col(1);
    for(int i = 0; i < s->lives; i++) circ(4 + i * 8, 3, 2);
    col(0);
    disc((int)s->x, (int)s->y, 2);
    col(1);
    circ((int)s->x, (int)s->y, 2);
}
const Game g_labyrinth = {
    "Labyrinth", "Przechylaj Flippera i doturlaj\nkulke do kwadratu.\nOmijaj dziury!", LOCK_GYRO, false,
    lab_init, no_key, lab_tick, lab_draw, NULL};

// ==================== Doodle Jump ====================
#define PLATS 9
typedef struct {
    float x, y, vy, cam, high;
    struct {
        float x, y, v;
        bool gone, weak;
    } p[PLATS];
    bool left;
} Doo;
static void doo_plat(Doo* s, int i, float y) {
    int hard = clampi((int)(-y / 200), 0, 8);
    s->p[i].y = y;
    s->p[i].x = rnd(51);
    s->p[i].v = rnd(10) < hard ? 0.6f : 0;
    s->p[i].weak = rnd(14) < hard;
    s->p[i].gone = false;
}
static void doo_init(void) {
    STATE(Doo);
    for(int i = 0; i < PLATS; i++) doo_plat(s, i, 120 - i * 17);
    s->p[0].x = 25;
    s->x = 32;
    s->y = 100;
}
static void doo_tick(void) {
    STATE(Doo);
    s->x += cg.tx * 2.8f;
    if(cg.tx < -0.1f) s->left = true;
    if(cg.tx > 0.1f) s->left = false;
    if(s->x < 0) s->x += 64;
    if(s->x >= 64) s->x -= 64;
    float old = s->y;
    s->vy = clampf(s->vy + 0.2f, -6, 4.5f);
    s->y += s->vy;
    float top = s->cam;
    for(int i = 0; i < PLATS; i++) {
        s->p[i].x += s->p[i].v;
        if(s->p[i].x < 0 || s->p[i].x > 50) s->p[i].v = -s->p[i].v, s->p[i].x = clampf(s->p[i].x, 0, 50);
        if(s->vy > 0 && !s->p[i].gone && old <= s->p[i].y && s->y >= s->p[i].y &&
           s->x + 3 > s->p[i].x && s->x - 3 < s->p[i].x + 13) {
            s->y = s->p[i].y;
            s->vy = -4.3f;
            s->p[i].gone = s->p[i].weak;
            beep(550, 25);
        }
        if(s->p[i].y < top) top = s->p[i].y;
    }
    if(s->y - 55 < s->cam) s->cam = s->y - 55;
    for(int i = 0; i < PLATS; i++)
        if(s->p[i].y > s->cam + 130) {
            top -= 16 + rnd(clampi(4 + (int)(-top / 150), 4, 16));
            doo_plat(s, i, top);
        }
    if(-s->cam > s->high) s->high = -s->cam;
    cg.score = (int)(s->high / 4);
    if(s->y > s->cam + 134) finish(END_LOSE);
}
static void doo_draw(void) {
    STATE(Doo);
    static const uint8_t ME[2][9] = {{0x3C, 0x7E, 0x6B, 0x7F, 0x7E, 0x7E, 0x7E, 0x24, 0x36},
                                     {0x3C, 0x7E, 0xD6, 0xFE, 0x7E, 0x7E, 0x7E, 0x24, 0x6C}};
    for(int i = 0; i < PLATS; i++) {
        int x = (int)s->p[i].x, y = (int)(s->p[i].y - s->cam);
        if(s->p[i].gone) continue;
        if(s->p[i].weak)
            for(int j = 0; j < 13; j += 3) box(x + j, y, 2, 2);
        else
            frm(x, y, 13, 3);
    }
    int x = (int)s->x - 4, y = (int)(s->y - s->cam) - 9;
    for(int i = -64; i <= 64; i += 64) spr(x + i, y, ME[s->left], 9);
    col(0);
    box(0, 0, 26, 8);
    col(1);
    tiny(1, 1, cg.score);
}
const Game g_doodle = {
    "Doodle Jump", "Trzymaj Flippera pionowo\ni przechylaj na boki.\nSkacz jak najwyzej!", LOCK_GYRO, true,
    doo_init, no_key, doo_tick, doo_draw, NULL};
