#ifndef UI_TEXT_H
#define UI_TEXT_H

#include <gb/gb.h>

/* ── VRAM layout ────────────────────────────────────────────────────────────
   These live here (not in the GBMB-generated UI.h) so regenerating the map
   files never clobbers them.

   The battle runs with LCDC's BKG/Window tile data in 0x8800 mode
   (battle.c's load_scene), which splits the 384 VRAM tiles three ways:
     BKG/Window tiles   0-127 at 0x9000  (only the background can use them)
     BKG/Window tiles 128-255 at 0x8800  (shared with sprite tiles 128-255)
     sprite tiles       0-127 at 0x8000  (only sprites can use them)
   so the map's tileset gets the whole shared half to itself and the sprites
   keep their own.

   Background (BKG/Window indices):
   tiles  0- 36:  font_min glyphs        (font_init + font_load)
   tiles 37- 44:  UI_Tiles[]             (8 tiles,  UI_TILE_BASE + 0..7)
   tile      45:  path highlight         (Selector[1])
   tiles 46- 47:  extra glyphs '/' ','   (2 tiles, font_min has no punctuation)
   tiles128-255:  the map's tileset      (up to 32 16x16 tiles × 4 sub-tiles)
   Sprites:
   tiles  0- 15:  Player[]               (16 tiles: 4 frames × 4 sub-tiles)
   tiles 16- 23:  PointerSprites[]       ( 8 tiles: 2 frames × 4 sub-tiles)
   tiles 24- 55:  the enemies' art, one of (no battle needs both):
                    Enemy[] at 24-39 and Boss_1[] at 40-55, or
                    Boss_2[] at 24-55    (2 sets × 4 frames × 4 sub-tiles)
   tiles 56- 87:  Weapons[]              (32 tiles: 8 frames × 4 sub-tiles)
   tile      88:  grid cursor corner     ( 1 tile, flipped ×4 into a 16×16 box)
   tiles 89- 94:  MagicFX[]              ( 6 tiles: 6 8×8 frames)
   tiles 95-102:  TreasureChest[]        ( 8 tiles: shut, open × 4 sub-tiles)
   (all loaded by characters/sprite_art.c)
   The _Static_asserts below stop the build if either side outgrows its
   128 tiles.
   ──────────────────────────────────────────────────────────────────────── */

/* Background */
#define TILE_BASE           128u                      /* map tileset          */
#define UI_TILE_BASE        37u                       /* UI border tiles      */
#define PATH_HIGHLIGHT_TILE (UI_TILE_BASE + 8u)       /* Selector[1]          */
#define GLYPH_TILE_BASE     (PATH_HIGHLIGHT_TILE + 1u) /* '/', ','            */
#define BKG_TILES_USED      (GLYPH_TILE_BASE + 2u)

/* Sprites */
#define PLAYER_TILE_BASE   0u                         /* 4 frames × 4 sub-tiles */
#define POINTER_TILE_BASE  (PLAYER_TILE_BASE + 16u)
#define ENEMY_TILE_BASE    (POINTER_TILE_BASE + 8u)   /* 4 frames × 4 sub-tiles */
#define BOSS_TILE_BASE     (ENEMY_TILE_BASE + 16u)    /* 4 frames × 4 sub-tiles */
#define BOSS2_TILE_BASE    ENEMY_TILE_BASE            /* 2 sets × 4 frames × 4,
                                                         instead of the two above */
#define WEAPON_TILE_BASE   (ENEMY_TILE_BASE + 32u)    /* 8 frames × 4 sub-tiles */
#define CURSOR_TILE_BASE   (WEAPON_TILE_BASE + 32u)
#define MAGIC_TILE_BASE    (CURSOR_TILE_BASE + 1u)    /* 6 8×8 frames          */
#define CHEST_TILE_BASE    (MAGIC_TILE_BASE + 6u)     /* 2 frames × 4 sub-tiles */
#define SPRITE_TILES_USED  (CHEST_TILE_BASE + 8u)

/* SDCC only warns on a failed _Static_assert, so these use arrays whose
   size goes negative instead. */
typedef char battle_bkg_tiles_must_fit_below_128
    [(BKG_TILES_USED <= 128u) ? 1 : -1];
typedef char battle_sprite_tiles_must_fit_below_128
    [(SPRITE_TILES_USED <= 128u) ? 1 : -1];

/* OAM slots.
   Slots 0-3 = player (hardwired in player_anim_apply), 4-7 = weapon swing,
   8-11 = grid cursor, 12-15 = UI pointer, 16+ = enemies (4 slots each).
   The weapon sits right after the player so it draws over enemies it hits. */
#define WEAPON_OAM_BASE   4
#define CURSOR_OAM_BASE   8
#define POINTER_OAM_BASE  12
#define ENEMY_OAM_BASE    16
#define MAGIC_OAM         24   /* after 2 enemies (ENEMY_COUNT in battle.c) */
#define CHEST_OAM_BASE    25   /* 4 slots; after the units, so one standing
                                  on the chest is drawn over it */

/* Tile arrays defined in ui_text.c (included from the respective data files). */
/* In bank 0 (UI/ui_art.c), readable from every bank. */
extern const unsigned char UI_Tiles[];
extern const unsigned char Selector[];

/* Write a null-terminated ASCII string to the Window tilemap.
   win_x / win_y are Window tile coordinates (0,0 = top-left of window).
   Supported characters: '0'-'9', 'A'-'Z', 'a'-'z'.  Everything else = blank. */
void ui_print(uint8_t win_x, uint8_t win_y, const char *str);

/* Write a decimal uint8 (0-255) to the Window tilemap. */
void ui_print_uint8(uint8_t win_x, uint8_t win_y, uint8_t value);

/* Load the extra punctuation glyphs ('/' and ',') into GLYPH_TILE_BASE.
   Call after font_load, whenever the scene's VRAM is (re)loaded. */
void ui_load_glyphs(void);

/* Blank a w×h block of the Window tilemap. */
void ui_clear(uint8_t win_x, uint8_t win_y, uint8_t w, uint8_t h);

/* Clear a w×h box, then word-wrap str into it (breaks at spaces; a word
   longer than w is cut).  Text that doesn't fit in h lines is dropped. */
void ui_print_wrapped(uint8_t win_x, uint8_t win_y, uint8_t w, uint8_t h,
                      const char *str);

/* Tiny string builders for status messages (no sprintf on the hot path).
   Both append at dst and return the new end (always NUL-terminated). */
char *ui_str_cat(char *dst, const char *src);
char *ui_str_u8(char *dst, uint8_t value);

#endif /* UI_TEXT_H */
