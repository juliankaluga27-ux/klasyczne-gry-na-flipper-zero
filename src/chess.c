#include "chess.h"
#include <stdlib.h>
#include <string.h>

int chess_nodes;
static const int8_t KN[8][2] = {{1, 2}, {2, 1}, {-1, 2}, {-2, 1}, {1, -2}, {2, -1}, {-1, -2}, {-2, -1}};
static const int8_t DIR[8][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}, {1, 1}, {1, -1}, {-1, 1}, {-1, -1}};

void chess_start(Pos* p) {
    static const int8_t R[] = {4, 2, 3, 5, 6, 3, 2, 4};
    memset(p, 0, sizeof *p);
    for(int i = 0; i < 8; i++) {
        p->b[i] = -R[i];
        p->b[8 + i] = -1;
        p->b[48 + i] = 1;
        p->b[56 + i] = R[i];
    }
    p->side = 1;
    p->castle = 15;
    p->ep = -1;
}

static bool in(int r, int c) {
    return !((r | c) & ~7);
}

bool chess_attacked(const Pos* p, int sq, int by) {
    int r = sq / 8, c = sq % 8;
    for(int d = -1; d <= 1; d += 2) // pion "by" atakuje w kierunku -by
        if(in(r + by, c + d) && p->b[(r + by) * 8 + c + d] == by) return true;
    for(int i = 0; i < 8; i++) {
        int y = r + KN[i][0], x = c + KN[i][1];
        if(in(y, x) && p->b[y * 8 + x] == 2 * by) return true;
        y = r + DIR[i][0];
        x = c + DIR[i][1];
        for(int n = 0; in(y, x); n++, y += DIR[i][0], x += DIR[i][1]) {
            int q = p->b[y * 8 + x] * by;
            if(!q) continue;
            if(q == 5 || (q == 6 && !n) || q == (i < 4 ? 4 : 3)) return true;
            break;
        }
    }
    return false;
}

bool chess_check(const Pos* p, int side) {
    for(int i = 0; i < 64; i++)
        if(p->b[i] == 6 * side) return chess_attacked(p, i, -side);
    return true;
}

int chess_moves(const Pos* p, uint16_t* mv, bool caps) {
    int n = 0, s = p->side;
#define ADD(t)                                               \
    do {                                                     \
        if(n < MAX_MOVES) mv[n++] = (uint16_t)(f | (t) << 6); \
    } while(0)
    for(int f = 0; f < 64; f++) {
        int k = p->b[f] * s, r = f / 8, c = f % 8;
        if(k <= 0) continue;
        if(k == 1) {
            int t = f - 8 * s;
            if(!p->b[t] && (!caps || t < 8 || t > 55)) {
                ADD(t);
                if(r == (s > 0 ? 6 : 1) && !p->b[t - 8 * s]) ADD(t - 8 * s);
            }
            for(int d = -1; d <= 1; d += 2)
                if(in(r - s, c + d) && (p->b[t + d] * s < 0 || t + d == p->ep)) ADD(t + d);
        } else if(k == 2) {
            for(int i = 0; i < 8; i++) {
                int y = r + KN[i][0], x = c + KN[i][1];
                if(!in(y, x)) continue;
                int q = p->b[y * 8 + x] * s;
                if(q < 0 || (!q && !caps)) ADD(y * 8 + x);
            }
        } else {
            for(int i = (k == 3 ? 4 : 0); i < (k == 4 ? 4 : 8); i++)
                for(int y = r + DIR[i][0], x = c + DIR[i][1]; in(y, x);
                    y += DIR[i][0], x += DIR[i][1]) {
                    int q = p->b[y * 8 + x] * s;
                    if(q > 0) break;
                    if(q || !caps) ADD(y * 8 + x);
                    if(q || k == 6) break;
                }
            if(k == 6 && !caps) {
                int cr = s > 0 ? p->castle : p->castle >> 2;
                if((cr & 1) && !p->b[f + 1] && !p->b[f + 2] && !chess_attacked(p, f, -s) &&
                   !chess_attacked(p, f + 1, -s))
                    ADD(f + 2);
                if((cr & 2) && !p->b[f - 1] && !p->b[f - 2] && !p->b[f - 3] &&
                   !chess_attacked(p, f, -s) && !chess_attacked(p, f - 1, -s))
                    ADD(f - 2);
            }
        }
    }
    return n;
}

static uint8_t rights(int sq) {
    switch(sq) {
    case 60: return 3;
    case 63: return 1;
    case 56: return 2;
    case 4: return 12;
    case 7: return 4;
    case 0: return 8;
    }
    return 0;
}

bool chess_do(Pos* p, uint16_t m) {
    int f = m & 63, t = m >> 6, s = p->side, k = p->b[f] * s;
    p->b[t] = p->b[f];
    p->b[f] = 0;
    if(k == 1) {
        if(t == p->ep) p->b[t + 8 * s] = 0;
        if(t < 8 || t > 55) p->b[t] = 5 * s;
    }
    if(k == 6 && abs(t - f) == 2) {
        int a = t > f ? t + 1 : t - 2, b = (f + t) / 2;
        p->b[b] = p->b[a];
        p->b[a] = 0;
    }
    p->ep = k == 1 && abs(t - f) == 16 ? (f + t) / 2 : -1;
    p->castle &= ~(rights(f) | rights(t));
    p->side = -s;
    return !chess_check(p, s);
}

bool chess_any_legal(const Pos* p) {
    uint16_t mv[MAX_MOVES];
    int n = chess_moves(p, mv, false);
    for(int i = 0; i < n; i++) {
        Pos q = *p;
        if(chess_do(&q, mv[i])) return true;
    }
    return false;
}

static const int16_t VAL[] = {0, 100, 320, 330, 500, 900, 20000};
static int eval(const Pos* p) {
    int e = 0;
    for(int i = 0; i < 64; i++) {
        int v = p->b[i], k = abs(v), r = i / 8, c = i % 8;
        if(!v) continue;
        int mid = 6 - abs(2 * r - 7) / 2 - abs(2 * c - 7) / 2; // 0..6
        int adv = v > 0 ? 6 - r : r - 1;
        int x = VAL[k] + (k == 1 ? adv * 6 + (c > 1 && c < 6 ? mid * 4 : 0) :
                          k == 2 ? mid * 8 :
                          k == 3 ? mid * 4 :
                          k == 6 ? -mid * 8 :
                                   mid);
        e += v > 0 ? x : -x;
    }
    return e * p->side;
}

// Najlepsze bicia na poczatek (sortowanie przez wybor)
static uint16_t pick(const Pos* p, uint16_t* mv, int i, int n) {
    int best = i, bs = -1;
    for(int j = i; j < n; j++) {
        int v = abs(p->b[mv[j] >> 6]), a = abs(p->b[mv[j] & 63]), s = v ? v * 8 - a + 8 : 0;
        if(s > bs) bs = s, best = j;
    }
    uint16_t t = mv[best];
    mv[best] = mv[i];
    mv[i] = t;
    return t;
}

static int search(const Pos* p, int d, int a, int b, int ply) {
    chess_nodes++;
    bool q = d <= 0;
    if(q) {
        int e = eval(p);
        if(e >= b || d < -3) return e;
        if(e > a) a = e;
    }
    uint16_t mv[MAX_MOVES];
    int n = chess_moves(p, mv, q), legal = 0;
    for(int i = 0; i < n; i++) {
        uint16_t m = pick(p, mv, i, n);
        Pos c = *p;
        if(!chess_do(&c, m)) continue;
        legal++;
        int v = -search(&c, d - 1, -b, -a, ply + 1);
        if(v > a) a = v;
        if(a >= b) break;
    }
    if(!q && !legal) return chess_check(p, p->side) ? -30000 + ply : 0;
    return a;
}

uint16_t chess_best(const Pos* p, int depth, uint32_t (*rand)(void)) {
    uint16_t mv[MAX_MOVES], best = 0;
    int a = -32000, n = chess_moves(p, mv, false);
    chess_nodes = 0;
    for(int i = 0; i < n; i++) {
        uint16_t m = pick(p, mv, i, n);
        Pos c = *p;
        if(!chess_do(&c, m)) continue;
        // losowy bonus, zeby partie sie roznily
        int bonus = (int)(rand() % 12);
        int v = -search(&c, depth - 1, -32000, -(a - bonus), 1) + bonus;
        if(!best || v > a) a = v, best = m;
    }
    return best;
}
