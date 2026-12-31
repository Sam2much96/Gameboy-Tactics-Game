#ifndef GRID_GRID_H
#define GRID_GRID_H

#include <gb/gb.h>
#include "../pathfinding/astar.h"
#include "../Maps/maps.h"

/* ── Grid, camera, cursor & pathfinding ──────────────────────────────────────
   Godot equivalent: tile_map.gd (TacticsGrid) + battle_camera.gd.

   Cells are 16×16 px (2×2 BKG tiles) so a 16×16 unit fills exactly one cell
   and neighbours never overlap.  The screen shows 10×9 cells; the grid is
   the current map's size (map_w × map_h, 10×9 up to 32 a side, see
   Maps/maps.h).  A bigger map scrolls: the camera follows the cursor and
   whichever unit is acting, the BKG is moved with SCX/SCY, and cells are
   streamed into the 32×32-tile BKG map as they come into view.  The
   dialogue box and battle panel live on the Window, which doesn't scroll.

   Positions are in world pixels (cell * 16 from the map's top-left);
   grid_oam_x/y turn them into OAM coordinates for the current camera. */

#define SCREEN_CELLS_W 10u
#define SCREEN_CELLS_H 9u
#define SCREEN_PX_W    160u
#define SCREEN_PX_H    144u
#define CELL_PX        16u

/* World pixel position of a cell's top-left corner. */
#define CELL_PX_X(gx) ((uint16_t)(gx) * CELL_PX)
#define CELL_PX_Y(gy) ((uint16_t)(gy) * CELL_PX)

/* Current map size in cells (set by grid_init). */
extern uint8_t map_w, map_h;

/* Camera: world pixel at the screen's top-left. */
extern uint16_t cam_x, cam_y;

/* Cursor cell — shared by the d-pad and battle.c's A-button handling. */
extern uint8_t cursor_x;
extern uint8_t cursor_y;

/* Load a map: its tileset into BKG VRAM, each cell's collision from its
   atlas, the A* size.  Puts the camera at the top-left; then call
   camera_snap_to_cell() and grid_draw(). */
void grid_init(const MapDef *map);

/* Draw every cell the camera can see (the display should be off, or this
   tears).  Scrolling draws the rest as it comes into view. */
void grid_draw(void);

/* Once per frame, right after wait_vbl_done(): applies last frame's camera
   position to SCX/SCY, steps the camera toward its target, streams in the
   cells that scroll into view and flips animated tiles.  Returns 1 if the
   camera moved (sprites must be re-placed). */
uint8_t grid_tick(void);

/* Camera targets.  follow_* scroll the least needed to keep the 16x16 box
   at that position CAMERA_MARGIN px from the screen edges; snap jumps there
   at once.  camera_settled() is 1 once the camera has reached its target. */
void    camera_follow_px(uint16_t wx, uint16_t wy);
void    camera_follow_cell(uint8_t gx, uint8_t gy);
void    camera_snap_to_cell(uint8_t gx, uint8_t gy);
uint8_t camera_settled(void);

/* OAM x/y of a 16x16 object at world pixel (wx, wy); 0 = off screen (hide
   it).  OAM coordinates wrap, so a half-visible object at the left or top
   edge still draws its visible half. */
uint8_t grid_oam_pos(uint16_t wx, uint16_t wy, uint8_t *ox, uint8_t *oy);

/* Shake the view for a moment (Godot's CameraShake.shake()): every weapon or
   magic hit on a unit (characters/unit.c, unit_take_damage()). */
void grid_shake(void);

/* 1 if no solid terrain is in the cell (units aren't checked here). */
uint8_t grid_cell_walkable(uint8_t gx, uint8_t gy);

uint8_t grid_in_bounds(int8_t x, int8_t y);

/* Manhattan distance — Godot's Utils._distance(). */
uint8_t grid_distance(uint8_t ax, uint8_t ay, uint8_t bx, uint8_t by);

/* Restore one cell to its terrain tile / paint it with the path highlight. */
void grid_restore_cell(uint8_t gx, uint8_t gy);
void grid_highlight_cell(uint8_t gx, uint8_t gy);

/* Highlight / restore every step of a path except step 0 (the mover's cell). */
void grid_show_path(const AStarPos *path, uint8_t len);
void grid_clear_path(const AStarPos *path, uint8_t len);

/* 4-directional A* from (sx,sy) to (tx,ty) — Godot's compute_path_for().
   Cells in blockers[0..n) are treated as solid for this search only, so
   units can't path through each other.  A blocked target yields no path.
   Returns the step count written to out (>= 2 on success) or 0. */
uint8_t grid_compute_path(uint8_t sx, uint8_t sy, uint8_t tx, uint8_t ty,
                          const AStarPos *blockers, uint8_t n,
                          AStarPos *out);

/* 16×16 cursor box: 4 sprites at CURSOR_OAM_BASE built from one corner tile. */
void cursor_init(void);
void cursor_draw(void);
void cursor_hide(void);

/* D-pad cursor movement with INPUT_DELAY key repeat; the camera follows
   it.  Pass this frame's joypad() state; returns 1 if the cursor moved. */
uint8_t cursor_handle_input(uint8_t keys);

#endif /* GRID_GRID_H */
