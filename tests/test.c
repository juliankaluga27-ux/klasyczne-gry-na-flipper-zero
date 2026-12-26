// Testy na komputerze: ./run.sh. Kazdy tryb to osobny proces (patrz main).
#include "../src/cg.h"
#include "../src/chess.h"
#include "fonts.h"
#include <assert.h>

struct Canvas {
    uint8_t p[128][128];
    int w, h, color, font;
};
static Canvas C;
size_t canvas_width(const Canvas* c) { return c->w; }
size_t canvas_height(const Canvas* c) { return c->h; }
void canvas_clear(Canvas* c) { memset(c->p, 0, sizeof c->p); }
void canvas_set_color(Canvas* c, Color k) { c->color = k; }
void canvas_set_font(Canvas* c, Font f) { c->font = f; }
void canvas_draw_dot(Canvas* c, int32_t x, int32_t y) {
    assert(x >= 0 && y >= 0 && x < c->w && y < c->h);
    c->p[y][x] = c->color == 2 ? !c->p[y][x] : c->color;
}
void canvas_draw_box(Canvas* c, int32_t x, int32_t y, size_t w, size_t h) {
    for(size_t j = 0; j < h; j++)
        for(size_t i = 0; i < w; i++) canvas_draw_dot(c, x + i, y + j);
}
static const Glyph* gl(Canvas* c, char ch) {
    assert(ch >= 32); // czcionki maja tylko ASCII
    return (c->font == FontPrimary ? F1 : F2) + ch;
}
uint16_t canvas_string_width(Canvas* c, const char* s) {
    int w = 0;
    for(; *s; s++) w += gl(c, *s)->d;
    return w;
}
void canvas_draw_str(Canvas* c, int32_t x, int32_t y, const char* s) {
    if(x < 0 || x + canvas_string_width(c, s) > c->w + 1 || y > c->h || y < 6) {
        printf("NAPIS POZA EKRANEM: '%s' x=%d y=%d szer=%d\n", s, x, y, canvas_string_width(c, s));
        exit(1);
    }
    for(; *s; s++) {
        const Glyph* g = gl(c, *s);
        for(int j = 0; j < g->h; j++)
            for(int i = 0; i < g->w; i++) {
                int X = x + g->x + i, Y = y - g->h - g->y + j;
                if((g->r[j] >> i & 1) && X >= 0 && X < c->w && Y >= 0 && Y < c->h) canvas_draw_dot(c, X, Y);
            }
        x += g->d;
    }
}

static uint32_t seed = 1;
static bool have_gyro;
static float acc[3];
uint32_t plat_rand(void) {
    seed ^= seed << 13;
    seed ^= seed >> 17;
    return seed ^= seed << 5;
}
void plat_tone(int f) { (void)f; }
bool gyro_probe(void) { return have_gyro; }
bool gyro_read(float v[3]) {
    memcpy(v, acc, sizeof acc);
    return true;
}

static void draw(void) {
    C.w = ui_portrait() ? 64 : 128;
    C.h = 192 - C.w;
    ui_draw(&C);
}
static void tap(int k) {
    ui_key(k, E_PRESS);
    ui_key(k, E_SHORT);
}
static void ticks(int n) {
    while(n--) ui_tick(), ui_bg(), draw();
}
static void shot(const char* name) {
    char f[64];
    snprintf(f, sizeof f, "out/%s.pbm", name);
    draw();
    FILE* o = fopen(f, "w");
    fprintf(o, "P1\n%d %d\n", C.w, C.h);
    for(int y = 0; y < C.h; y++)
        for(int x = 0; x < C.w; x++) fprintf(o, "%d ", C.p[y][x]);
    fclose(o);
}
static void menu_to(int g) {
    for(int i = 0; i < g; i++) tap(KD);
}
static void open_game(int g) { // z menu z kursorem na 0
    menu_to(g);
    tap(KO);
    draw();
    if(games[g]->lock) {
        tap(KR), draw(), tap(KO), draw();
        if(games[g]->lock == LOCK_GYRO) tap(KR), draw(), tap(KO), draw(); // brak modulu -> strzalki
    }
    tap(KO);
}

static void fuzz(int g, int n) {
    seed = 77 + g;
    open_game(g);
    int ends = 0, best = 0, prev = 0;
    for(int i = 0; i < n; i++) {
        if(plat_rand() % 3 == 0) {
            int k = plat_rand() % 5;
            cg.held = plat_rand() % 4 ? 1 << k : 0;
            ui_key(k, E_PRESS);
            ui_key(k, plat_rand() % 5 ? E_SHORT : E_LONG);
            if(plat_rand() % 4 == 0) ui_key(k, E_REP);
        }
        ui_tick();
        ui_bg();
        draw();
        if(cg.end && !prev) ends++;
        prev = cg.end;
        if(cg.score > best) best = cg.score;
    }
    printf("%-15s konce=%-4d najlepszy=%d\n", games[g]->name, ends, best);
}

static long perft(const Pos* p, int d) {
    uint16_t mv[MAX_MOVES];
    if(!d) return 1;
    long n = 0;
    int c = chess_moves(p, mv, false);
    for(int i = 0; i < c; i++) {
        Pos q = *p;
        if(chess_do(&q, mv[i])) n += perft(&q, d - 1);
    }
    return n;
}
static void fen(Pos* p, const char* f, int castle) {
    memset(p, 0, sizeof *p);
    for(int i = 0; *f; f++) {
        if(*f == '/') continue;
        if(*f >= '1' && *f <= '8') {
            i += *f - '0';
            continue;
        }
        const char* N = " pnbrqk";
        char l = *f | 32;
        p->b[i++] = (strchr(N, l) - N) * (l == *f ? -1 : 1);
    }
    p->side = 1;
    p->castle = castle;
    p->ep = -1;
}
static void t_chess(void) {
    Pos p;
    chess_start(&p);
    assert(perft(&p, 1) == 20 && perft(&p, 2) == 400 && perft(&p, 3) == 8902 && perft(&p, 4) == 197281);
    fen(&p, "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R", 15);
    assert(perft(&p, 1) == 48 && perft(&p, 2) == 2039 && perft(&p, 3) == 97862);
    fen(&p, "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8", 0);
    assert(perft(&p, 1) == 14 && perft(&p, 2) == 191 && perft(&p, 3) == 2812 && perft(&p, 4) == 43238);
    fen(&p, "6k1/5ppp/8/8/8/8/8/R5K1", 0); // mat w 1
    uint16_t m = chess_best(&p, 2, plat_rand);
    assert(m == (56 | 0 << 6));
    int max = 0, sum = 0, n = 0;
    for(int g = 0; g < 20; g++) {
        chess_start(&p);
        for(int i = 0; i < 120 && chess_any_legal(&p); i++) {
            m = chess_best(&p, 2, plat_rand);
            if(!m) break;
            if(chess_nodes > max) max = chess_nodes;
            sum += chess_nodes, n++;
            if(i < 6) { // losowe otwarcie
                uint16_t mv[MAX_MOVES];
                int c = chess_moves(&p, mv, false);
                Pos q;
                do m = mv[plat_rand() % c], q = p;
                while(!chess_do(&q, m));
            }
            chess_do(&p, m);
        }
    }
    printf("szachy: perft OK, mat w 1 OK, wezly srednio=%d max=%d\n", sum / n, max);
}

extern const char* const SOKO[];
int soko_count(void);
typedef struct {
    uint64_t b;
    uint8_t p;
    int prev;
    uint8_t k;
} N;
static void t_soko(void) { // BFS po ruchach, potem przejscie calej gry klawiszami
    static const int8_t dx[] = {0, 0, -1, 1}, dy[] = {-1, 1, 0, 0};
    enum { MAX = 3000000, H = 1 << 23 };
    N* q = malloc(MAX * sizeof *q);
    int* h = malloc(H * sizeof *h);
    open_game(9);
    for(int l = 0; l < soko_count(); l++) {
        bool wall[80] = {0};
        uint64_t goals = 0, b = 0;
        int x = 0, y = 0, at = 0, w = strchr(SOKO[l], '|') - SOKO[l];
        for(const char* c = SOKO[l]; *c; c++) {
            if(*c == '|') {
                y++, x = 0;
                continue;
            }
            int i = y * w + x++;
            assert(i < 64 || *c == '#');
            if(i >= 64) continue;
            wall[i] = *c == '#';
            if(*c == '.' || *c == '+') goals |= 1ULL << i;
            if(*c == '$') b |= 1ULL << i;
            if(*c == '@' || *c == '+') at = i;
        }
        for(int i = 64; i < 80; i++) wall[i] = true;
        memset(h, -1, H * sizeof *h);
        int head = 0, n = 0, sol = -1;
        q[n++] = (N){b, at, -1, 0};
        while(head < n && sol < 0) {
            N c = q[head];
            for(int k = 0; k < 4 && sol < 0; k++) {
                int d = dx[k] + dy[k] * w, t = c.p + d;
                uint64_t nb = c.b;
                if(wall[t]) continue;
                if(nb >> t & 1) {
                    if(wall[t + d] || (nb >> (t + d) & 1)) continue;
                    nb ^= 1ULL << t | 1ULL << (t + d);
                }
                uint32_t j = (uint32_t)((nb * 0x9E3779B97F4A7C15ULL >> 30) + t * 2654435761u) % H;
                while(h[j] >= 0 && (q[h[j]].b != nb || q[h[j]].p != t)) j = (j + 1) % H;
                if(h[j] >= 0) continue;
                assert(n < MAX);
                h[j] = n;
                q[n] = (N){nb, t, head, k};
                if(nb == goals) sol = n;
                n++;
            }
            head++;
        }
        assert(sol >= 0);
        uint8_t path[500];
        int len = 0;
        for(int i = sol; q[i].prev >= 0; i = q[i].prev) path[len++] = q[i].k;
        // cofniecie wszystkiego i powtorka sprawdza tez undo
        for(int i = len - 1; i > 0; i--) tap(path[i]), draw();
        for(int i = len - 1; i > 0; i--) tap(KO);
        for(int i = len - 1; i >= 0; i--) tap(path[i]);
        printf("sokoban %d: %d ruchow, wynik %d\n", l + 1, len, (int)cg.score);
        assert(cg.score == 100 * (l + 1));
    }
    assert(cg.end == END_WIN);
}

extern const char* const LAB[][8];
extern const char* const PAC_MAP[];
int lab_count(void);
static void t_maps(void) {
    for(int l = 0; l < lab_count(); l++) {
        bool seen[128] = {0}, ok = false;
        int st[128], n = 0;
        for(int i = 0; i < 128; i++) {
            assert(strlen(LAB[l][i / 16]) == 16);
            if(LAB[l][i / 16][i % 16] == 'S') st[n++] = i, seen[i] = true;
        }
        assert(n == 1);
        while(n) {
            int c = st[--n];
            static const int D[] = {1, -1, 16, -16};
            if(LAB[l][c / 16][c % 16] == 'G') ok = true;
            for(int d = 0; d < 4; d++) {
                int t = c + D[d];
                char q = LAB[l][t / 16][t % 16];
                if(q != '#' && q != 'O' && !seen[t]) seen[t] = true, st[n++] = t;
            }
        }
        printf("labirynt %d: %s\n", l + 1, ok ? "przejezdny" : "ZABLOKOWANY");
        assert(ok);
    }
    bool seen[231] = {0};
    int st[231], n = 0;
    st[n++] = 7 * 21 + 10;
    seen[st[0]] = true;
    while(n) {
        int c = st[--n], x = c % 21, y = c / 21;
        for(int d = 0; d < 4; d++) {
            int X = (x + (d == 0) - (d == 1) + 21) % 21, Y = y + (d == 2) - (d == 3), t = Y * 21 + X;
            if(PAC_MAP[Y][X] == '#' || PAC_MAP[Y][X] == '-' || seen[t]) continue;
            seen[t] = true;
            st[n++] = t;
        }
    }
    for(int i = 0; i < 231; i++) {
        assert(strlen(PAC_MAP[i / 21]) == 21);
        char c = PAC_MAP[i / 21][i % 21];
        assert((c != '.' && c != 'o') || seen[i]);
    }
    puts("pac-man: wszystkie kropki osiagalne");
}

static bool running(int g) { // czy gra wystartowala (cg_mem zapisane, ramki ida)
    (void)g;
    uint32_t f = cg.frame;
    ui_tick();
    return cg.frame > f;
}
static void t_ui(void) {
    int locked = 0;
    for(int g = 0; g < GAME_COUNT; g++) {
        for(int h = 0; h < g; h++) assert(strcmp(games[g]->name, games[h]->name));
        menu_to(g);
        tap(KO);
        draw();
        assert(!running(g));
        if(games[g]->lock) {
            locked++;
            tap(KO); // domyslnie NIE -> powrot do menu
            tap(KO); // ponownie pytanie
            assert(!running(g));
            tap(KR);
            tap(KO); // TAK
            assert(!running(g));
            if(games[g]->lock == LOCK_GYRO) tap(KR), tap(KO);
        }
        tap(KO); // pomoc -> start
        assert(running(g));
        draw();
        tap(KB);
        assert(!running(g));
        menu_to((GAME_COUNT - g) % GAME_COUNT);
        assert(!ui_quit());
    }
    // puszczenie OK po starcie nie moze odkryc pola w Minesweeper
    menu_to(8), tap(KO), tap(KO);
    assert(running(8) && cg.score == 0);
    tap(KO);
    assert(cg.score > 0);
    tap(KB), menu_to(GAME_COUNT - 8);
    // zyroskop obecny: kalibracja dowolnie obroconego modulu
    have_gyro = true;
    menu_to(23);
    tap(KO), tap(KR), tap(KO);
    acc[2] = 1, draw(), tap(KO);
    tap(KO); // bez ruchu - ma odrzucic
    acc[1] = -0.4f, acc[2] = 0.9f, draw(), tap(KO);
    acc[1] = 0, acc[0] = 0.4f, draw(), tap(KO);
    draw(), tap(KO);
    assert(running(23));
    acc[0] = 0, acc[1] = -0.4f, ui_tick();
    assert(cg.tx > 0.95f && fabsf(cg.ty) < 0.1f);
    acc[0] = 0.4f, acc[1] = 0, ui_tick();
    assert(cg.ty > 0.95f && fabsf(cg.tx) < 0.1f);
    tap(KB), tap(KB);
    assert(ui_quit());
    printf("menu OK, z klodka: %d z %d, kalibracja OK\n", locked, GAME_COUNT);
}

static void shots(int g) {
    char n[16];
    seed = 5 + g;
    snprintf(n, sizeof n, "g%02d", g);
    open_game(g);
    for(int i = 0; i < 150 && !cg.end; i++) {
        if(i % 9 == 0) {
            int k = g == 6 ? KO : (int)(plat_rand() % 5);
            if(g == 16) k = i % 40 ? KD : KO;
            cg.held = g == 16 ? 0 : 1 << k;
            tap(k);
        }
        ticks(1);
        if(!cg.end) shot(n);
    }
}

int main(int c, char** v) {
    ui_init();
    int g = c > 2 ? atoi(v[2]) : 0;
    switch(v[1][0]) {
    case 'f': fuzz(g, atoi(v[3])); break;
    case 'c': t_chess(); break;
    case 's': t_soko(); break;
    case 'm': t_maps(); break;
    case 'u': t_ui(); break;
    case 'p': shots(g); break;
    case 'x': // ekrany UI
        shot("ui0");
        menu_to(21), shot("ui1");
        tap(KO), shot("ui2");
        tap(KR), tap(KO), shot("ui3");
        tap(KB), menu_to(2), tap(KO), shot("ui4");
        tap(KR), tap(KO), shot("ui5");
        have_gyro = true;
        tap(KB), tap(KO), tap(KR), tap(KO), shot("ui6");
        break;
    }
}
