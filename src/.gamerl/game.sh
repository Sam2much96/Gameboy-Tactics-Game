#!/bin/sh
# The game target: builds the Game Boy ROM with GBDK (the Makefile converts the music too), then serves it in binjgb,
# a web Game Boy emulator installed by environment/Dockerfile in /opt/binjgb.
set -eu

make clean >/dev/null
make

cp my_game.gb "$GAMERL_OUT/game.gb"
cp /opt/binjgb/binjgb.js /opt/binjgb/binjgb.wasm /opt/binjgb/simple.css "$GAMERL_OUT/"
# Load game.gb, and start on the grayscale palette (0) rather than binjgb's red one; [ and ] still switch palettes.
sed -e "s/^const ROM_FILENAME = .*/const ROM_FILENAME = 'game.gb';/" \
    -e "s/^const DEFAULT_PALETTE_IDX = .*/const DEFAULT_PALETTE_IDX = 0;/" \
    /opt/binjgb/simple.js > "$GAMERL_OUT/simple.js"
grep -q "^const ROM_FILENAME = 'game.gb';" "$GAMERL_OUT/simple.js"
grep -q "^const DEFAULT_PALETTE_IDX = 0;" "$GAMERL_OUT/simple.js"
cp .gamerl/web/index.html "$GAMERL_OUT/index.html"
