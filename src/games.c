#include "cg.h"
#define G(n) extern const Game g_##n
G(snake); G(tetris); G(pong); G(breakout); G(invaders); G(asteroids); G(flappy); G(2048);
G(mines); G(sokoban); G(ttt); G(connect4); G(simon); G(memory); G(frogger); G(lander);
G(trex); G(hanoi); G(blackjack); G(mastermind); G(pacman); G(chess); G(sudoku);
G(labyrinth); G(doodle);

// Kolejnosc = numer rekordu w pliku; nowe gry dopisuj na koncu
const Game* const games[GAME_COUNT] = {
    &g_snake, &g_tetris, &g_pong, &g_breakout, &g_invaders, &g_asteroids, &g_flappy,
    &g_2048, &g_mines, &g_sokoban, &g_ttt, &g_connect4, &g_simon, &g_memory, &g_frogger,
    &g_lander, &g_trex, &g_hanoi, &g_blackjack, &g_mastermind,
    // z klodka
    &g_pacman, &g_chess, &g_sudoku, &g_labyrinth, &g_doodle};
