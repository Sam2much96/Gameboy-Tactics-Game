#pragma bank 1   /* battle scene code lives in ROM bank 1 — see battle/battle.h */

#include "grid.h"
#include "anim_vbl.h"
#include "../UI/ui_text.h"   /* TILE_BASE, PATH_HIGHLIGHT_TILE, CURSOR_* */

typedef char astar_must_hold_the_largest_map
    [(ASTAR_MAX_CELLS >= MAP_MAX_CELLS) ? 1 : -1];

#define INPUT_DELAY 10

/* Camera: how close (px) the followed box may get to a screen edge, and
   how fast it scrolls (px per frame; the fast speed when far behind). */
#define CAMERA_MARGIN     32u
#define CAMERA_SPEED       2u
#define CAMERA_FAST_SPEED  4u
#define CAMERA_FAST_DIST  32u

/* The BKG map is 32×32 tiles = 16×16 cells; map cell (x, y) is drawn in
   ring slot (x & 15, y & 15). */
#define RING_CELLS 16u
#define RING_MASK  15u
#define NO_CELL    0xFFu

// ─────────────────────────────────────────────
// THE GRID — equivalent to Godot's Dic{}
// Godot's Dic[cell]["Type"], now read from the current map: each cell's
// flags are its 16x16 tile's entry in the map's atlas (Maps/maps.h), or the
// cell's entry in the atlas's per-cell collision grid when it has one.
// ─────────────────────────────────────────────

static uint8_t cell_flags[MAP_MAX_CELLS];   /* TILE_SOLID etc., y*map_w+x */

/* The camera shake's state (see grid_shake() below). */
static uint8_t shake_left, shake_wait;
static int8_t  shake_dx, shake_dy;
static uint16_t shake_seed = 0xACE1u;

uint8_t  map_w, map_h;
uint16_t cam_x, cam_y;
static uint16_t cam_tx, cam_ty;             /* where the camera is heading */
static uint16_t cam_max_x, cam_max_y;

uint8_t cursor_x = 0; // current cursor column (0 to map_w-1)
uint8_t cursor_y = 0; // current cursor row    (0 to map_h-1)

static uint8_t input_timer = 0;

/* Which map column / row each ring slot holds (NO_CELL = nothing yet).
   Invariant: whenever both are set, BKG slot (sx, sy) shows cell
   (col_in_slot[sx], row_in_slot[sy]). */
static uint8_t col_in_slot[RING_CELLS];
static uint8_t row_in_slot[RING_CELLS];

/* Animated tiles: frame counter and the frame each one shows. */
static uint8_t anim_timer[4];
static uint8_t anim_frame[4];
#define MAX_ANIMS 4u

/* Corner of the cursor box: top row + left column, color 1.  OBP1 maps it
   to white; flipping it into the other three corners closes the box. */
static const unsigned char cursor_corner[16] = {
    0xFF,0x00, 0x80,0x00, 0x80,0x00, 0x80,0x00,
    0x80,0x00, 0x80,0x00, 0x80,0x00, 0x80,0x00,
};

static const MapDef   *cur_map;
static const MapAtlas *cur_atlas;

/* 16x16 tileset tile in one cell. */
static uint8_t map_tile(uint8_t gx, uint8_t gy)
{
    return cur_map->data[(uint16_t)gy * map_w + gx];
}

// ─────────────────────────────────────────────
// grid_init()
// Equivalent to Godot's _ready() loop that filled Dic[cell], but the cell
// data now comes from the map and its atlas instead of "Grass".
// ─────────────────────────────────────────────

void grid_init(const MapDef *map)
{
    uint8_t  x, y, t, count;
    uint16_t i;

    /* Selector[1] = path-highlight — must be loaded via set_bkg_data so the
       BKG layer reads it from the correct tile bank. */
    set_bkg_data(PATH_HIGHLIGHT_TILE, 1, Selector + 16u);

    cur_map   = map;
    cur_atlas = map->atlas;
    map_w     = map->w;
    map_h     = map->h;
    astar_set_size(map_w, map_h);

    count = cur_atlas->tile_count;
    if (count > MAP_TILES_MAX) count = MAP_TILES_MAX;
    set_bkg_data(TILE_BASE, (uint8_t)(count * 4u), cur_atlas->tiles);

    i = 0u;
    for (y = 0u; y < map_h; y++)
        for (x = 0u; x < map_w; x++) {
            if (cur_atlas->collision) {
                /* The map's own per-cell collision grid. */
                cell_flags[i] = cur_atlas->collision[i];
                i++;
                continue;
            }
            t = map_tile(x, y);
            /* Tiles past the end of the table count as solid so a bad map
               can't send units into garbage. */
            cell_flags[i++] = (t < count) ? cur_atlas->flags[t] : TILE_SOLID;
        }

    for (i = 0u; i < MAX_ANIMS; i++) { anim_timer[i] = 0u; anim_frame[i] = 0u; }
    anim_vbl_install();
    shake_left = 0u;
    shake_dx = shake_dy = 0;
    anim_vbl_dst = 0;
    /* A tile animated from a separate tileset starts on that tileset's
       first frame, not on the map tileset's art. */
    for (i = 0u; i < cur_atlas->anim_count && i < MAX_ANIMS; i++)
        if (cur_atlas->anims[i].frames)
            set_bkg_data((uint8_t)(TILE_BASE + cur_atlas->anims[i].tile * 4u), 4u,
                         cur_atlas->anims[i].frames);

    cam_max_x = CELL_PX_X(map_w) - SCREEN_PX_W;
    cam_max_y = CELL_PX_Y(map_h) - SCREEN_PX_H;
    cam_x = cam_y = cam_tx = cam_ty = 0u;
}

uint8_t grid_cell_walkable(uint8_t gx, uint8_t gy)
{
    return !(cell_flags[(uint16_t)gy * map_w + gx] & TILE_SOLID);
}

uint8_t grid_in_bounds(int8_t x, int8_t y)
{
    return x >= 0 && y >= 0 && (uint8_t)x < map_w && (uint8_t)y < map_h;
}

// ─────────────────────────────────────────────
// Drawing cells into the BKG ring
// ─────────────────────────────────────────────

/* 1 if the cell is the one its ring slot currently holds. */
static uint8_t cell_in_ring(uint8_t gx, uint8_t gy)
{
    return col_in_slot[gx & RING_MASK] == gx && row_in_slot[gy & RING_MASK] == gy;
}

static void put_cell(uint8_t gx, uint8_t gy, const uint8_t *tiles)
{
    set_bkg_tiles((uint8_t)((gx & RING_MASK) * 2u),
                  (uint8_t)((gy & RING_MASK) * 2u), 2u, 2u, tiles);
}

/* One cell from its 16x16 map tile.  The tileset sits at VRAM TILE_BASE
   with each 16x16 tile stored as 4 sub-tiles in GBTD's order: top-left,
   bottom-left, top-right, bottom-right. */
static void draw_cell(uint8_t gx, uint8_t gy)
{
    uint8_t tiles[4];
    uint8_t base = TILE_BASE + map_tile(gx, gy) * 4u;
    tiles[0] = base + 0u;   /* top-left     */
    tiles[1] = base + 2u;   /* top-right    */
    tiles[2] = base + 1u;   /* bottom-left  */
    tiles[3] = base + 3u;   /* bottom-right */
    put_cell(gx, gy, tiles);
}

void grid_restore_cell(uint8_t gx, uint8_t gy)
{
    if (cell_in_ring(gx, gy)) draw_cell(gx, gy);
}

void grid_highlight_cell(uint8_t gx, uint8_t gy)
{
    uint8_t tiles[4];
    if (!cell_in_ring(gx, gy)) return;
    tiles[0] = tiles[1] = tiles[2] = tiles[3] = PATH_HIGHLIGHT_TILE;
    put_cell(gx, gy, tiles);
}

/* Make the ring hold every cell the camera can see, redrawing only the
   columns and rows whose slots change. */
static void stream_cells(void)
{
    uint8_t c0 = (uint8_t)(cam_x >> 4), r0 = (uint8_t)(cam_y >> 4);
    uint8_t c1 = (uint8_t)((cam_x + SCREEN_PX_W - 1u) >> 4);
    uint8_t r1 = (uint8_t)((cam_y + SCREEN_PX_H - 1u) >> 4);
    uint8_t x, y, s;

    if (c1 >= map_w) c1 = map_w - 1u;
    if (r1 >= map_h) r1 = map_h - 1u;

    for (y = r0; y <= r1; y++) {
        if (row_in_slot[y & RING_MASK] == y) continue;
        row_in_slot[y & RING_MASK] = y;
        for (s = 0u; s < RING_CELLS; s++)
            if (col_in_slot[s] != NO_CELL) draw_cell(col_in_slot[s], y);
    }
    for (x = c0; x <= c1; x++) {
        if (col_in_slot[x & RING_MASK] == x) continue;
        col_in_slot[x & RING_MASK] = x;
        for (s = 0u; s < RING_CELLS; s++)
            if (row_in_slot[s] != NO_CELL) draw_cell(x, row_in_slot[s]);
    }
}

// ─────────────────────────────────────────────
// grid_draw()
// Draws the BKG layer directly from the map, for the current camera.
// ─────────────────────────────────────────────

void grid_draw(void)
{
    uint8_t s;
    for (s = 0u; s < RING_CELLS; s++) col_in_slot[s] = row_in_slot[s] = NO_CELL;
    stream_cells();
    move_bkg((uint8_t)cam_x, (uint8_t)cam_y);
}

// ─────────────────────────────────────────────
// Camera
// ─────────────────────────────────────────────

/* Smallest camera move (on one axis) that keeps [p, p+16) at least
   CAMERA_MARGIN px inside a screen of `screen` px, clamped to the map. */
static uint16_t follow_axis(uint16_t cam, uint16_t p, uint8_t screen, uint16_t max)
{
    uint16_t lo = (p + CELL_PX + CAMERA_MARGIN > screen)
                      ? (uint16_t)(p + CELL_PX + CAMERA_MARGIN - screen) : 0u;
    uint16_t hi = (p > CAMERA_MARGIN) ? (uint16_t)(p - CAMERA_MARGIN) : 0u;
    if (cam < lo) cam = lo;
    if (cam > hi) cam = hi;
    if (cam > max) cam = max;
    return cam;
}

void camera_follow_px(uint16_t wx, uint16_t wy)
{
    cam_tx = follow_axis(cam_tx, wx, SCREEN_PX_W, cam_max_x);
    cam_ty = follow_axis(cam_ty, wy, SCREEN_PX_H, cam_max_y);
}

void camera_follow_cell(uint8_t gx, uint8_t gy)
{
    camera_follow_px(CELL_PX_X(gx), CELL_PX_Y(gy));
}

/* Centre the cell on screen (as far as the map edges allow), no scrolling. */
void camera_snap_to_cell(uint8_t gx, uint8_t gy)
{
    uint16_t px = CELL_PX_X(gx), py = CELL_PX_Y(gy);
    cam_tx = (px > (SCREEN_PX_W - CELL_PX) / 2u) ? px - (SCREEN_PX_W - CELL_PX) / 2u : 0u;
    cam_ty = (py > (SCREEN_PX_H - CELL_PX) / 2u) ? py - (SCREEN_PX_H - CELL_PX) / 2u : 0u;
    if (cam_tx > cam_max_x) cam_tx = cam_max_x;
    if (cam_ty > cam_max_y) cam_ty = cam_max_y;
    cam_x = cam_tx;
    cam_y = cam_ty;
}

uint8_t camera_settled(void)
{
    return cam_x == cam_tx && cam_y == cam_ty;
}

static uint16_t step_toward(uint16_t v, uint16_t target)
{
    uint16_t d = (v < target) ? target - v : v - target;
    uint8_t  sp = (d > CAMERA_FAST_DIST) ? CAMERA_FAST_SPEED : CAMERA_SPEED;
    if (d <= sp) return target;
    return (v < target) ? v + sp : v - sp;
}

/* ── Camera shake ──
   Godot's CameraShake (scripts/Camera/camera_shake.gd): the view jumps by up
   to SHAKE_STRENGTH pixels, easing down to 0 over SHAKE_FRAMES, a new jump
   every SHAKE_INTERVAL frames.  Like Godot, only an offset moves (shake_dx/dy,
   added to the scroll and to every sprite's camera position), never cam_x/y,
   so the camera's follow is untouched and it settles back exactly. */
#define SHAKE_STRENGTH 3u      /* px: Godot's strength 3.0          */
#define SHAKE_FRAMES   21u     /* 0.35 s: Godot's duration          */
#define SHAKE_INTERVAL 2u      /* 0.03 s: Godot's interval          */

void grid_shake(void)
{
    shake_left = SHAKE_FRAMES;   /* restarts at full strength if running */
    shake_wait = 0u;
}

/* A whole number of pixels in -amount..amount. */
static int8_t shake_step(uint8_t amount)
{
    shake_seed = shake_seed * 25173u + 13849u;
    return (int8_t)((uint8_t)(shake_seed >> 8) % (uint8_t)(amount * 2u + 1u)) -
           (int8_t)amount;
}

/* Once a frame; 1 when the offset changed (sprites need re-placing). */
static uint8_t shake_tick(void)
{
    uint8_t amount;
    if (!shake_left) return 0u;
    if (--shake_left == 0u) {
        shake_dx = shake_dy = 0;
        return 1u;
    }
    if (shake_wait) { shake_wait--; return 0u; }
    shake_wait = SHAKE_INTERVAL - 1u;
    amount = (uint8_t)((SHAKE_STRENGTH * shake_left + SHAKE_FRAMES / 2u) / SHAKE_FRAMES);
    shake_dx = shake_step(amount);
    shake_dy = shake_step(amount);
    return 1u;
}

uint8_t grid_oam_pos(uint16_t wx, uint16_t wy, uint8_t *ox, uint8_t *oy)
{
    /* On screen if any of the 16x16 box is: wx in (cam_x-16, cam_x+160). */
    if (wx + CELL_PX <= cam_x || wx >= cam_x + SCREEN_PX_W ||
        wy + CELL_PX <= cam_y || wy >= cam_y + SCREEN_PX_H) return 0u;
    *ox = (uint8_t)(wx - cam_x + 8u - shake_dx);
    *oy = (uint8_t)(wy - cam_y + 16u - shake_dy);
    return 1u;
}

/* Animated tiles: copy the frame's art over the painted tile's VRAM. */
/* Copy one 16x16 tile's art (4 VRAM tiles, 64 bytes) into map tile `tile`
   at the next VBlank (anim_vbl.c).  BKG tile data is in 0x8800 mode in
   battle: tile 128 is at 0x8800. */
static void anim_copy(uint8_t tile, const uint8_t *src)
{
    anim_vbl_src = src;
    anim_vbl_dst = (uint8_t *)(0x8800u +
                   (uint16_t)(TILE_BASE - 128u + tile * 4u) * 16u);
}

static void tick_anims(void)
{
    uint8_t i, n = cur_atlas->anim_count, copied = 0u;
    const TileAnim *a;
    if (n > MAX_ANIMS) n = MAX_ANIMS;
    for (i = 0u; i < n; i++) {
        a = &cur_atlas->anims[i];
        if (++anim_timer[i] < a->period) continue;
        if (copied || anim_vbl_dst) {  /* one tile per VBlank: this one waits */
            anim_timer[i] = a->period - 1u;
            continue;
        }
        anim_timer[i] = 0u;
        copied = 1u;
        if (a->frames) {
            /* a separate tileset: its frames in order, round and round */
            if (++anim_frame[i] >= a->frame_count) anim_frame[i] = 0u;
            anim_copy(a->tile, a->frames + (uint16_t)anim_frame[i] * 64u);
        } else {
            anim_frame[i] ^= 1u;
            anim_copy(a->tile, cur_atlas->tiles +
                      (uint16_t)(anim_frame[i] ? a->frame_b : a->frame_a) * 64u);
        }
    }
}

uint8_t grid_tick(void)
{
    uint8_t moved = shake_tick();
    /* Scroll registers and animated tiles first, while still in VBlank. */
    move_bkg((uint8_t)(cam_x + shake_dx), (uint8_t)(cam_y + shake_dy));
    tick_anims();
    if (!camera_settled()) {
        cam_x = step_toward(cam_x, cam_tx);
        cam_y = step_toward(cam_y, cam_ty);
        stream_cells();   /* ready before next frame's move_bkg shows it */
        moved = 1u;
    }
    return moved;
}

uint8_t grid_distance(uint8_t ax, uint8_t ay, uint8_t bx, uint8_t by)
{
    uint8_t dx = (ax > bx) ? (ax - bx) : (bx - ax);
    uint8_t dy = (ay > by) ? (ay - by) : (by - ay);
    return dx + dy;
}

void grid_show_path(const AStarPos *path, uint8_t len)
{
    uint8_t i;
    for (i = 1u; i < len; i++) grid_highlight_cell(path[i].x, path[i].y);
}

void grid_clear_path(const AStarPos *path, uint8_t len)
{
    uint8_t i;
    for (i = 1u; i < len; i++) grid_restore_cell(path[i].x, path[i].y);
}

// ── A* walkability callback ───────────────────────────────────────────────
// Returns 1 if the tile at (x,y) can be entered: no solid terrain (from the
// map's atlas) and no unit standing there.
static const AStarPos *path_blockers;
static uint8_t         path_blocker_count;

static uint8_t path_walkable(uint8_t x, uint8_t y)
{
    uint8_t i;
    if (!grid_cell_walkable(x, y)) return 0u;
    for (i = 0u; i < path_blocker_count; i++)
        if (path_blockers[i].x == x && path_blockers[i].y == y) return 0u;
    return 1u;
}

uint8_t grid_compute_path(uint8_t sx, uint8_t sy, uint8_t tx, uint8_t ty,
                          const AStarPos *blockers, uint8_t n,
                          AStarPos *out)
{
    if (!grid_in_bounds((int8_t)sx, (int8_t)sy) ||
        !grid_in_bounds((int8_t)tx, (int8_t)ty)) return 0u;
    path_blockers      = blockers;
    path_blocker_count = n;
    /* A* never reaches an unwalkable goal and returns 0, which is exactly
       Godot's "target is solid → empty path". */
    return astar_find(sx, sy, tx, ty, path_walkable, out);
}

// ─────────────────────────────────────────────
// Cursor — replaces mouse position tracking:
//   var tile = local_to_map(get_global_mouse_position())
// On Game Boy there is no mouse — the d-pad moves the cursor instead
// ─────────────────────────────────────────────

void cursor_init(void)
{
    uint8_t b = CURSOR_OAM_BASE;
    set_sprite_data(CURSOR_TILE_BASE, 1u, cursor_corner);
    set_sprite_tile(b + 0u, CURSOR_TILE_BASE);
    set_sprite_tile(b + 1u, CURSOR_TILE_BASE);
    set_sprite_tile(b + 2u, CURSOR_TILE_BASE);
    set_sprite_tile(b + 3u, CURSOR_TILE_BASE);
    set_sprite_prop(b + 0u, S_PALETTE);                      /* TL */
    set_sprite_prop(b + 1u, S_PALETTE | S_FLIPX);            /* TR */
    set_sprite_prop(b + 2u, S_PALETTE | S_FLIPY);            /* BL */
    set_sprite_prop(b + 3u, S_PALETTE | S_FLIPX | S_FLIPY);  /* BR */
    OBP1_REG = 0x00;   /* every shade → white */
}

void cursor_draw(void)
{
    uint8_t x, y;
    uint8_t b = CURSOR_OAM_BASE;
    if (!grid_oam_pos(CELL_PX_X(cursor_x), CELL_PX_Y(cursor_y), &x, &y)) {
        cursor_hide();
        return;
    }
    move_sprite(b + 0u, x,      y);
    move_sprite(b + 1u, x + 8u, y);
    move_sprite(b + 2u, x,      y + 8u);
    move_sprite(b + 3u, x + 8u, y + 8u);
}

void cursor_hide(void)
{
    uint8_t i;
    for (i = 0u; i < 4u; i++) move_sprite(CURSOR_OAM_BASE + i, 0u, 0u);
}

// ─────────────────────────────────────────────
// cursor_handle_input()
// Moves the cursor with the d-pad, one cell at a time.
// Returns 1 if the cursor moved this frame, 0 otherwise.
// ─────────────────────────────────────────────

uint8_t cursor_handle_input(uint8_t keys)
{
    uint8_t moved = 0;

    if (input_timer == 0)
    {
        if ((keys & J_RIGHT) && cursor_x < map_w - 1u)
        {
            cursor_x++;
            moved = 1;
        }
        else if ((keys & J_LEFT) && cursor_x > 0)
        {
            cursor_x--;
            moved = 1;
        }
        else if ((keys & J_DOWN) && cursor_y < map_h - 1u)
        {
            cursor_y++;
            moved = 1;
        }
        else if ((keys & J_UP) && cursor_y > 0)
        {
            cursor_y--;
            moved = 1;
        }

        if (moved)
        {
            input_timer = INPUT_DELAY; // arm the repeat delay after a move
            camera_follow_cell(cursor_x, cursor_y);
        }
    }
    else
    {
        input_timer--; // count down delay, block movement until it hits 0
    }

    // Release detection: reset timer instantly when no direction is held,
    // so the first press of a new direction always feels immediate.
    if (!(keys & (J_RIGHT | J_LEFT | J_UP | J_DOWN)))
    {
        input_timer = 0;
    }

    return moved;
}
