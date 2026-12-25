#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
mkdir -p build/sanitize
gcc -std=c11 -Wall -Wextra -Wpedantic -Wconversion -Wshadow -g -O1 \
    -fno-omit-frame-pointer -fsanitize=address,undefined -fno-sanitize-recover=all \
    -no-pie -I Firmware/App Firmware/App/Game/*.c Firmware/App/Input/*.c \
    Firmware/App/Services/*.c Firmware/App/Audio/*.c Firmware/App/Display/*.c \
    Tests/check_game.c Tests/check_io.c -o build/sanitize/check_game
for id in T01 T02 T03 T04 T05 T06 IO; do
    echo "$id"
    build/sanitize/check_game "$id"
done
