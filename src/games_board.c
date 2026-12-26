// Tic-Tac-Toe, Connect Four, Blackjack
#include "cg.h"

// ==================== Tic-Tac-Toe ====================
typedef struct {
    int8_t b[9];
    int c, turn, t, first, round, over_wait, msg;
} Ttt;
static int ttt_win(const int8_t* b) {
    static const uint8_t L[8][3] = {{0, 1, 2}, {3, 4, 5}, {6, 7, 8}, {0, 3, 6},
                                    {1, 4, 7}, {2, 5, 8}, {0, 4, 8}, {2, 4, 6}};
    for(int i = 0; i < 8; i++)
        if(b[L[i][0]] && b[L[i][0]] == b[L[i][1]] && b[L[i][0]] == b[L[i][2]]) return b[L[i][0]];
    for(int i = 0; i < 9; i++)
        if(!b[i]) return 0;
    return 2;
}
static int ttt_nm(int8_t* b, int side, int* mv) {
    int w = ttt_win(b), best = -9;
    if(w) return w == 2 ? 0 : w == side ? 5 : -5;
    for(int i = 0; i < 9; i++)
        if(!b[i]) {
            b[i] = side;
            int v = -ttt_nm(b, -side, NULL);
            b[i] = 0;
            if(v > best) {
                best = v;
                if(mv) *mv = i;
            }
        }
    return best;
}
static void ttt_init(void) {
    STATE(Ttt);
    s->c = 4;
    s->turn = s->first = 1;
}
static void ttt_put(Ttt* s, int i) {
    s->b[i] = s->turn;
    s->turn = -s->turn;
    s->t = 12;
    beep(s->b[i] > 0 ? 600 : 400, 30);
    s->msg = ttt_win(s->b);
    if(s->msg) s->over_wait = 35;
}
static void ttt_key(int k, int ev) {
    STATE(Ttt);
    if(ev > E_REP || s->over_wait) return;
    int x = (s->c % 3 + 3 + (k == KR) - (k == KL)) % 3;
    int y = (s->c / 3 + 3 + (k == KD) - (k == KU)) % 3;
    s->c = y * 3 + x;
    if(k == KO && ev == E_PRESS && s->turn == 1 && !s->b[s->c]) ttt_put(s, s->c);
}
static void ttt_tick(void) {
    STATE(Ttt);
    if(s->over_wait) {
        if(--s->over_wait) return;
        if(s->msg == -1) return finish(END_LOSE);
        cg.score += s->msg == 1 ? 3 : 1;
        if(++s->round == 10) return finish(END_WIN);
        memset(s->b, 0, 9);
        s->msg = 0;
        s->turn = s->first = -s->first;
        s->t = 12;
        return;
    }
    if(s->turn == -1 && --s->t <= 0) {
        int m = 0;
        if(rnd(100) < 25) { // czasem sie myli, zeby dalo sie wygrac
            do m = rnd(9);
            while(s->b[m]);
        } else
            ttt_nm(s->b, -1, &m);
        ttt_put(s, m);
    }
}
static void ttt_draw(void) {
    STATE(Ttt);
    for(int i = 1; i < 3; i++) box(i * 21, 1, 1, 62), box(1, i * 21, 62, 1);
    for(int i = 0; i < 9; i++) {
        int x = i % 3 * 21 + 11, y = i / 3 * 21 + 10;
        if(s->b[i] == 1)
            for(int d = 0; d < 2; d++)
                line(x - 6 + d, y - 6, x + 5 + d, y + 6), line(x + 5 + d, y - 6, x - 6 + d, y + 6);
        if(s->b[i] == -1) circ(x, y, 7), circ(x, y, 6);
        if(i == s->c && s->turn == 1 && !s->over_wait && cg.frame % 16 < 10) frm(x - 9, y - 9, 19, 19);
    }
    strf(72, 10, "Runda %d/10", s->round + 1);
    strf(72, 21, "Punkty %d", (int)cg.score);
    str(72, 40, s->msg == 1 ? "Wygrywasz!" : s->msg == -1 ? "Przegrana" : s->msg == 2 ? "Remis" : s->turn == 1 ? "Twoj ruch" : "Mysle...");
}
const Game g_ttt = {
    "Tic-Tac-Toe", "Grasz X, 10 rund\nWygrana 3 pkt, remis 1\nPrzegrana konczy gre", 0, false,
    ttt_init, ttt_key, ttt_tick, ttt_draw, NULL};

// ==================== Connect Four ====================
typedef struct {
    int8_t b[6][7];
    int c, turn, t, n;
    uint64_t line; // zwycieskie pola
} C4;
static uint64_t c4_win(int8_t b[6][7], int r, int c) {
    static const int8_t D[4][2] = {{0, 1}, {1, 0}, {1, 1}, {1, -1}};
    int v = b[r][c];
    for(int d = 0; d < 4; d++) {
        int y = r, x = c, n = 0;
        uint64_t m = 0;
        while(y - D[d][0] >= 0 && x - D[d][1] >= 0 && x - D[d][1] < 7 &&
              b[y - D[d][0]][x - D[d][1]] == v)
            y -= D[d][0], x -= D[d][1];
        while(y < 6 && x >= 0 && x < 7 && b[y][x] == v)
            m |= 1ULL << (y * 7 + x), n++, y += D[d][0], x += D[d][1];
        if(n >= 4) return m;
    }
    return 0;
}
static int c4_row(int8_t b[6][7], int c) {
    for(int r = 5; r >= 0; r--)
        if(!b[r][c]) return r;
    return -1;
}
static int c4_eval(int8_t b[6][7], int side) {
    static const int8_t D[4][2] = {{0, 1}, {1, 0}, {1, 1}, {1, -1}};
    static const int V[] = {0, 1, 6, 25, 0};
    int e = 0;
    for(int r = 0; r < 6; r++)
        for(int c = 0; c < 7; c++)
            for(int d = 0; d < 4; d++) {
                int y = r + 3 * D[d][0], x = c + 3 * D[d][1], p = 0, q = 0;
                if(y > 5 || x > 6 || x < 0) continue;
                for(int i = 0; i < 4; i++) {
                    int v = b[r + i * D[d][0]][c + i * D[d][1]];
                    p += v == side;
                    q += v == -side;
                }
                if(!q) e += V[p];
                if(!p) e -= V[q];
            }
    return e;
}
static int c4_nm(int8_t b[6][7], int side, int d, int al, int be, int* mv) {
    static const uint8_t O[] = {3, 2, 4, 1, 5, 0, 6};
    if(!d) return c4_eval(b, side);
    bool any = false;
    for(int i = 0; i < 7; i++) {
        int c = O[i], r = c4_row(b, c);
        if(r < 0) continue;
        b[r][c] = side;
        int v = c4_win(b, r, c) ? 10000 + d : -c4_nm(b, -side, d - 1, -be, -al, NULL);
        b[r][c] = 0;
        if(!any || v > al) {
            if(mv && (!any || v > al)) *mv = c;
            if(v > al) al = v;
        }
        any = true;
        if(al >= be) break;
    }
    return any ? al : 0;
}
static void c4_init(void) {
    STATE(C4);
    s->c = 3;
    s->turn = rnd(2) ? 1 : -1;
    s->t = 15;
}
static void c4_put(C4* s, int c) {
    int r = c4_row(s->b, c);
    if(r < 0) return;
    s->b[r][c] = s->turn;
    s->n++;
    beep(s->turn > 0 ? 500 : 350, 40);
    s->line = c4_win(s->b, r, c);
    if(s->line) {
        if(s->turn > 0) cg.score = 100 - s->n;
        return finish(s->turn > 0 ? END_WIN : END_LOSE);
    }
    if(s->n == 42) return finish(END_DRAW);
    s->turn = -s->turn;
    s->t = 10;
}
static void c4_key(int k, int ev) {
    STATE(C4);
    if(ev > E_REP) return;
    if(k == KL) s->c = (s->c + 6) % 7;
    if(k == KR) s->c = (s->c + 1) % 7;
    if((k == KO || k == KD) && ev == E_PRESS && s->turn == 1) c4_put(s, s->c);
}
static void c4_tick(void) {
    STATE(C4);
    if(s->turn == -1 && --s->t <= 0) {
        int m = 3;
        c4_nm(s->b, -1, 4, -30000, 30000, &m);
        c4_put(s, m);
    }
}
static void c4_draw(void) {
    STATE(C4);
    for(int r = 0; r < 6; r++)
        for(int c = 0; c < 7; c++) {
            int x = 5 + c * 10, y = 13 + r * 9, v = s->b[r][c];
            bool blink = (s->line >> (r * 7 + c) & 1);
            if(v > 0) disc(x, y, 4);
            if(v < 0) circ(x, y, 4);
            if(!v) px(x, y);
            if(blink) {
                col(v > 0 ? 0 : 1);
                box(x - 1, y - 1, 3, 3);
                col(1);
            }
        }
    frm(0, 8, 71, 56);
    if(s->turn == 1 && !cg.end)
        for(int i = 0; i < 4; i++) box(5 + s->c * 10 - 3 + i, 2 + i, 7 - 2 * i, 1);
    disc(80, 13, 4);
    str(88, 17, "Ty");
    circ(80, 27, 4);
    str(88, 31, "Flipper");
    str(76, 50, s->turn == 1 ? "Twoj ruch" : "Mysle...");
}
const Game g_connect4 = {
    "Connect Four", "Uloz 4 w linii\nLewo/Prawo: kolumna\nOK: wrzuc krazek", 0, false,
    c4_init, c4_key, c4_tick, c4_draw, NULL};

// ==================== Blackjack ====================
enum { BJ_BET, BJ_PLAY, BJ_DEAL, BJ_END };
typedef struct {
    uint64_t used;
    uint8_t me[12], di[12];
    int nm, nd, st, chips, bet, t;
    const char* msg;
} Bj;
static int bj_card(Bj* s) {
    int c;
    do c = rnd(52);
    while(s->used >> c & 1);
    s->used |= 1ULL << c;
    return c;
}
static int bj_sum(const uint8_t* h, int n) {
    int t = 0, a = 0;
    for(int i = 0; i < n; i++) {
        int v = h[i] % 13 + 1;
        t += v > 10 ? 10 : v;
        a += v == 1;
    }
    return a && t <= 11 ? t + 10 : t;
}
static void bj_init(void) {
    STATE(Bj);
    s->chips = 100;
    s->bet = 10;
}
static void bj_end(Bj* s, int pay, const char* msg) {
    s->chips += pay;
    s->msg = msg;
    s->st = BJ_END;
    s->t = 12;
    if(s->chips > cg.score) cg.score = s->chips;
    beep(pay > s->bet ? 880 : pay ? 440 : 180, 150);
}
static void bj_key(int k, int ev) {
    STATE(Bj);
    if(ev > E_REP || (k == KO && ev == E_REP)) return;
    if(s->st == BJ_BET) {
        if(k == KU || k == KR) s->bet += 10;
        if(k == KD || k == KL) s->bet -= 10;
        s->bet = clampi(s->bet, 10, clampi(s->chips, 10, 200));
        if(k != KO) return;
        s->chips -= s->bet;
        s->used = 0;
        s->nm = s->nd = 0;
        for(int i = 0; i < 2; i++) s->me[s->nm++] = bj_card(s), s->di[s->nd++] = bj_card(s);
        s->st = BJ_PLAY;
        if(bj_sum(s->me, 2) == 21) {
            if(bj_sum(s->di, 2) == 21)
                bj_end(s, s->bet, "Remis");
            else
                bj_end(s, s->bet * 5 / 2, "Blackjack!");
        }
    } else if(s->st == BJ_PLAY && ev == E_PRESS) {
        bool dbl = k == KU && s->nm == 2 && s->chips >= s->bet;
        if(dbl) s->chips -= s->bet, s->bet *= 2;
        if(k == KO || dbl) {
            s->me[s->nm++] = bj_card(s);
            beep(500, 20);
            int v = bj_sum(s->me, s->nm);
            if(v > 21) return bj_end(s, 0, "Fura!");
            if(v == 21 || dbl) s->st = BJ_DEAL, s->t = 12;
        } else if(k == KD)
            s->st = BJ_DEAL, s->t = 12;
    } else if(s->st == BJ_END && k == KO && !s->t) {
        if(s->chips < 10) return finish(END_LOSE);
        if(s->chips >= 1000) return finish(END_WIN);
        s->bet = clampi(s->bet, 10, clampi(s->chips / 10 * 10, 10, 200));
        s->st = BJ_BET;
    }
}
static void bj_tick(void) {
    STATE(Bj);
    if(s->t && --s->t) return;
    if(s->st != BJ_DEAL) return;
    int d = bj_sum(s->di, s->nd), m = bj_sum(s->me, s->nm);
    if(d < 17) {
        s->di[s->nd++] = bj_card(s);
        s->t = 15;
        beep(400, 20);
    } else if(d > 21 || m > d)
        bj_end(s, 2 * s->bet, "Wygrywasz!");
    else if(m == d)
        bj_end(s, s->bet, "Remis");
    else
        bj_end(s, 0, "Przegrana");
}
static void bj_draw_card(int x, int y, int c) {
    static const uint8_t SUIT[4][5] = {{0x50, 0xF8, 0xF8, 0x70, 0x20}, {0x20, 0x70, 0xF8, 0x70, 0x20},
                                       {0x20, 0x70, 0xF8, 0xF8, 0x20}, {0x70, 0x70, 0xF8, 0xA8, 0x20}};
    static const char* const R[] = {"A", "2", "3", "4", "5", "6", "7", "8", "9", "10", "J", "Q", "K"};
    col(0);
    box(x, y, 15, 20);
    col(1);
    frm(x, y, 15, 20);
    if(c < 0) {
        for(int i = 0; i < 40; i++) px(x + 3 + i % 5 * 2, y + 3 + i / 5 * 2);
        return;
    }
    str(x + 2, y + 9, R[c % 13]);
    spr(x + 8, y + 13, SUIT[c / 13], 5);
}
static void bj_draw(void) {
    STATE(Bj);
    strf(84, 9, "Zet. %d", s->chips);
    strf(84, 19, "St. %d", s->bet);
    if(s->st == BJ_BET) {
        big(true);
        str(4, 20, "Ile stawiasz?");
        strf(30, 40, "< %d >", s->bet);
        big(false);
        str(4, 60, "OK: rozdaj karty");
        return;
    }
    int step = s->nd > 5 ? 8 : 12;
    for(int i = 0; i < s->nd; i++)
        bj_draw_card(i * step, 0, i == 1 && s->st == BJ_PLAY ? -1 : s->di[i]);
    step = s->nm > 5 ? 8 : 12;
    for(int i = 0; i < s->nm; i++) bj_draw_card(i * step, 24, s->me[i]);
    if(s->st != BJ_PLAY) strf(84, 30, "= %d", bj_sum(s->di, s->nd));
    strf(84, 42, "Ty %d", bj_sum(s->me, s->nm));
    if(s->st == BJ_PLAY)
        str(0, 60, s->nm == 2 ? "OK karta Dol pas Gora x2" : "OK: karta   Dol: pas");
    else if(s->st == BJ_END)
        str(0, 60, s->msg), str(76, 60, "OK: dalej");
}
const Game g_blackjack = {
    "Blackjack", "Blizej 21 niz krupier\nMasz 100 zetonow,\nzdobadz 1000", 0, false,
    bj_init, bj_key, bj_tick, bj_draw, NULL};
