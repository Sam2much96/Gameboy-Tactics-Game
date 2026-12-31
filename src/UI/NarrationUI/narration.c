#pragma bank 3   /* with the story (Dialogue/dialog.c), which bank 1 has no room for */

/* Plays the story in the NarrationUI box (NarrationUI.c, made in GBMB);
   see narration.h. */

#include <gb/gb.h>
#include "narration.h"
#include "../ui_text.h"                  /* UI_TILE_BASE, GLYPH_TILE_BASE */
#include "../../Dialogue/dialog.h"
#include "../../sounds/Sounds.h"         /* sound_text_blip() */
#include "NarrationUI.h"
#include "NarrationUI.c"                 /* your GBMB box, in this bank */

/* Where the box sits: Window x 4 (WX 11) and y 48, so its 19x12 tiles end at
   the bottom of the screen.  The Window reaches the right edge, so column 19
   is drawn blank. */
#define BOX_WX        11u
#define BOX_WY        48u
#define WIN_COLS      20u
#define BOX_BLANK     8u                 /* map value past UI_tiles' 8 tiles */

/* The text area inside the border, a space in from it on each side. */
#define TEXT_X        2u
#define TEXT_Y        2u
#define TEXT_W        15u
#define TEXT_H        8u

/* Godot types 40 letters a second: 2 letters every 3 frames. */
#define NARRATION_CHARS_PER_SEC 40u
#define TYPE_NUM      2u
#define TYPE_DEN      3u

static char    line[TEXT_W * TEXT_H + 1u];
static char    cells[TEXT_H][TEXT_W];    /* the line laid out, ' ' = empty */
static uint8_t cell_count;               /* cells in reading order with text */
static uint8_t shown;                    /* letters typed so far */
static uint8_t typing;                   /* 1 while letters are still typing */
static uint8_t type_acc;
static uint8_t playing;
static uint8_t at_tag;                   /* stopped on a tag line */
static uint8_t last_tag;

/* The same font mapping as UI/ui_text.c (font_min, plus '/' and ','). */
static uint8_t char_tile(char ch)
{
    if (ch >= '0' && ch <= '9') return (uint8_t)(1u + (ch - '0'));
    if (ch >= 'A' && ch <= 'Z') return (uint8_t)(11u + (ch - 'A'));
    if (ch >= 'a' && ch <= 'z') return (uint8_t)(11u + (ch - 'a'));
    if (ch == '/') return GLYPH_TILE_BASE + 0u;
    if (ch == ',') return GLYPH_TILE_BASE + 1u;
    return 0u;
}

static void box_draw(void)
{
    uint8_t row_buf[WIN_COLS];
    uint8_t row, col, v;
    for (row = 0u; row < NarrationUIHeight; row++) {
        for (col = 0u; col < WIN_COLS; col++) {
            v = (col < NarrationUIWidth)
                    ? NarrationUI[(uint16_t)row * NarrationUIWidth + col]
                    : BOX_BLANK;
            row_buf[col] = (v < BOX_BLANK) ? (uint8_t)(UI_TILE_BASE + v) : 0u;
        }
        set_win_tiles(0u, row, WIN_COLS, 1u, row_buf);
    }
}

static void text_clear(void)
{
    uint8_t blank[TEXT_W];
    uint8_t row, col;
    for (col = 0u; col < TEXT_W; col++) blank[col] = 0u;
    for (row = 0u; row < TEXT_H; row++)
        set_win_tiles(TEXT_X, TEXT_Y + row, TEXT_W, 1u, blank);
}

/* Lay `line` out in cells[], breaking between words (like Godot's
   AUTOWRAP_WORD_SMART); a word longer than a row is cut. */
static void layout(void)
{
    uint8_t row = 0u, col = 0u, len, i;
    const char *s = line;

    for (row = 0u; row < TEXT_H; row++)
        for (col = 0u; col < TEXT_W; col++) cells[row][col] = ' ';
    row = col = 0u;
    cell_count = 0u;
    while (*s && row < TEXT_H) {
        if (*s == ' ') { s++; continue; }
        for (len = 0u; s[len] && s[len] != ' '; len++) ;
        if (col > 0u && col + 1u + len > TEXT_W) { row++; col = 0u; }
        if (row >= TEXT_H) break;
        if (col > 0u) col++;
        for (i = 0u; i < len; i++, s++)
            if (col < TEXT_W) { cells[row][col++] = *s; cell_count++; }
    }
}

/* Draw letters [from, to) of the line, counting only cells with text. */
static void draw_letters(uint8_t from, uint8_t to)
{
    uint8_t row, col, n = 0u, tile;
    for (row = 0u; row < TEXT_H && n < to; row++)
        for (col = 0u; col < TEXT_W && n < to; col++) {
            if (cells[row][col] == ' ') continue;
            if (n >= from) {
                tile = char_tile(cells[row][col]);
                set_win_tiles(TEXT_X + col, TEXT_Y + row, 1u, 1u, &tile);
            }
            n++;
        }
}

/* Start the next line of the knot; 0 when the knot has ended.  A tag line
   stops it (at_tag) until the caller has dealt with it (narration_resume). */
static uint8_t next_line(void)
{
    uint8_t kind, tag;
    kind = dialog_next(line, sizeof line, &tag);
    if (kind == DIALOG_TAG) {
        at_tag   = 1u;
        last_tag = tag;
        return 1u;
    }
    if (kind == DIALOG_END) return 0u;
    text_clear();
    layout();
    shown    = 0u;
    type_acc = 0u;
    typing   = 1u;
    return 1u;
}

static void finish(void)
{
    uint8_t row, blank[WIN_COLS];
    for (row = 0u; row < WIN_COLS; row++) blank[row] = 0u;
    HIDE_WIN;
    for (row = 0u; row < NarrationUIHeight; row++)
        set_win_tiles(0u, row, WIN_COLS, 1u, blank);
    playing = 0u;
}

void narration_start(uint8_t knot) BANKED
{
    dialog_start(knot);
    box_draw();
    move_win(BOX_WX, BOX_WY);
    SHOW_WIN;
    playing = 1u;
    at_tag  = 0u;
    if (!next_line()) finish();
}

uint8_t narration_tag(void) BANKED
{
    return last_tag;
}

void narration_resume(void) BANKED
{
    at_tag = 0u;
    if (playing && !next_line()) finish();
}

uint8_t narration_tick(uint8_t pressed) BANKED
{
    uint8_t before;
    if (!playing) return NARRATION_DONE;
    if (at_tag) return NARRATION_TAG;

    if (typing) {
        before = shown;
        if (pressed & J_A) {
            shown = cell_count;            /* A: the whole line at once */
        } else {
            type_acc += TYPE_NUM;
            while (type_acc >= TYPE_DEN && shown < cell_count) {
                type_acc -= TYPE_DEN;
                shown++;
            }
        }
        if (shown != before) {
            draw_letters(before, shown);
            sound_text_blip();
        }
        if (shown >= cell_count) typing = 0u;
    } else if (pressed & J_A) {
        if (!next_line()) finish();        /* A: the next line */
    }
    if (!playing) return NARRATION_DONE;
    return at_tag ? NARRATION_TAG : NARRATION_PLAYING;
}
