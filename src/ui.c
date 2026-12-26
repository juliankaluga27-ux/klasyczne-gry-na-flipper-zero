#include "cg.h"

Cg cg;
uint8_t cg_mem[MEM_SIZE] __attribute__((aligned(8)));
static Canvas* cv;
static int cw = 128, ch = 64;

enum { MENU, ASK, NOGYRO, CALIB, HELP, PLAY, OVER };
static int st, sel, top, yes, over_t, calib, tone_t;
static bool swallow; // OK wcisniete na ekranie startu nie nalezy jeszcze do gry
static bool quit, sound = true, save, gyro, calib_bad;
static float cal[3][3];
static int32_t rec[GAME_COUNT];

static const uint8_t LOCK[] = {0x38, 0x44, 0x44, 0xFE, 0xEE, 0xEE, 0xFE};
static const uint8_t NOTE[] = {0x3C, 0x24, 0x24, 0x24, 0x6C, 0xEC, 0x48};

// ---------- rysowanie ----------
void col(int c) {
    canvas_set_color(cv, c == 0 ? ColorWhite : c == 1 ? ColorBlack : ColorXOR);
}
void px(int x, int y) {
    if(x >= 0 && y >= 0 && x < cw && y < ch) canvas_draw_dot(cv, x, y);
}
void box(int x, int y, int w, int h) {
    if(x < 0) w += x, x = 0;
    if(y < 0) h += y, y = 0;
    if(x + w > cw) w = cw - x;
    if(y + h > ch) h = ch - y;
    if(w > 0 && h > 0) canvas_draw_box(cv, x, y, w, h);
}
void frm(int x, int y, int w, int h) {
    box(x, y, w, 1);
    box(x, y + h - 1, w, 1);
    box(x, y + 1, 1, h - 2);
    box(x + w - 1, y + 1, 1, h - 2);
}
void line(int x0, int y0, int x1, int y1) {
    int dx = abs(x1 - x0), dy = -abs(y1 - y0), sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1;
    int e = dx + dy;
    while(1) {
        px(x0, y0);
        if(x0 == x1 && y0 == y1) break;
        int e2 = 2 * e;
        if(e2 >= dy) e += dy, x0 += sx;
        if(e2 <= dx) e += dx, y0 += sy;
    }
}
void disc(int x, int y, int r) {
    for(int j = -r; j <= r; j++) {
        int i = r;
        while(i * i + j * j > r * r + r) i--;
        box(x - i, y + j, 2 * i + 1, 1);
    }
}
void circ(int x, int y, int r) {
    for(int j = -r; j <= r; j++)
        for(int i = -r; i <= r; i++) {
            int d = i * i + j * j;
            if(d <= r * r + r && d > r * r - r) px(x + i, y + j);
        }
}
void spr(int x, int y, const uint8_t* r, int h) {
    for(int j = 0; j < h; j++)
        for(int i = 0; i < 8; i++)
            if(r[j] & (0x80 >> i)) px(x + i, y + j);
}
void big(bool on) {
    canvas_set_font(cv, on ? FontPrimary : FontSecondary);
}
void str(int x, int y, const char* t) {
    canvas_draw_str(cv, x, y, t);
}
void strc(int cx, int y, const char* t) {
    str(cx - canvas_string_width(cv, t) / 2, y, t);
}
void strf(int x, int y, const char* fmt, int v) {
    char b[32];
    snprintf(b, sizeof b, fmt, v);
    str(x, y, b);
}
void tiny(int x, int y, int v) {
    static const uint16_t D[] = {
        0x7B6F, 0x2C97, 0x73E7, 0x73CF, 0x5BC9, 0x79CF, 0x79EF, 0x7249, 0x7BEF, 0x7BCF};
    char b[12];
    snprintf(b, sizeof b, "%d", v);
    for(char* p = b; *p; p++, x += 4) {
        if(*p == '-') {
            box(x, y + 2, 3, 1);
            continue;
        }
        for(int i = 0; i < 15; i++)
            if(D[*p - '0'] & (0x4000 >> i)) px(x + i % 3, y + i / 3);
    }
}

// ---------- pomocnicze ----------
float fsin(float a) { // przyblizenie Bhaskary, blad < 0.002
    const float P = 3.14159265f;
    a -= 2 * P * (float)(int)(a / (2 * P));
    if(a < 0) a += 2 * P;
    float s = 1;
    if(a > P) a -= P, s = -1;
    float q = a * (P - a);
    return s * 16 * q / (5 * P * P - 4 * q);
}
int rnd(int n) {
    return (int)(plat_rand() % (uint32_t)n);
}
void beep(int freq, int ms) {
    if(!sound) return;
    plat_tone(freq);
    tone_t = ms / 33 + 1;
}
void finish(int end) {
    if(cg.end) return;
    cg.end = end;
    over_t = 0;
    beep(end == END_LOSE ? 150 : 880, 250);
}

static void start(void) {
    memset(cg_mem, 0, MEM_SIZE);
    cg.score = 0;
    cg.end = END_NONE;
    cg.frame = 0;
    cg.held = 0;
    cg.tx = cg.ty = 0;
    games[sel]->init();
    st = PLAY;
    swallow = true;
}

static void menu(void) {
    st = MENU;
    plat_tone(0);
    tone_t = 0;
}

void ui_init(void) {
    st = MENU;
}
bool ui_quit(void) {
    return quit;
}
bool ui_portrait(void) {
    return (st == PLAY || st == OVER) && games[sel]->portrait;
}
void ui_set_records(const int32_t* r) {
    memcpy(rec, r, sizeof rec);
}
bool ui_take_save(int32_t* r) {
    if(!save) return false;
    save = false;
    memcpy(r, rec, sizeof rec);
    return true;
}

static void read_tilt(void) {
    float v[3];
    if(gyro) {
        if(!gyro_read(v)) return;
        float out[2];
        for(int a = 0; a < 2; a++) {
            float dot = 0, len = 0;
            for(int i = 0; i < 3; i++) {
                float d = cal[a + 1][i] - cal[0][i];
                dot += (v[i] - cal[0][i]) * d;
                len += d * d;
            }
            out[a] = clampf(dot / len, -1, 1);
        }
        cg.tx = out[0];
        cg.ty = out[1];
    } else {
        float x = is_held(KR) - is_held(KL), y = is_held(KD) - is_held(KU);
        cg.tx += (x - cg.tx) * 0.25f;
        cg.ty += (y - cg.ty) * 0.25f;
    }
}

static void calib_step(void) {
    if(!gyro_read(cal[calib])) {
        calib_bad = true;
        return;
    }
    if(calib) {
        // przechyl musi byc wyrazny (ok. 12 stopni) i w innej osi niz poprzedni
        float len = 0, dot = 0, len1 = 0;
        for(int i = 0; i < 3; i++) {
            float d = cal[calib][i] - cal[0][i], e = cal[1][i] - cal[0][i];
            len += d * d;
            dot += d * e;
            len1 += e * e;
        }
        if(len < 0.04f || (calib == 2 && dot * dot > 0.5f * len * len1)) {
            calib_bad = true;
            return;
        }
    }
    calib_bad = false;
    if(++calib == 3) st = HELP;
}

void ui_key(int k, int ev) {
    if(st == PLAY) {
        if(ev == E_PRESS) swallow = false;
        if(swallow && k == KO) return;
        if(k == KB) {
            if(ev == E_SHORT || ev == E_LONG) {
                if(cg.score > rec[sel]) rec[sel] = cg.score, save = true;
                menu();
            }
        } else if(!cg.end)
            games[sel]->key(k, ev);
        return;
    }
    if(k == KB) {
        if(ev != E_SHORT) return;
        if(st == MENU)
            quit = true;
        else
            menu();
        return;
    }
    if(ev > E_REP || (ev == E_REP && st != MENU)) return;
    switch(st) {
    case MENU:
        if(k == KU) sel = (sel + GAME_COUNT - 1) % GAME_COUNT;
        if(k == KD) sel = (sel + 1) % GAME_COUNT;
        if(k == KL && ev == E_PRESS) sound = !sound;
        if(k == KO && ev == E_PRESS) {
            gyro = false;
            yes = 0;
            st = games[sel]->lock ? ASK : HELP;
        }
        break;
    case ASK:
    case NOGYRO:
        if(k == KL) yes = 0;
        if(k == KR) yes = 1;
        if(k != KO) break;
        if(!yes)
            menu();
        else if(st == ASK && games[sel]->lock == LOCK_GYRO) {
            gyro = gyro_probe();
            calib = 0;
            calib_bad = false;
            yes = 0;
            st = gyro ? CALIB : NOGYRO;
        } else
            st = HELP;
        break;
    case CALIB:
        if(k == KO) calib_step();
        break;
    case HELP:
        if(k == KO) start();
        break;
    case OVER:
        if(k == KO && over_t > 15) start();
        break;
    }
}

void ui_tick(void) {
    if(tone_t && !--tone_t) plat_tone(0);
    if(st == OVER) over_t++;
    if(st != PLAY) return;
    if(!cg.end) {
        cg.frame++;
        if(games[sel]->lock == LOCK_GYRO) read_tilt();
        games[sel]->tick();
    } else if(++over_t > 20) { // chwila na obejrzenie ostatniej klatki
        over_t = 0;
        st = OVER;
        if(cg.score > rec[sel]) rec[sel] = cg.score, save = true;
    }
}

void ui_bg(void) {
    if(st == PLAY && !cg.end && games[sel]->bg) games[sel]->bg();
}

static void lines(int x, int y, const char* t) {
    char b[40];
    while(*t) {
        int n = 0;
        while(*t && *t != '\n' && n < 39) b[n++] = *t++;
        b[n] = 0;
        if(*t == '\n') t++;
        str(x, y, b);
        y += 10;
    }
}

static void header(const char* t, bool lock) {
    box(0, 0, 128, 12);
    col(0);
    big(true);
    if(lock) spr(4, 2, LOCK, 7);
    str(lock ? 15 : 4, 10, t);
    col(1);
    big(false);
}

static void yesno(void) {
    for(int i = 0; i < 2; i++) {
        int x = i ? 72 : 14;
        frm(x, 50, 42, 13);
        if(yes == i) box(x, 50, 42, 13), col(0);
        strc(x + 21, 60, i ? "Tak" : "Nie");
        col(1);
    }
}

void ui_draw(Canvas* c) {
    cv = c;
    cw = canvas_width(c);
    ch = canvas_height(c);
    canvas_clear(c);
    col(1);
    big(false);
    const Game* g = games[sel];
    switch(st) {
    case MENU: {
        header("Classic Games", false);
        col(0);
        if(sound) spr(96, 2, NOTE, 7);
        strf(108, 10, "%d", sel + 1);
        col(1);
        if(sel < top) top = sel;
        if(sel > top + 3) top = sel - 3;
        for(int i = 0; i < 4; i++) {
            int n = top + i, y = 13 + i * 13;
            if(n == sel) box(0, y, 123, 12), col(0);
            if(games[n]->lock) spr(4, y + 2, LOCK, 7);
            str(15, y + 9, games[n]->name);
            if(rec[n]) {
                char b[12];
                snprintf(b, sizeof b, "%ld", (long)rec[n]);
                str(119 - canvas_string_width(cv, b), y + 9, b);
            }
            col(1);
        }
        for(int y = 13; y < 64; y += 2) px(126, y);
        box(125, 13 + sel * 45 / (GAME_COUNT - 1), 3, 6);
        break;
    }
    case ASK:
        header(g->name, true);
        lines(
            4,
            22,
            g->lock == LOCK_GYRO ? "Wymaga modulu zyroskopu\n(I2C: piny 15 i 16)." :
                                   "Na tak malym ekranie\nwyglada to tragicznie.");
        str(4, 44, "Na pewno chcesz zagrac?");
        yesno();
        break;
    case NOGYRO:
        header(g->name, true);
        lines(4, 22, "Nie wykryto zyroskopu.\nBez niego gra sie gorzej.\nGrac strzalkami?");
        yesno();
        break;
    case CALIB: {
        static const char* const T[] = {
            "Trzymaj Flippera plasko", "Przechyl w PRAWO", "Przechyl DO SIEBIE"};
        header("Kalibracja", true);
        strf(4, 24, "Krok %d z 3", calib + 1);
        if(calib < 3) str(4, 36, T[calib]);
        str(4, 47, calib_bad ? "Za slabo, powtorz ruch!" : "i nacisnij OK");
        break;
    }
    case HELP:
        header(g->name, g->lock);
        lines(4, 22, g->help);
        str(4, 62, "OK: start   Back: menu");
        break;
    default:
        g->draw();
        col(1);
        big(false);
        if(st == OVER) {
            int cx = cw / 2, y = ch / 2 - 26;
            int w = cw < 100 ? 62 : 90;
            col(0);
            box(cx - w / 2, y, w, 52);
            col(1);
            frm(cx - w / 2, y, w, 52);
            big(true);
            strc(cx, y + 12, cg.end == END_WIN  ? "Wygrana!" :
                             cg.end == END_DRAW ? "Remis" :
                                                  "Koniec gry");
            big(false);
            char b[24];
            snprintf(b, sizeof b, "Wynik: %ld", (long)cg.score);
            strc(cx, y + 24, b);
            snprintf(b, sizeof b, "Rekord: %ld", (long)rec[sel]);
            strc(cx, y + 34, b);
            strc(cx, y + 47, cw < 100 ? "OK: od nowa" : "OK: jeszcze raz");
        }
    }
}
