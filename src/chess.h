#pragma once
#include <stdbool.h>
#include <stdint.h>
// Figury: 1 pion 2 skoczek 3 goniec 4 wieza 5 hetman 6 krol, czarne ujemne.
// Pole = rzad*8+kolumna, rzad 0 na gorze (strona czarnych).
typedef struct {
    int8_t b[64];
    int8_t side; // 1 biale, -1 czarne
    uint8_t castle; // 1 K, 2 Q, 4 k, 8 q
    int8_t ep; // pole za pionem albo -1
} Pos;
#define MAX_MOVES 160
void chess_start(Pos* p);
int chess_moves(const Pos* p, uint16_t* mv, bool caps); // pseudolegalne: z | do<<6
bool chess_do(Pos* p, uint16_t m); // false gdy krol zostaje pod szachem
bool chess_attacked(const Pos* p, int sq, int by);
bool chess_check(const Pos* p, int side);
bool chess_any_legal(const Pos* p);
uint16_t chess_best(const Pos* p, int depth, uint32_t (*rand)(void)); // 0 = brak ruchu
extern int chess_nodes;
