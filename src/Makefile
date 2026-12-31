# Builds the Game Boy ROM (my_game.gb) from this folder: `make`, `make clean`.
UNAME_S := $(shell uname -s)
UNAME_M := $(shell uname -m)
ifeq ($(UNAME_S),Darwin)
    GBDK_HOME ?= $(HOME)/gbdk
else
    GBDK_HOME ?= /opt/gbdk
endif

# mod2gbt converts each song in sounds/ (sounds/<name>.mod) into
# sounds/<name>_gbt.c, the song song_<name>_Data in ROM bank 2.
ifeq ($(UNAME_S)-$(UNAME_M),Darwin-arm64)
    MOD2GBT = ./mod2gbt.mac-arm64
else ifeq ($(UNAME_S)-$(UNAME_M),Linux-x86_64)
    MOD2GBT = ./mod2gbt.linux-x86_64
endif

CC = $(GBDK_HOME)/bin/lcc
CFLAGS = -Wa-l -Wl-m -Wl-j -DUSE_SFR_FOR_REG -msm83:gb -O2
# MBC1 + RAM + battery (cartridge type 3), 8 ROM banks (128 KB), 1 RAM bank: the
# settings are saved in the battery-backed RAM (game_settings.c).
LFLAGS = -Wl-yt3 -Wl-yo8 -Wl-ya1

TARGET = my_game.gb

# Battle maps (see Maps/README.md), all built and played in Maps/order.txt's
# order automatically:
#  - every .c file directly in Maps exported from GBMB (anything except the
#    map system's own code below), drawn with the shared battle tileset;
#  - every folder Maps/<dir>/ with an atlas.c: one GBMB map, its own GBTD
#    tileset and the atlas.c that describes them.
MAP_SYSTEM_SRCS := Maps/maps.c Maps/tile_atlas.c
MAP_SRCS  := $(sort $(filter-out $(MAP_SYSTEM_SRCS),$(wildcard Maps/*.c)))
MAP_NAMES := $(notdir $(basename $(MAP_SRCS)))
MAP_DIRS  := $(sort $(patsubst %/atlas.c,%,$(wildcard Maps/*/atlas.c)))
MAP_DIR_SRCS := $(sort $(foreach d,$(MAP_DIRS),$(wildcard $(d)/*.c)))
MAP_OBJS  := $(MAP_SRCS:.c=.o) $(MAP_DIR_SRCS:.c=.o)
ifeq ($(strip $(MAP_NAMES)$(MAP_DIRS)),)
    $(error No maps found: export at least one map from GBMB into Maps)
endif

# The maps that are played, in order: Maps/order.txt names them one per line
# (a flat map by its file name, a map folder by its folder name; # starts a
# comment).  A map it doesn't list isn't played.  Without an order.txt every
# map is played, in alphabetical order.
MAP_KEYS  := $(MAP_NAMES) $(notdir $(MAP_DIRS))
MAP_ORDER := $(shell sed -e 's/\#.*//' Maps/order.txt 2>/dev/null)
MAP_UNKNOWN := $(filter-out $(MAP_KEYS),$(MAP_ORDER))
ifneq ($(strip $(MAP_UNKNOWN)),)
    $(error Maps/order.txt names maps that don't exist: $(MAP_UNKNOWN))
endif
ifeq ($(wildcard Maps/order.txt),)
    MAP_SEQ := $(MAP_KEYS)
else
    MAP_SEQ := $(MAP_ORDER)
endif
ifeq ($(strip $(MAP_SEQ)),)
    $(error Maps/order.txt lists no maps)
endif

# The music: every .mod in sounds/.  sounds/Sounds.c lists the playlist.
SONG_MODS := $(sort $(wildcard sounds/*.mod))
SONG_NAMES := $(notdir $(basename $(SONG_MODS)))
SONG_SRCS := $(SONG_NAMES:%=sounds/%_gbt.c)
SONG_OBJS := $(SONG_SRCS:.c=.o)
SONG_BANK := 2

# The story: Dialogue/Dialog.ink, converted to C by Dialogue/ink2c.py.
PYTHON ?= python3

OBJS = main.o fade.o game_settings.o characters/tileset.o levels/level1.o \
       sounds/Sounds.o sounds/sfx.o $(SONG_OBJS) \
       Dialogue/dialog.o Dialogue/dialog_data.o \
       UI/UI.o UI/ui_art.o UI/ui_text.o UI/ui_pointer.o UI/settings_screen.o \
       UI/writerUI/name_entry.o \
       UI/battle_menu.o UI/dialogue.o UI/NarrationUI/narration.o \
       pathfinding/astar.o grid/grid.o grid/anim_vbl.o \
       Maps/maps.o Maps/tile_atlas.o $(MAP_OBJS) \
       characters/unit.o characters/unit_stats.o \
       characters/player_anim.o characters/Waterfall_Tileset.o \
       weapons/weapon_fx.o weapons/magic_fx.o weapons/chest.o characters/sprite_art.o \
       battle/battle.o battle/boss.o \
       Art/defeated_screen.o Art/Defeated_illustration_final.o \
       titlescreen/titlescreen.o \
       gbt_player.o gbt_player_bank1.o

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) $(LFLAGS) -o $@ $^

%.o: %.c
	$(CC) $(CFLAGS) -c -o $@ $<

%.o: %.s
	$(CC) $(CFLAGS) -c -o $@ $<

main.o: main.c sounds/Sounds.h game_settings.h UI/settings_screen.h UI/writerUI/name_entry.h \
            fade.h battle/battle.h \
            titlescreen/titlescreen.h
fade.o: fade.c fade.h
game_settings.o: game_settings.c game_settings.h sounds/Sounds.h
UI/writerUI/name_entry.o: UI/writerUI/name_entry.c UI/writerUI/name_entry.h \
                          UI/writerUI/WriterUI.c UI/writerUI/WriterUI.h UI/ui_text.h \
                          UI/ui_pointer.h UI/NarrationUI/narration.h Dialogue/dialog.h \
                          Dialogue/dialog_data.h fade.h sounds/Sounds.h
UI/settings_screen.o: UI/settings_screen.c UI/settings_screen.h UI/SettingsUI.c \
                     UI/SettingsUI.h UI/ui_text.h UI/ui_pointer.h fade.h \
                     game_settings.h sounds/Sounds.h
sounds/Sounds.o: sounds/Sounds.c sounds/Sounds.h sounds/sfx.h gbt_player.h game_settings.h
sounds/sfx.o: sounds/sfx.c sounds/sfx.h gbt_player.h game_settings.h
Dialogue/dialog.o: Dialogue/dialog.c Dialogue/dialog.h Dialogue/dialog_data.h
UI/NarrationUI/narration.o: UI/NarrationUI/narration.c UI/NarrationUI/narration.h \
                UI/ui_text.h Dialogue/dialog.h \
                Dialogue/dialog_data.h sounds/Sounds.h \
                UI/NarrationUI/NarrationUI.c UI/NarrationUI/NarrationUI.h
Dialogue/dialog_data.o: Dialogue/dialog_data.c Dialogue/dialog_data.h

# Regenerated whenever Dialog.ink or the converter changes; edit the .ink.
Dialogue/dialog_data.c: Dialogue/Dialog.ink Dialogue/ink2c.py
	$(PYTHON) Dialogue/ink2c.py Dialogue/Dialog.ink $@
Dialogue/dialog_data.h: Dialogue/dialog_data.c
# Any file may include Dialogue/dialog.h, so generate the story first.
$(filter-out Dialogue/dialog_data.o,$(OBJS)): | Dialogue/dialog_data.h
characters/tileset.o: characters/tileset.c characters/tileset.h
levels/level1.o: levels/level1.c levels/level1.h
UI/UI.o: UI/UI.c UI/UI.h
UI/ui_text.o: UI/ui_text.c UI/ui_text.h
UI/ui_art.o: UI/ui_art.c \
                  UI/UI\ tiles/UI_tiles.c UI/UI\ tiles/UI_tiles.h \
                  UI/selector\ highlight\ tiles/selector.c \
                  UI/selector\ highlight\ tiles/selector.h
UI/ui_pointer.o: UI/ui_pointer.c UI/ui_pointer.h \
                     UI/pointer\ tiles/PointerSprites.c \
                     UI/pointer\ tiles/PointerSprites.h
UI/battle_menu.o: UI/battle_menu.c UI/battle_menu.h UI/UI.h \
                     UI/ui_text.h UI/ui_pointer.h characters/unit.h
UI/dialogue.o: UI/dialogue.c UI/dialogue.h UI/battle_menu.h \
                   UI/ui_text.h UI/dialogue_ui/DialogueBox.c \
                   UI/dialogue_ui/DialogueBox.h
pathfinding/astar.o: pathfinding/astar.c pathfinding/astar.h
grid/anim_vbl.o: grid/anim_vbl.c grid/anim_vbl.h
grid/grid.o: grid/grid.c grid/grid.h grid/anim_vbl.h pathfinding/astar.h \
                 UI/ui_text.h Maps/maps.h Maps/tile_atlas.h sounds/sfx.h
Maps/maps.o: Maps/maps.c Maps/maps.h sounds/sfx.h Maps/map_list.h \
                 Dialogue/dialog.h Dialogue/dialog_data.h \
                 $(MAP_SRCS:.c=.h) $(wildcard $(addsuffix /*.h,$(MAP_DIRS)))
$(MAP_SRCS:.c=.o): Maps/%.o: Maps/%.h
$(MAP_DIR_SRCS:.c=.o): Maps/maps.h sounds/sfx.h characters/Waterfall_Tileset.h $(wildcard $(addsuffix /*.h,$(MAP_DIRS)))

# Regenerated every build from the maps on disk, but only rewritten when the
# list changes, so maps.o rebuilds exactly when a map is added or removed.
# A flat map's array name (its GBMB label) is read from the
# `extern const unsigned char <label>[];` line in its .h, so the label
# doesn't have to match the filename.  In a map folder, the map's .h is the
# one with a `#define <label>Width` line (the tileset's .h has none).
MAP_LABEL = sed -n 's/^extern const unsigned char \([A-Za-z0-9_]*\)\[\];.*/\1/p'
MAP_DIR_LABEL = sed -n 's/^\#define \([A-Za-z0-9_]*\)Width .*/\1/p'
MAP_4BIT_ERROR = export it again from GBMB with Plane count \"1 plane (8 bits)\" - a 4-bit map only reaches tiles 0-15

Maps/map_list.h: FORCE $(wildcard Maps/order.txt)
	@for m in $(MAP_NAMES); do \
	   if [ -z "$$($(MAP_LABEL) Maps/$$m.h 2>/dev/null)" ]; then \
	     echo "error: Maps/$$m.h is missing or has no 'extern const unsigned char <label>[];' line - export the map from GBMB with its .h file" >&2; \
	     exit 1; \
	   fi; \
	   if grep -q '0.5 plane' Maps/$$m.h; then \
	     echo "error: Maps/$$m.h is a 4-bit map: $(MAP_4BIT_ERROR)" >&2; exit 1; \
	   fi; \
	 done
	@for d in $(MAP_DIRS); do \
	   n=0; for h in $$d/*.h; do \
	     if [ -n "$$($(MAP_DIR_LABEL) $$h)" ]; then \
	       n=$$((n+1)); \
	       if grep -q '0.5 plane' $$h; then \
	         echo "error: $$h is a 4-bit map: $(MAP_4BIT_ERROR)" >&2; exit 1; \
	       fi; \
	     fi; \
	   done; \
	   if [ $$n -ne 1 ]; then \
	     echo "error: $$d needs exactly one GBMB map (.c and .h), found $$n" >&2; exit 1; \
	   fi; \
	 done
	@{ echo "/* Generated by the Makefile from the maps in Maps - do not edit. */"; \
	   for m in $(MAP_NAMES); do echo "#include \"$$m.h\""; done; \
	   for d in $(MAP_DIRS); do for h in $$d/*.h; do \
	     [ -n "$$($(MAP_DIR_LABEL) $$h)" ] && echo "#include \"$${h#Maps/}\""; \
	   done; done; \
	   echo "#define MAP_LIST \\"; \
	   for k in $(MAP_SEQ); do \
	     if [ -d Maps/$$k ]; then \
	       for h in Maps/$$k/*.h; do \
	         l=$$($(MAP_DIR_LABEL) $$h); \
	         [ -n "$$l" ] && echo "    MAP_IN($$l, $$k) \\"; \
	       done; \
	     else \
	       echo "    MAP($$($(MAP_LABEL) Maps/$$k.h)) \\"; \
	     fi; \
	   done; \
	   echo ""; } > $@.tmp
	@cmp -s $@.tmp $@ || mv $@.tmp $@
	@rm -f $@.tmp

FORCE:
Maps/tile_atlas.o: Maps/tile_atlas.c Maps/tile_atlas.h Maps/maps.h sounds/sfx.h \
                   characters/tileset.h
characters/unit.o: characters/unit.c characters/unit.h \
                       characters/player_character.c \
                       characters/player_anim.h characters/unit_stats.h \
                       characters/sprite_art.h grid/grid.h UI/ui_text.h \
                       sounds/sfx.h
characters/unit_stats.o: characters/unit_stats.c characters/unit_stats.h
characters/player_anim.o: characters/player_anim.c \
                              characters/player_anim.h UI/ui_text.h
weapons/magic_fx.o: weapons/magic_fx.c weapons/magic_fx.h UI/ui_text.h grid/grid.h
weapons/chest.o: weapons/chest.c weapons/chest.h UI/ui_text.h grid/grid.h \
                 Maps/maps.h characters/unit.h
characters/sprite_art.o: characters/sprite_art.c characters/sprite_art.h UI/ui_text.h \
                         characters/player.c characters/Enemy1.c characters/boss_1.c \
                         characters/Boss_2.c characters/Magic_1_fx.c weapons/weapons.c \
                         weapons/treasure_chest.c
battle/boss.o: battle/boss.c battle/boss.h
weapons/weapon_fx.o: weapons/weapon_fx.c weapons/weapon_fx.h \
                         UI/ui_text.h characters/player_anim.h
battle/battle.o: battle/battle.c battle/battle.h sounds/Sounds.h \
                     fade.h characters/tileset.h grid/grid.h \
                     pathfinding/astar.h UI/ui_text.h \
                     UI/battle_menu.h UI/dialogue.h \
                     characters/unit.h characters/unit_stats.h \
                     characters/player_anim.h weapons/weapon_fx.h \
                     Art/defeated_screen.h Maps/maps.h sounds/sfx.h \
                     UI/NarrationUI/narration.h Dialogue/dialog.h Dialogue/dialog_data.h \
                     weapons/magic_fx.h battle/boss.h weapons/chest.h
Art/defeated_screen.o: Art/defeated_screen.c Art/defeated_screen.h \
                           Art/Defeated_illustration_final.h fade.h sounds/Sounds.h
Art/Defeated_illustration_final.o: Art/Defeated_illustration_final.c \
                                       Art/Defeated_illustration_final.h
titlescreen/titlescreen.o: titlescreen/titlescreen.c \
                               titlescreen/titlescreen.h \
                               titlescreen/titlescreen_data.c \
                               titlescreen/titlescreen_map.c \
                               UI/ui_pointer.h \
                               gbt_player.h
gbt_player.o: gbt_player.s
gbt_player_bank1.o: gbt_player_bank1.s
# mod2gbt always writes output.c in the current folder, so convert each song
# in a folder of its own and rename the result.
sounds/%_gbt.c: sounds/%.mod
	@test -n "$(MOD2GBT)" || { echo "error: no mod2gbt binary bundled for $(UNAME_S)-$(UNAME_M); build it from https://github.com/AntonioND/gbt-player (gb/legacy_gbdk/mod2gbt)" >&2; exit 1; }
	chmod +x $(MOD2GBT)
	rm -rf sounds/.mod2gbt_$* && mkdir -p sounds/.mod2gbt_$*
	cd sounds/.mod2gbt_$* && $(abspath $(MOD2GBT)) ../$*.mod song_$* $(SONG_BANK) > /dev/null
	mv sounds/.mod2gbt_$*/output.c $@
	rm -rf sounds/.mod2gbt_$*

.PHONY: all clean FORCE

clean:
	rm -f $(TARGET) my_game.ihx my_game.map my_game.noi my_game.sym Maps/map_list.h
	rm -f output.c output.h output.o output.lst output.sym output.asm
	rm -f sounds/*_gbt.c
	rm -f Dialogue/dialog_data.c Dialogue/dialog_data.h
	find . -type f \( -name '*.o' -o -name '*.lst' -o -name '*.sym' -o -name '*.asm' \) -delete
	find . -type f -name '*.map' -delete

