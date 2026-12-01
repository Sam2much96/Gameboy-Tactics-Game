# The ROM is built by src/Makefile; this copies it here as my_game.gb.
TARGET = my_game.gb

all: $(TARGET)

$(TARGET): FORCE
	$(MAKE) -C src
	cp src/$(TARGET) $@

FORCE:

# ── Web build ────────────────────────────────────────────────────────────────
# `make web`                — copy the ROM into web/
# `make download-emulatorjs`— fetch the EmulatorJS bundle (run once)

EJS_DIR = web/emulatorjs
EJS_CDN = https://cdn.emulatorjs.org/stable/data

.PHONY: all web download-emulatorjs clean FORCE

web: web/my_game.gb

web/my_game.gb: $(TARGET)
	cp $(TARGET) web/my_game.gb

# Downloads all files needed for Game Boy emulation using npm packages.
# Uses: @emulatorjs/emulatorjs (JS/CSS), @emulatorjs/core-gambatte (WASM core).
# Run once; re-run to update to the latest version.
download-emulatorjs:
	mkdir -p $(EJS_DIR)/cores/reports
	# Main emulator JS + CSS — must use stable to match the stable loader.js
	curl -L -o $(EJS_DIR)/emulator.min.js  $(EJS_CDN)/emulator.min.js
	curl -L -o $(EJS_DIR)/emulator.min.css $(EJS_CDN)/emulator.min.css
	# Loader, JS files, compression, localization via npm
	npm pack @emulatorjs/emulatorjs --pack-destination /tmp/
	tar -xzf /tmp/emulatorjs-emulatorjs-*.tgz -C /tmp/ \
	    package/data/loader.js \
	    package/data/version.json \
	    package/data/src/GameManager.js \
	    package/data/src/gamepad.js \
	    package/data/src/nipplejs.js \
	    package/data/src/compression.js \
	    package/data/src/shaders.js \
	    package/data/src/socket.io.min.js \
	    package/data/src/storage.js \
	    package/data/compression/ \
	    package/data/localization/ \
	    package/docs/favicon.ico
	cp /tmp/package/data/loader.js               $(EJS_DIR)/
	cp /tmp/package/data/version.json            $(EJS_DIR)/
	cp /tmp/package/data/src/GameManager.js      $(EJS_DIR)/
	cp /tmp/package/data/src/gamepad.js          $(EJS_DIR)/
	cp /tmp/package/data/src/nipplejs.js         $(EJS_DIR)/
	cp /tmp/package/data/src/compression.js      $(EJS_DIR)/
	cp /tmp/package/data/src/shaders.js          $(EJS_DIR)/
	cp /tmp/package/data/src/socket.io.min.js    $(EJS_DIR)/
	cp /tmp/package/data/src/storage.js          $(EJS_DIR)/
	mkdir -p $(EJS_DIR)/compression $(EJS_DIR)/localization
	cp /tmp/package/data/compression/*.js        $(EJS_DIR)/compression/
	cp /tmp/package/data/compression/*.wasm      $(EJS_DIR)/compression/
	cp /tmp/package/data/localization/*.json     $(EJS_DIR)/localization/
	cp /tmp/package/docs/favicon.ico             web/favicon.ico
	# Gambatte (Game Boy) core via npm — extracts the 7z .data archive
	npm pack @emulatorjs/core-gambatte --pack-destination /tmp/
	tar -xzf /tmp/emulatorjs-core-gambatte-*.tgz -C /tmp/ \
	    package/gambatte-wasm.data package/reports/gambatte.json
	7z e /tmp/package/gambatte-wasm.data \
	    gambatte_libretro.js gambatte_libretro.wasm -o$(EJS_DIR)/cores/ -y
	cp /tmp/package/reports/gambatte.json $(EJS_DIR)/cores/reports/
	# Clean up
	rm -rf /tmp/package /tmp/emulatorjs-*.tgz /tmp/emulatorjs-core-*.tgz

clean:
	$(MAKE) -C src clean
	rm -f web/my_game.gb $(TARGET)
	rm -f output.o output.c output.h output.lst output.sym
