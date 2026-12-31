#pragma bank 4   /* the intro scene and the writer keyboard; see name_entry.h */

#include <gb/gb.h>
#include <gbdk/font.h>
#include "name_entry.h"
#include "WriterUI.h"
#include "WriterUI.c"                      /* your GBMB writer, in this bank */
#include "../ui_text.h"                    /* UI_TILE_BASE, GLYPH_TILE_BASE, UI_Tiles */
#include "../ui_pointer.h"
#include "../NarrationUI/narration.h"
#include "../../Dialogue/dialog.h"
#include "../../fade.h"
#include "../../sounds/Sounds.h"

char player_name[NAME_MAX + 1u];

#define MAP_BLANK 8u                        /* map value past UI_tiles' 8 tiles */

/* The narration box's '/' and ',' (the battle loads the same ones from
   UI/ui_text.c, which is in bank 1). */
static const uint8_t glyphs[2u * 16u] = {
    /* '/' */ 0x02,0x02, 0x04,0x04, 0x08,0x08, 0x10,0x10,
              0x20,0x20, 0x40,0x40, 0x00,0x00, 0x00,0x00,
    /* ',' */ 0x00,0x00, 0x00,0x00, 0x00,0x00, 0x00,0x00,
              0x18,0x18, 0x18,0x18, 0x30,0x30, 0x00,0x00,
};

/* ── The keyboard ──
   Godot's WriterUI rows A-I, J-R, S-Z and an END key, as 6 keys a row,
   3 columns apart, so the 16-pixel hand to the left of a key never covers
   the key before it.  Godot's lowercase rows are left out: the Game Boy font
   only has capitals, so they'd look the same. */
#define KEY_COLS     6u
#define KEY_ROWS     5u
#define KEY_X0       3u                     /* map column of a row's first key */
#define KEY_DX       3u
#define KEY_Y0       5u                     /* map row of the first row */
#define KEY_DY       2u
#define END_KEY      '#'                    /* stands for END in the layout */
static const char KEYS[KEY_ROWS][KEY_COLS + 1u] = {
    "ABCDEF", "GHIJKL", "MNOPQR", "STUVWX", "YZ#",
};
static const uint8_t ROW_LEN[KEY_ROWS] = { 6u, 6u, 6u, 6u, 3u };

#define NAME_ROW     1u                     /* in the small box at the top */
#define NAME_COL     2u
#define HELP_ROW     15u

#define PTR_VRAM 0u
#define PTR_OAM  0u

/* font_min: 0 blank, 1-10 '0'-'9', 11-36 'A'-'Z' (either case). */
static uint8_t char_tile(char c)
{
    if (c >= '0' && c <= '9') return (uint8_t)(1u + (c - '0'));
    if (c >= 'A' && c <= 'Z') return (uint8_t)(11u + (c - 'A'));
    if (c >= 'a' && c <= 'z') return (uint8_t)(11u + (c - 'a'));
    return 0u;
}

static void print(uint8_t x, uint8_t y, const char *s)
{
    uint8_t t;
    while (*s) {
        t = char_tile(*s++);
        set_bkg_tiles(x++, y, 1u, 1u, &t);
    }
}

static void clear_screen(void)
{
    fill_bkg_rect(0u, 0u, 20u, 18u, 0u);
}

static void draw_writer(void)
{
    uint8_t row_buf[WriterUIWidth];
    uint8_t row, col, v;
    char key[2];

    for (row = 0u; row < WriterUIHeight; row++) {
        for (col = 0u; col < WriterUIWidth; col++) {
            v = WriterUI[(uint16_t)row * WriterUIWidth + col];
            row_buf[col] = (v < MAP_BLANK) ? (uint8_t)(UI_TILE_BASE + v) : 0u;
        }
        set_bkg_tiles(0u, row, WriterUIWidth, 1u, row_buf);
    }
    key[1] = 0;
    for (row = 0u; row < KEY_ROWS; row++)
        for (col = 0u; col < ROW_LEN[row]; col++) {
            key[0] = KEYS[row][col];
            print(KEY_X0 + col * KEY_DX, KEY_Y0 + row * KEY_DY,
                  key[0] == END_KEY ? "END" : key);
        }
    print(2u, HELP_ROW, "B DELETE");
}

/* The typed name in the box at the top, or "NAME" (Godot's placeholder)
   while it's empty. */
static void draw_name(uint8_t len)
{
    static const char blanks[] = "        ";
    print(NAME_COL, NAME_ROW, blanks);
    print(NAME_COL, NAME_ROW, len ? (const char *)player_name : "NAME");
}

/* The hand's pressed frame (frame 1 of the pointer art), or its normal one:
   Godot's PRESS_FLASH_TIME, shown without stopping input or music.
   OAM 0-3 = TL, TR, BL, BR; the art is GBTD column-major (TL, BL, TR, BR). */
#define PRESS_FLASH_FRAMES 7u               /* 0.12 s */
static void hand_frame(uint8_t pressed)
{
    uint8_t v = PTR_VRAM + (pressed ? 4u : 0u);
    set_sprite_tile(PTR_OAM + 0u, v + 0u);
    set_sprite_tile(PTR_OAM + 1u, v + 2u);
    set_sprite_tile(PTR_OAM + 2u, v + 1u);
    set_sprite_tile(PTR_OAM + 3u, v + 3u);
}

static void point_at(UIPointer *ptr, uint8_t r, uint8_t c)
{
    pointer_move(ptr, (uint8_t)((KEY_X0 + c * KEY_DX) * 8u - 16u),
                      (uint8_t)((KEY_Y0 + r * KEY_DY) * 8u));
}

/* Godot's _on_tag(ASK_NAME): the writer, until END (or START). */
static void ask_name(void)
{
    UIPointer ptr;
    uint8_t   r = 0u, c = 0u, len = 0u, keys, pressed, prev_keys, flash = 0u;
    char      k;

    HIDE_WIN;                                /* the narration box steps aside */
    draw_writer();
    player_name[0] = 0;
    draw_name(0u);
    OBP0_REG = 0xE4u;
    pointer_init(&ptr, PTR_VRAM, PTR_OAM);
    point_at(&ptr, r, c);
    SHOW_SPRITES;

    prev_keys = joypad();
    while (1) {
        wait_vbl_done();
        music_update();
        keys      = joypad();
        pressed   = keys & ~prev_keys;
        prev_keys = keys;
        if (flash && --flash == 0u) hand_frame(0u);
        if (!pressed) continue;

        if (pressed & J_LEFT)  c = c ? c - 1u : ROW_LEN[r] - 1u;
        if (pressed & J_RIGHT) c = (c + 1u < ROW_LEN[r]) ? c + 1u : 0u;
        if (pressed & (J_UP | J_DOWN)) {
            if (pressed & J_UP) r = r ? r - 1u : KEY_ROWS - 1u;
            else                r = (r + 1u < KEY_ROWS) ? r + 1u : 0u;
            if (c >= ROW_LEN[r]) c = ROW_LEN[r] - 1u;   /* a shorter row */
        }
        if (pressed & J_START) break;
        if (pressed & J_A) {
            k = KEYS[r][c];
            if (k == END_KEY) break;
            if (len < NAME_MAX) {
                player_name[len++] = k;
                player_name[len]   = 0;
                draw_name(len);
            }
            hand_frame(1u);
            flash = PRESS_FLASH_FRAMES;
        }
        if ((pressed & J_B) && len) {
            player_name[--len] = 0;
            draw_name(len);
        }
        point_at(&ptr, r, c);
    }

    hand_frame(0u);
    pointer_hide(&ptr);
    /* An empty name keeps the story's own ("Hero"). */
    dialog_set_var(DIALOG_VAR_PLAYER_NAME, len ? player_name : 0);
    clear_screen();
    SHOW_WIN;
}

void run_intro(void) BANKED
{
    uint8_t keys, pressed, prev_keys, r;

    DISPLAY_OFF;
    HIDE_SPRITES;
    font_init();
    font_load(font_min);
    set_bkg_data(UI_TILE_BASE, 8u, UI_Tiles);
    set_bkg_data(GLYPH_TILE_BASE, 2u, glyphs);
    clear_screen();
    move_bkg(0u, 0u);
    player_name[0] = 0;
    dialog_set_var(DIALOG_VAR_PLAYER_NAME, 0);   /* a new game: "Hero" until named */

    SHOW_BKG;
    DISPLAY_ON;
    fadein();

    narration_start(DIALOG_KNOT_INTRO);
    prev_keys = joypad();                        /* the title's A may still be held */
    do {
        wait_vbl_done();
        music_update();
        keys      = joypad();
        pressed   = keys & ~prev_keys;
        prev_keys = keys;
        r = narration_tick(pressed);
        if (r == NARRATION_TAG) {
            if (narration_tag() == DIALOG_TAG_ASK_NAME) {
                ask_name();
                prev_keys = joypad();            /* END's A doesn't skip a line */
            }
            narration_resume();
        }
    } while (r != NARRATION_DONE);

    fadeout();
    DISPLAY_OFF;
    HIDE_WIN;
    HIDE_SPRITES;
}
