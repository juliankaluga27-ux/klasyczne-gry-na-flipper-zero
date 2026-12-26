# Classic Games 25 – Flipper Zero

25 klasycznych gier w jednej aplikacji.

![Podglad gier](podglad.png)

## Instalacja
1. Zbuduj aplikacje: `pip install ufbt`, potem `ufbt` w tym folderze.
   Powstanie `dist/classic_games.fap` (`ufbt launch` od razu wgrywa przez USB).
2. Skopiuj ten plik na karte SD do `apps/Games/` (qFlipper -> menedzer plikow).
3. Na Flipperze: Apps -> Games -> Classic Games 25.

Budowane i sprawdzane z SDK oficjalnego oprogramowania 1.5.1 (API 88.2).
Gry testowano w symulatorze, jeszcze nie na prawdziwym urzadzeniu.

## Menu
Gora/Dol: wybor, OK: start, Lewo: dzwiek wl./wyl., Back: wyjscie.
W grze Back wraca do menu. Rekordy zapisuja sie na karcie SD.

## Gry
Bez klodki: Snake, Tetris (pionowo), Pong, Breakout, Space Invaders, Asteroids,
Flappy Bird, 2048, Minesweeper, Sokoban, Tic-Tac-Toe, Connect Four, Simon, Memory,
Frogger, Lunar Lander, T-Rex Runner, Tower of Hanoi, Blackjack, Mastermind.

Z klodka i pytaniem "Na pewno chcesz zagrac?":
- za maly ekran: Pac-Man, Chess, Sudoku
- zyroskop: Labyrinth, Doodle Jump

## Zyroskop
Obslugiwane uklady: MPU6050/6500/9250, BMI160, LSM6DS3/LSM6DSO (I2C, adres 0x68-0x6B).

| Modul | Flipper |
|---|---|
| VCC | 3V3 (pin 9) |
| GND | GND (pin 18) |
| SDA | C1 (pin 15) |
| SCL | C0 (pin 16) |

Kalibracja przed gra sama rozpoznaje, jak modul jest obrocony.
Bez modulu gra zapyta, czy sterowac strzalkami.

## Testy na komputerze
`tests/run.sh` – symulator ekranu, losowa gra we wszystkie tytuly, sprawdzenie plansz i szachow.
