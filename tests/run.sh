#!/bin/bash
# Uzycie: tests/run.sh [sciezka do firmware.elf z SDK ufbt]
set -e
cd "$(dirname "$0")"
ELF=${1:-${UFBT_HOME:-$HOME/.ufbt}/current/firmware.elf}
mkdir -p out
python3 fonts.py "$ELF" > out/fonts.h
gcc -std=gnu2x -g -O1 -Wall -Wextra -fsanitize=address,undefined -fno-sanitize-recover=all \
    -Ishim -Iout test.c $(ls ../src/*.c | grep -v plat_) -lm -o out/test
export ASAN_OPTIONS=detect_leaks=0
{
    printf 'c\ns\nm\nu\nx\n'
    for g in $(seq 0 24); do echo "p $g"; echo "f $g ${TICKS:-30000}"; done
} | xargs -P "$(nproc)" -I{} sh -c 'timeout 100 ./out/test {} > "out/log_{}" 2>&1 || { echo "BLAD: {}"; tail -15 "out/log_{}"; exit 1; }'
cat out/log_[csmu] out/log_f*
echo "WSZYSTKIE TESTY OK"
