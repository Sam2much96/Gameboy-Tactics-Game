#pragma bank 2   /* with the title screen, which opens it */

/* The settings screen; see settings_screen.h. */

#include <gb/gb.h>
#include <gbdk/font.h>
#include "settings_screen.h"
#include "SettingsUI.h"
#include "SettingsUI.c"                 /* your GBMB panel, in this bank */
#include "ui_text.h"                    /* UI_TILE_BASE, UI_Tiles[] (bank 0) */
#include "ui_pointer.h"
#include "../fade.h"
#include "../game_settings.h"
#include "../sounds/Sounds.h"

#define MAP_BLANK     8u                /* map value past UI_tiles' 8 tiles */

/* Glyphs the battle font doesn't have, after the UI border tiles. */
#define DOT_TILE      (UI_TILE_BASE + 8u)
#define TRACK_TILE    (UI_TILE_BASE + 9u)
#define KNOB_TILE     (UI_TILE_BASE + 10u)
static const uint8_t glyphs[3u * 16u] = {
    /* '.'  */ 0,0, 0,0, 0,0, 0,0, 0,0, 0x30,0x30, 0x30,0x30, 0,0,
    /* track */ 0,0, 0,0, 0,0, 0xFF,0xFF, 0xFF,0xFF, 0,0, 0,0, 0,0,
    /* knob  */ 0,0, 0x3C,0x3C, 0x7E,0x7E, 0x7E,0x7E, 0x7E,0x7E, 0x7E,0x7E, 0x3C,0x3C, 0,0,
};

/* Rows (in tiles) and where the text starts. */
#define TITLE_ROW   2u
#define MUSIC_ROW   5u
#define SFX_ROW     7u
#define SPEED_ROW   9u
#define SLIDER_ROW  11u
#define BACK_ROW    14u
#define LABEL_COL   4u
#define VALUE_COL   15u
#define SLIDER_COL  2u                  /* 16 cells: one per 0.1 from 0.5 */

enum { ITEM_MUSIC, ITEM_SFX, ITEM_SPEED, ITEM_BACK, ITEM_COUNT };
static const uint8_t ITEM_ROW[ITEM_COUNT] = { MUSIC_ROW, SFX_ROW, SPEED_ROW, BACK_ROW };

#define PTR_VRAM 0u
#define PTR_OAM  0u
#define PTR_X    16u                    /* screen px: the column before the text */

/* font_min: 0 blank, 1-10 '0'-'9', 11-36 'A'-'Z'. */
static uint8_t char_tile(char c)
{
    if (c >= '0' && c <= '9') return (uint8_t)(1u + (c - '0'));
    if (c >= 'A' && c <= 'Z') return (uint8_t)(11u + (c - 'A'));
    if (c == '.') return DOT_TILE;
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

static void draw_panel(void)
{
    uint8_t row_buf[SettingsUIWidth];
    uint8_t row, col, v;
    for (row = 0u; row < SettingsUIHeight; row++) {
        for (col = 0u; col < SettingsUIWidth; col++) {
            v = SettingsUI[(uint16_t)row * SettingsUIWidth + col];
            row_buf[col] = (v < MAP_BLANK) ? (uint8_t)(UI_TILE_BASE + v) : 0u;
        }
        set_bkg_tiles(0u, row, SettingsUIWidth, 1u, row_buf);
    }
}

static void draw_values(void)
{
    char speed[6];
    uint8_t i, t;

    print(VALUE_COL, MUSIC_ROW, music_enabled ? "ON " : "OFF");
    print(VALUE_COL, SFX_ROW,   sfx_enabled   ? "ON " : "OFF");

    /* "1.0X", like Godot's "%.1fx" */
    speed[0] = (char)('0' + game_speed / 10u);
    speed[1] = '.';
    speed[2] = (char)('0' + game_speed % 10u);
    speed[3] = 'X';
    speed[4] = 0;
    print(VALUE_COL, SPEED_ROW, speed);

    /* The slider: a track with the knob on this speed's cell. */
    for (i = 0u; i <= MAX_GAME_SPEED - MIN_GAME_SPEED; i++) {
        t = (i == game_speed - MIN_GAME_SPEED) ? KNOB_TILE : TRACK_TILE;
        set_bkg_tiles(SLIDER_COL + i, SLIDER_ROW, 1u, 1u, &t);
    }
}

void run_settings(void) BANKED
{
    uint8_t   item = ITEM_MUSIC, keys, pressed, prev_keys;
    UIPointer ptr;

    DISPLAY_OFF;
    HIDE_WIN;
    font_init();
    font_load(font_min);
    set_bkg_data(UI_TILE_BASE, 8u, UI_Tiles);
    set_bkg_data(DOT_TILE, 3u, glyphs);
    draw_panel();
    print(6u, TITLE_ROW, "SETTINGS");
    print(LABEL_COL, MUSIC_ROW, "MUSIC");
    print(LABEL_COL, SFX_ROW,   "SFX");
    print(LABEL_COL, SPEED_ROW, "GAME SPEED");
    print(LABEL_COL, BACK_ROW,  "BACK");
    draw_values();
    move_bkg(0u, 0u);

    OBP0_REG = 0xE4u;                   /* the pointer's palette */
    pointer_init(&ptr, PTR_VRAM, PTR_OAM);
    pointer_move(&ptr, PTR_X, (uint8_t)(ITEM_ROW[item] * 8u));
    SHOW_BKG;
    SHOW_SPRITES;
    DISPLAY_ON;
    fadein();

    prev_keys = joypad();               /* the title's A may still be held */
    while (1) {
        wait_vbl_done();
        music_update();
        keys      = joypad();
        pressed   = keys & ~prev_keys;
        prev_keys = keys;

        if ((pressed & J_UP) && item > 0u) {
            item--;
        } else if ((pressed & J_DOWN) && item < ITEM_COUNT - 1u) {
            item++;
        } else if (pressed & (J_LEFT | J_RIGHT)) {
            if (item != ITEM_SPEED) continue;   /* only the slider moves */
            settings_set_game_speed((pressed & J_LEFT) ? game_speed - 1u
                                                       : game_speed + 1u);
            draw_values();
            continue;
        } else if (pressed & J_A) {
            if (item == ITEM_MUSIC)    settings_set_music(!music_enabled);
            else if (item == ITEM_SFX) settings_set_sfx(!sfx_enabled);
            else if (item == ITEM_BACK) break;
            draw_values();
            continue;
        } else if (pressed & J_B) {
            break;                      /* B: back, too */
        } else {
            continue;
        }
        pointer_move(&ptr, PTR_X, (uint8_t)(ITEM_ROW[item] * 8u));
    }

    pointer_anim_select(&ptr);
    pointer_hide(&ptr);
    fadeout();
    DISPLAY_OFF;
}
