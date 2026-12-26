// Wspolny silnik gier. Pliki gier nie zaleza od sprzetu (patrz plat_flipper.c),
// dzieki czemu te same zrodla dzialaja w testach na komputerze.
#pragma once
#include <gui/canvas.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

enum { KU, KD, KL, KR, KO, KB };
enum { E_PRESS, E_REP, E_SHORT, E_LONG };
enum { LOCK_NONE, LOCK_SCREEN, LOCK_GYRO };
enum { END_NONE, END_LOSE, END_WIN, END_DRAW };

typedef struct {
    const char* name;
    const char* help;
    uint8_t lock;
    bool portrait;
    void (*init)(void);
    void (*key)(int k, int ev);
    void (*tick)(void); // co ~33 ms
    void (*draw)(void);
    void (*bg)(void); // dlugie obliczenia, poza mutexem
} Game;

#define GAME_COUNT 25
extern const Game* const games[GAME_COUNT];

typedef struct {
    int32_t score;
    int end;
    uint32_t frame;
    uint8_t held; // bity 1<<KU...
    float tx, ty; // przechyl -1..1 (zyroskop albo strzalki)
} Cg;
extern Cg cg;

// Pamiec stanu wspoldzielona przez gry (dziala tylko jedna naraz)
#define MEM_SIZE 2048
extern uint8_t cg_mem[MEM_SIZE];
#define STATE(T)                                              \
    _Static_assert(sizeof(T) <= MEM_SIZE, "stan za duzy");    \
    static T* const s = (T*)cg_mem

static inline bool is_held(int k) {
    return cg.held & (1 << k);
}
static inline int clampi(int v, int a, int b) {
    return v < a ? a : v > b ? b : v;
}
static inline float clampf(float v, float a, float b) {
    return v < a ? a : v > b ? b : v;
}
// Eksportowane API Flippera nie ma sinf/sqrtf - male wlasne wersje
float fsin(float a);
static inline float fcos(float a) {
    return fsin(a + 1.5707963f);
}
void finish(int end);
int rnd(int n);
void beep(int freq, int ms);

// Rysowanie z przycinaniem do ekranu
void col(int c); // 0 bialy, 1 czarny, 2 xor
void px(int x, int y);
void box(int x, int y, int w, int h);
void frm(int x, int y, int w, int h);
void line(int x0, int y0, int x1, int y1);
void disc(int x, int y, int r);
void circ(int x, int y, int r);
void spr(int x, int y, const uint8_t* rows, int h); // szer. 8, MSB z lewej
void big(bool on);
void str(int x, int y, const char* t);
void strc(int cx, int y, const char* t);
void strf(int x, int y, const char* fmt, int v);
void tiny(int x, int y, int v); // cyfry 3x5

// UI
void ui_init(void);
void ui_key(int k, int ev);
void ui_tick(void);
void ui_bg(void);
void ui_draw(Canvas* c);
bool ui_quit(void);
bool ui_portrait(void);
bool ui_take_save(int32_t* rec); // true gdy trzeba zapisac rekordy
void ui_set_records(const int32_t* rec);

// Platforma
uint32_t plat_rand(void);
void plat_tone(int freq); // 0 = cisza
bool gyro_probe(void);
bool gyro_read(float v[3]);
