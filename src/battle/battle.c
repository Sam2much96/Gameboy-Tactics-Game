#pragma bank 1   /* battle scene code lives in ROM bank 1 — see battle/battle.h */

#include <gb/gb.h>
#include <gbdk/font.h>
#include "battle.h"
#include "../sounds/Sounds.h"
#include "../sounds/sfx.h"
#include "../game_settings.h"
#include "../fade.h"
#include "../grid/grid.h"
#include "../UI/ui_text.h"
#include "../UI/battle_menu.h"
#include "../UI/dialogue.h"
#include "../characters/unit.h"
#include "../weapons/weapon_fx.h"
#include "../weapons/magic_fx.h"
#include "../weapons/chest.h"
#include "boss.h"
#include "../Art/defeated_screen.h"
#include "../Maps/maps.h"
#include "../UI/NarrationUI/narration.h"
#include "../Dialogue/dialog.h"

// ─────────────────────────────────────────────
// CONSTANTS — same names/values as battle_manager.gd
// ─────────────────────────────────────────────

typedef enum { PLAYER_TURN, BUSY, ENEMY_TURN, GAME_OVER } TurnState;

#define ATTACK_RANGE  1u
#define MAGIC_RANGE   2u
#define MAGIC_COST    3u
#define MAGIC_DAMAGE  8u

/* Max cells either side can move in one turn.  A longer path is truncated
   to its first N steps (a partial move toward the target) rather than the
   move being rejected outright. */
#define PLAYER_MOVE_RANGE 4u
#define ENEMY_MOVE_RANGE  4u

/* Start cells come from the map's atlas (MapAtlas.player_start /
   enemy_start, Maps/maps.h).  If the map has something solid there, the
   unit starts on the nearest open cell. */

/* Timings in VBLs (~60 per second) */
#define MOVE_DELAY          12u  // frames per cell stepped (~5 cells/sec)
#define ENEMY_TURN_DELAY    18u  // pause before the enemies act (0.3 s)
#define ATTACK_HOLD         18u  // player's attack pose (play_attack, 0.3 s)
#define DEFEAT_FLASH_COUNT  5u
#define DEFEAT_FLASH_TIME   5u   // VBLs per on/off half-flash (0.08 s)
#define BOSS_PAUSE          48u  // after a boss's stage change / attack (0.8 s)
#define PHASE_FLASH_COUNT   4u   // boss flickers on a stage change...
#define PHASE_FLASH_TIME    6u   // ...0.1 s off, 0.1 s on

/* Each kind of enemy a map can list (MAP_UNIT_* in Maps/maps.h): its stats
   and sprite art. */
typedef struct {
    const UnitStats *stats;
    uint8_t          tile_base;
} EnemyKind;

static const EnemyKind ENEMY_KINDS[] = {
    { &ENEMY_STATS, ENEMY_TILE_BASE },   /* MAP_UNIT_ENEMY  */
    { &ENEMY_STATS, BOSS_TILE_BASE  },   /* MAP_UNIT_BOSS_1 */
    { &BOSS2_STATS, BOSS2_TILE_BASE },   /* MAP_UNIT_BOSS_2 */
};

/* Who fights on a map that doesn't list its own enemies: main.tscn's Enemy
   and Enemy2, both on the map's enemy_start (the second gets un-stacked by
   find_free_cell(), as Godot does for a freshly duplicated node).  On the
   GB, that second one is the boss_1 character (same stats, other art). */
static const MapEnemy DEFAULT_ENEMIES[] = {
    { MAP_UNIT_ENEMY,  { 0u, 0u } },
    { MAP_UNIT_BOSS_1, { 0u, 0u } },
};

/* Enemy slots: 4 OAM slots each from ENEMY_OAM_BASE, up to MAGIC_OAM.  A map
   with fewer enemies leaves the rest empty (no HP, hidden). */
#define ENEMY_COUNT 2u

// ─────────────────────────────────────────────
// STATE
// ─────────────────────────────────────────────

static Unit      player;
static Unit      enemies[ENEMY_COUNT];
static TurnState state;
static uint8_t   battle_over;
static uint8_t   player_won;    // set by end_battle(): 1 = GAME WON, 0 = GAME OVER
static uint8_t   current_map = MAP_NONE;   // index into MAPS[]; the next one each round

static Unit         *boss;       // the stage boss on this map, or 0
static const char   *chest_msg;  // what the chest said during the player's walk
static BossPhaseInfo boss_phase;
static uint8_t       boss_anim_timer;

static AStarPos move_path[ASTAR_MAX_PATH];
static AStarPos blockers[ENEMY_COUNT + 1u];
static char     msg_buf[41];

static void end_battle(const char *message, Unit *defeated);
static void start_enemy_turn(void);

// ─────────────────────────────────────────────
// FRAME LOOP
// Godot runs these as coroutines (await tween/timer); here every waiting
// sequence calls battle_frame() itself, which keeps the menu animation,
// dialogue strip, sword swing and music running underneath it.
// ─────────────────────────────────────────────

static void world_show(void)
{
    uint8_t i;
    unit_place(&player);
    for (i = 0u; i < ENEMY_COUNT; i++) unit_place(&enemies[i]);
    chest_refresh();
    cursor_draw();
}

/* Re-place everything on the grid after the camera moved (units may be
   mid-step, so they keep their pixel positions). */
static void world_refresh(void)
{
    uint8_t i;
    unit_refresh(&player);
    for (i = 0u; i < ENEMY_COUNT; i++) unit_refresh(&enemies[i]);
    chest_refresh();
    cursor_draw();
    weapon_fx_refresh();
    magic_fx_refresh();
}

static void world_hide(void)
{
    uint8_t i;
    unit_hide_sprites(&player);
    for (i = 0u; i < ENEMY_COUNT; i++) unit_hide_sprites(&enemies[i]);
    cursor_hide();
    weapon_fx_hide();
    magic_fx_hide();
    chest_hide();
}

/* Godot's BossUnit._process(): the boss switches between its two sets of
   frames every phase's anim time, so it moves even while standing. */
static void boss_anim_tick(void)
{
    if (!boss || !boss->visible || menu_is_open()) return;
    if (++boss_anim_timer < boss_phase.anim_frames) return;
    boss_anim_timer = 0u;
    unit_set_frame_set(boss, boss->frame_set ^ 1u);
}

/* Game speed (settings screen, game_settings.h): each battle_frame() is one
   tick of battle time, and waits 10 / game_speed screen frames for it, kept
   even by an accumulator: 0.5x waits 2 frames a tick, 2.0x skips every other
   frame's wait.  Like Godot's Engine.time_scale it speeds up or slows down
   walking, attacks, announcements, narration and animations alike; the
   music is updated once per real frame, so it keeps its tempo. */
static uint8_t speed_acc;

static void battle_frame(void)
{
    speed_acc += 10u;
    while (speed_acc >= game_speed) {
        speed_acc -= game_speed;
        wait_vbl_done();
        music_update();
    }
    // Scroll the map; the panel hides the world, so leave it hidden then.
    if (grid_tick() && !menu_is_open()) world_refresh();
    // Restore player, enemies and cursor once the panel is gone.
    if (menu_tick() == MENU_EVT_CLOSED) world_show();
    dialogue_tick();
    weapon_fx_tick();
    magic_fx_tick();
    boss_anim_tick();
    /* Advance multi-frame animations (walk, attack) at their defined speeds. */
    player_anim_tick(&player_anim);
}

static void wait_frames(uint8_t n)
{
    while (n--) battle_frame();
}

/* Scroll to a cell (if it's near the screen edge) and wait until there. */
static void camera_show_cell(uint8_t gx, uint8_t gy)
{
    camera_follow_cell(gx, gy);
    while (!camera_settled()) battle_frame();
}

/* The panel covers the whole screen and sprites draw over the Window, so
   hide everything on the grid before it slides in.  Refreshes the stats
   as it opens, like Godot's _on_panel_opened(). */
static void open_menu(void)
{
    menu_set_stats(&player);
    if (menu_open()) world_hide();
}

/* Close the panel and wait until the battlefield is visible again. */
static void close_menu_and_wait(void)
{
    if (menu_close())
        while (menu_is_open()) battle_frame();
}

// ─────────────────────────────────────────────
// HELPERS — battle_manager.gd's Utils / Enemy inner classes
// ─────────────────────────────────────────────

static uint8_t melee_damage(const Unit *attacker, const Unit *target)
{
    // max(1, atk - def)
    return (attacker->atk > target->def) ? (uint8_t)(attacker->atk - target->def) : 1u;
}

static uint8_t all_enemies_defeated(void)
{
    uint8_t i;
    for (i = 0u; i < ENEMY_COUNT; i++)
        if (unit_is_alive(&enemies[i])) return 0u;
    return 1u;
}

/* Nearest living enemy by grid distance (ties broken by array order) —
   NULL only if every enemy is already dead. */
static Unit *nearest_enemy(uint8_t x, uint8_t y)
{
    Unit   *nearest = 0;
    uint8_t best = 0xFFu;
    uint8_t i, d;
    for (i = 0u; i < ENEMY_COUNT; i++) {
        if (!unit_is_alive(&enemies[i])) continue;
        d = grid_distance(x, y, enemies[i].gx, enemies[i].gy);
        if (d < best) { best = d; nearest = &enemies[i]; }
    }
    return nearest;
}

/* Of the 4 cells touching the target, pick the in-grid, non-solid one
   closest to `from` (ties in +x, -x, +y, -y order).  Like Godot's version
   it doesn't check who's standing there — a taken cell just yields no
   path.  Falls back to `from` if none qualify. */
static void adjacent_cell_near(uint8_t tx, uint8_t ty, uint8_t fx, uint8_t fy,
                               uint8_t *ox, uint8_t *oy)
{
    static const int8_t DX[4] = { 1, -1, 0,  0 };
    static const int8_t DY[4] = { 0,  0, 1, -1 };
    uint8_t best = 0xFFu;
    uint8_t i, d;
    int8_t  cx, cy;

    *ox = fx;
    *oy = fy;
    for (i = 0u; i < 4u; i++) {
        cx = (int8_t)tx + DX[i];
        cy = (int8_t)ty + DY[i];
        if (!grid_in_bounds(cx, cy)) continue;
        if (!grid_cell_walkable((uint8_t)cx, (uint8_t)cy)) continue;
        d = grid_distance((uint8_t)cx, (uint8_t)cy, fx, fy);
        if (d < best) { best = d; *ox = (uint8_t)cx; *oy = (uint8_t)cy; }
    }
}

/* Cells of every living enemy except `excluding`, written to out.
   Returns the count. */
static uint8_t living_enemy_cells(const Unit *excluding, AStarPos *out)
{
    uint8_t i, n = 0u;
    for (i = 0u; i < ENEMY_COUNT; i++) {
        if (!unit_is_alive(&enemies[i]) || &enemies[i] == excluding) continue;
        out[n].x = enemies[i].gx;
        out[n].y = enemies[i].gy;
        n++;
    }
    return n;
}

static uint8_t cell_taken(int8_t x, int8_t y, const AStarPos *occ, uint8_t n)
{
    uint8_t i;
    for (i = 0u; i < n; i++)
        if ((int8_t)occ[i].x == x && (int8_t)occ[i].y == y) return 1u;
    return 0u;
}

/* A cell a unit can be placed on: on the grid, not solid, not in occ. */
static uint8_t cell_free(int8_t x, int8_t y, const AStarPos *occ, uint8_t n)
{
    return grid_in_bounds(x, y) &&
           grid_cell_walkable((uint8_t)x, (uint8_t)y) &&
           !cell_taken(x, y, occ, n);
}

/* Square-ring search outward from `near` for the closest free cell — only
   needed at battle start, to move units off solid terrain and un-stack
   enemies sharing a spawn cell. */
static AStarPos find_free_cell(AStarPos near, const AStarPos *occ, uint8_t n)
{
    int8_t r, dx, dy, x, y, adx, ady;
    AStarPos c;
    if (cell_free((int8_t)near.x, (int8_t)near.y, occ, n)) return near;
    int8_t rmax = (int8_t)((map_w > map_h ? map_w : map_h) * 2u);
    for (r = 1; r < rmax; r++) {
        for (dx = -r; dx <= r; dx++) {
            for (dy = -r; dy <= r; dy++) {
                adx = dx < 0 ? -dx : dx;
                ady = dy < 0 ? -dy : dy;
                if ((adx > ady ? adx : ady) != r) continue;
                x = (int8_t)near.x + dx;
                y = (int8_t)near.y + dy;
                if (cell_free(x, y, occ, n)) {
                    c.x = (uint8_t)x;
                    c.y = (uint8_t)y;
                    return c;
                }
            }
        }
    }
    return near;
}

// ─────────────────────────────────────────────
// UNIT SEQUENCES — walk_path / play_attack / play_defeat
// ─────────────────────────────────────────────

/* Walk one cell at a time along path (path[0] = the unit's own cell),
   facing each step and sliding 16 px over MOVE_DELAY frames.  Restores
   each highlighted cell as it's stepped off, the last one on arrival. */
static void walk_path(Unit *u, const AStarPos *path, uint8_t len)
{
    uint8_t s, t;
    int16_t x0, y0, dx, dy;
    uint16_t wx, wy;

    camera_show_cell(u->gx, u->gy);
    unit_set_anim(u, ANIM_WALK);
    for (s = 1u; s < len; s++) {
        unit_set_facing(u, unit_dir_from_step(path[s - 1u].x, path[s - 1u].y,
                                              path[s].x, path[s].y));
        x0 = (int16_t)CELL_PX_X(path[s - 1u].x);
        y0 = (int16_t)CELL_PX_Y(path[s - 1u].y);
        dx = (int16_t)CELL_PX_X(path[s].x) - x0;
        dy = (int16_t)CELL_PX_Y(path[s].y) - y0;
        u->gx = path[s].x;
        u->gy = path[s].y;
        for (t = 1u; t <= MOVE_DELAY; t++) {
            // Signed divide: MOVE_DELAY is unsigned, and a negative dx/dy
            // (moving left/up) would otherwise be converted to a huge
            // unsigned value and throw the sprite off-screen.
            wx = (uint16_t)(x0 + dx * (int16_t)t / (int16_t)MOVE_DELAY);
            wy = (uint16_t)(y0 + dy * (int16_t)t / (int16_t)MOVE_DELAY);
            unit_move_pixels(u, wx, wy);
            camera_follow_px(wx, wy);   // the camera keeps the walker in view
            battle_frame();
        }
        // Clear the cell the unit just stepped off.
        if (s >= 2u) grid_restore_cell(path[s - 1u].x, path[s - 1u].y);
        // Walking onto or across the chest tries to open it (Godot's
        // _on_player_stepped); only the player opens it.
        if (u == &player) {
            const char *m = chest_step(u);
            if (m) chest_msg = m;
        }
    }
    grid_restore_cell(path[len - 1u].x, path[len - 1u].y);
    unit_set_anim(u, ANIM_IDLE);
}

static void play_attack(Unit *u)
{
    unit_set_anim(u, ANIM_ATTACK);
    wait_frames(ATTACK_HOLD);
    unit_set_anim(u, ANIM_IDLE);
}

/* Flicker a few times, then leave the unit hidden. */
static void play_defeat(Unit *u)
{
    uint8_t i;
    for (i = 0u; i < DEFEAT_FLASH_COUNT; i++) {
        unit_hide_sprites(u);
        wait_frames(DEFEAT_FLASH_TIME);
        unit_place(u);
        wait_frames(DEFEAT_FLASH_TIME);
    }
    u->visible = 0u;
    unit_place(u);
}

static void wait_for_swing(void)
{
    while (weapon_fx_playing()) battle_frame();
}

/* The magic burst on `target` (Godot's MagicFx.play_at).  The burst is an
   8x8 sprite and the GB draws the leftmost of two overlapping sprites on
   top, so the target would hide most of it: the target is hidden while it
   plays and the burst stands in its place. */
static void play_magic(Unit *target)
{
    unit_hide_sprites(target);
    magic_fx_play(target->wx, target->wy);
    while (magic_fx_playing()) battle_frame();
    unit_place(target);
}

// ─────────────────────────────────────────────
// PLAYER TURN — Godot's _on_confirm_pressed / _on_action_chosen
// ─────────────────────────────────────────────

/* A on a grid cell: path there (living enemies block), capped at
   PLAYER_MOVE_RANGE, walk it, then open the battle panel. */
static void on_confirm(void)
{
    uint8_t steps, truncated, n;
    uint8_t from_x, from_y;
    char *p;

    if (state != PLAYER_TURN || menu_is_open()) return;
    n = living_enemy_cells(0, blockers);
    steps = grid_compute_path(player.gx, player.gy, cursor_x, cursor_y,
                              blockers, n, move_path);
    if (steps < 2u) return;

    truncated = (uint8_t)(steps - 1u) > PLAYER_MOVE_RANGE;
    if (truncated) steps = PLAYER_MOVE_RANGE + 1u;

    state  = BUSY;
    from_x = move_path[0].x;
    from_y = move_path[0].y;
    grid_show_path(move_path, steps);   // highlight the full route on BKG
    chest_msg = 0;
    walk_path(&player, move_path, steps);

    if (chest_msg) {
        // The chest's line wins over the moves line, as in Godot.
        menu_set_stats(&player);
        announce(chest_msg);
    } else if (truncated) {
        p = ui_str_cat(msg_buf, "MOVED FROM ");
        p = ui_str_u8(p, from_x);  p = ui_str_cat(p, ",");
        p = ui_str_u8(p, from_y);  p = ui_str_cat(p, " TO ");
        p = ui_str_u8(p, player.gx); p = ui_str_cat(p, ",");
        ui_str_u8(p, player.gy);
        announce(msg_buf);
    }

    if (state == BUSY) state = PLAYER_TURN;
    // The move is the player's action-enabling step each turn — open the
    // panel right after it lands so MAGIC/ATTACK/END are one press away.
    open_menu();
}

/* ATTACK / MAGIC on the nearest living enemy.  A failed attempt (not
   enough MP, out of range) leaves the panel open to pick something else. */
static void try_player_attack(uint8_t is_magic)
{
    Unit   *target = nearest_enemy(player.gx, player.gy);
    uint8_t range  = is_magic ? MAGIC_RANGE : ATTACK_RANGE;
    uint8_t damage;
    char   *p;

    if (!target) return;
    if (is_magic && player.mp < MAGIC_COST) {
        announce("NOT ENOUGH MP");
        return;
    }
    if (grid_distance(player.gx, player.gy, target->gx, target->gy) > range) {
        announce("OUT OF RANGE");
        return;
    }

    state = BUSY;
    // Godot's panel only covers part of the view; the GB one covers the
    // whole screen, so let it slide away first and play the hit in view.
    close_menu_and_wait();

    unit_face_towards(&player, target->gx, target->gy);
    // ATTACK swings the sword; MAGIC plays the burst on the target.
    if (!is_magic) weapon_fx_play(player.wx, player.wy, player.facing);
    damage = is_magic ? MAGIC_DAMAGE : melee_damage(&player, target);
    if (is_magic) player.mp -= MAGIC_COST;
    unit_take_damage(target, damage);

    play_attack(&player);
    if (is_magic) play_magic(target);
    wait_for_swing();
    menu_set_stats(&player);

    p = ui_str_cat(msg_buf, is_magic ? "MAGIC" : "ATTACK");
    if (unit_is_alive(target)) {
        p = ui_str_cat(p, " HIT FOR ");
        p = ui_str_u8(p, damage);
        ui_str_cat(p, " DMG");
        announce(msg_buf);
    } else {
        ui_str_cat(p, " DEFEATED ENEMY");
        announce(msg_buf);
        // Flashed/hidden the moment this enemy dies, whether or not it was
        // the last one standing.
        play_defeat(target);
    }

    if (all_enemies_defeated()) {
        end_battle("GAME WON", 0);
        return;
    }
    start_enemy_turn();
}

static void on_action(uint8_t idx)
{
    if (state != PLAYER_TURN) return;
    announce(menu_label(idx));
    switch (idx) {
    case MENU_ATTACK: try_player_attack(0u); break;
    case MENU_MAGIC:  try_player_attack(1u); break;
    case MENU_END:
        close_menu_and_wait();
        start_enemy_turn();
        break;
    }
}

// ─────────────────────────────────────────────
// ENEMY TURN — battle_manager.gd's Enemy._start_enemy_turn()
// Each living enemy acts once, in array order: path toward the player if
// not adjacent (capped at ENEMY_MOVE_RANGE; other enemies and the player
// block), then attack if adjacent.
// ─────────────────────────────────────────────

/* Walk enemy `e` up to `range` cells toward a free cell next to the player
   (other enemies and the player block): Godot's _walk_toward_player(). */
static void walk_toward_player(Unit *e, uint8_t range)
{
    uint8_t n, steps, tx, ty;
    adjacent_cell_near(player.gx, player.gy, e->gx, e->gy, &tx, &ty);
    n = living_enemy_cells(e, blockers);
    blockers[n].x = player.gx;
    blockers[n].y = player.gy;
    n++;
    steps = grid_compute_path(e->gx, e->gy, tx, ty, blockers, n, move_path);
    if (steps > range + 1u) steps = range + 1u;
    if (steps > 1u) walk_path(e, move_path, steps);
}

/* The boss's turn: Godot's EnemyAI._boss_turn() and _boss_attack().  First
   it moves to the stage its HP has reached (announced, with a flicker:
   stronger stats, new attacks).  Then it uses the best attack of its stage
   that reaches the player; when none does, it walks toward the player and
   tries again from where it stops. */
static void boss_turn(Unit *e)
{
    BossAttackInfo a;
    uint8_t atk, i, damage, healed;
    int16_t d;
    char   *p;

    if (boss_update_phase(e->hp, e->max_hp)) {
        boss_phase_info(&boss_phase);
        e->atk = BOSS2_STATS.atk + boss_phase.atk_bonus;
        e->def = BOSS2_STATS.def + boss_phase.def_bonus;
        announce(boss_phase.title);
        for (i = 0u; i < PHASE_FLASH_COUNT; i++) {
            unit_hide_sprites(e);
            wait_frames(PHASE_FLASH_TIME);
            unit_place(e);
            wait_frames(PHASE_FLASH_TIME);
        }
        wait_frames(BOSS_PAUSE);
    }
    boss_tick_cooldowns();

    atk = boss_choose_attack(grid_distance(e->gx, e->gy, player.gx, player.gy));
    if (atk == BOSS_NO_ATTACK) {
        walk_toward_player(e, BOSS_MOVE_RANGE + boss_phase.move_bonus);
        atk = boss_choose_attack(grid_distance(e->gx, e->gy, player.gx, player.gy));
    }
    if (atk == BOSS_NO_ATTACK) return;

    boss_attack_info(atk, &a);
    unit_face_towards(e, player.gx, player.gy);
    if (!a.burst) weapon_fx_play(e->wx, e->wy, e->facing);

    // max(1, ATK + power - DEF), DEF ignored by a piercing attack
    d = (int16_t)e->atk + a.power - (a.pierce ? 0 : (int16_t)player.def);
    damage = (d < 1) ? 1u : (uint8_t)d;
    unit_take_damage(&player, damage);
    if (a.burst) play_magic(&player);
    else         wait_for_swing();

    healed = (uint8_t)((uint16_t)damage * a.drain_pct / 100u);
    e->hp = (e->hp + healed > e->max_hp) ? e->max_hp : (uint8_t)(e->hp + healed);
    boss_used_attack(atk);
    menu_set_stats(&player);

    p = ui_str_cat(msg_buf, a.title);
    p = ui_str_cat(p, " ");
    p = ui_str_u8(p, damage);
    p = ui_str_cat(p, " DMG");
    if (healed) {
        p = ui_str_cat(p, " +");
        p = ui_str_u8(p, healed);
        ui_str_cat(p, " HP");
    }
    announce(msg_buf);
    wait_frames(BOSS_PAUSE);
}

static void start_enemy_turn(void)
{
    uint8_t i;
    Unit   *e;

    state = ENEMY_TURN;
    wait_frames(ENEMY_TURN_DELAY);

    for (i = 0u; i < ENEMY_COUNT; i++) {
        e = &enemies[i];
        if (!unit_is_alive(e)) continue;
        if (!unit_is_alive(&player)) break;

        // Bring the acting enemy into view first.
        camera_show_cell(e->gx, e->gy);
        if (e == boss) {
            boss_turn(e);
            continue;
        }
        if (grid_distance(e->gx, e->gy, player.gx, player.gy) > 1u)
            walk_toward_player(e, ENEMY_MOVE_RANGE);
        if (grid_distance(e->gx, e->gy, player.gx, player.gy) <= 1u) {
            unit_face_towards(e, player.gx, player.gy);
            weapon_fx_play(e->wx, e->wy, e->facing);
            unit_take_damage(&player, melee_damage(e, &player));
            // Wait it out so each enemy's hit is seen (and the next
            // enemy's swing isn't swallowed by the one-at-a-time guard).
            wait_for_swing();
        }
    }

    if (!unit_is_alive(&player)) {
        end_battle("GAME OVER", &player);
        return;
    }
    // Back to the player: scroll to the cursor (where the player last moved).
    camera_follow_cell(cursor_x, cursor_y);
    state = PLAYER_TURN;
}

/* Tell `knot` of the story in the narration box (UI/NarrationUI/), with the
   battle paused until it has been read: Godot's _play_narration().  The
   map keeps animating and the music playing; input only advances the text.
   Sprites are drawn over the Window on the GB, so the units are hidden while
   the box is up, as Godot's box covers them. */
static void narrate(uint8_t knot)
{
    uint8_t keys, pressed, prev_keys, r;
    if (knot == DIALOG_NO_KNOT) return;
    while (dialogue_busy()) battle_frame();   // let an announcement finish
    dialogue_init();                          // the narration takes the Window
    HIDE_SPRITES;
    narration_start(knot);
    prev_keys = joypad();                     // a held A doesn't skip a line
    do {
        battle_frame();
        keys      = joypad();
        pressed   = keys & ~prev_keys;
        prev_keys = keys;
        r = narration_tick(pressed);
        if (r == NARRATION_TAG) narration_resume();   // no tags in battle knots
    } while (r != NARRATION_DONE);
    menu_init();                              // the Window back, hidden and blank
    dialogue_init();
    SHOW_SPRITES;
}

/* defeated: the player for GAME OVER (flashed here); NULL for GAME WON,
   since each enemy was already flashed the moment it died.  As in Godot,
   the story's game_over plays after the defeat flashes, and game_won after
   the last map is won; winning any other map goes straight on. */
static void end_battle(const char *message, Unit *defeated)
{
    state = GAME_OVER;
    if (defeated) {
        play_defeat(defeated);
        narrate(DIALOG_KNOT_GAME_OVER);
    } else if (current_map >= MAP_COUNT - 1u) {
        narrate(DIALOG_KNOT_GAME_WON);
    }
    announce(message);
    do battle_frame(); while (dialogue_busy());
    fadeout();
    sfx_set_ambient(0);      // the map's background sound ends with the round
    show_defeated_screen();  // end-of-game illustration, on GAME WON and GAME OVER
    player_won  = (defeated == 0);
    battle_over = 1u;
}

// ─────────────────────────────────────────────
// SETUP + INPUT LOOP
// ─────────────────────────────────────────────

static void load_scene(void)
{
    uint8_t  i, n;
    AStarPos occupied[ENEMY_COUNT + 1u];
    AStarPos c;
    const MapDef *map = &MAPS[current_map];
    const MapEnemy *roster;
    uint8_t count, kind, has_boss2;

    // BKG/Window tile data in 0x8800 mode, so the map tileset (BKG tiles
    // 128-255) and the sprites (sprite tiles 0-127) don't share VRAM — see
    // the layout in UI/ui_text.h.  run_battle() puts the title's mode back.
    LCDC_REG &= ~LCDCF_BG8000;

    // Font must be loaded FIRST — font_init resets the VRAM tile counter to 0.
    // font_min occupies VRAM tiles 0-36 (37 tiles: blank + digits + A-Z).
    font_init();
    font_load(font_min);
    ui_load_glyphs();

    // Dedicated UI border tiles: 8 tiles at UI_TILE_BASE.
    set_bkg_data(UI_TILE_BASE, 8, UI_Tiles);

    // The dungeon boss's art takes the place of Enemy and Boss_1 in VRAM.
    has_boss2 = 0u;
    if (map->atlas->enemies)
        for (i = 0u; i < map->atlas->enemy_count; i++)
            if (map->atlas->enemies[i].kind == MAP_UNIT_BOSS_2) has_boss2 = 1u;
    unit_load_tiles(has_boss2);
    weapon_fx_init();
    magic_fx_init();
    chest_init(map->atlas->chest);

    // The map's tileset at TILE_BASE and each cell's collision from its
    // atlas; drawn below, once the camera knows where the player is.
    grid_init(map);
    sfx_set_ambient(map->atlas->ambient);   /* e.g. the waterfall's water */

    menu_init();
    dialogue_init();

    // Units: the player first, then each enemy — un-stacking any enemy
    // whose spawn cell is off-grid or already taken.
    c.x = map->atlas->player_start.x;
    c.y = map->atlas->player_start.y;
    c = find_free_cell(c, occupied, 0u);
    unit_init(&player, FACTION_PLAYER, &PLAYER_STATS, PLAYER_TILE_BASE, 0u,
              c.x, c.y);
    occupied[0].x = player.gx;
    occupied[0].y = player.gy;
    n = 1u;
    // The map's own list of enemies, or the usual pair on its enemy_start.
    roster = map->atlas->enemies ? map->atlas->enemies : DEFAULT_ENEMIES;
    count  = map->atlas->enemies ? map->atlas->enemy_count : 2u;
    if (count > ENEMY_COUNT) count = ENEMY_COUNT;
    boss = 0;
    for (i = 0u; i < ENEMY_COUNT; i++) {
        kind = (i < count) ? roster[i].kind : MAP_UNIT_ENEMY;
        if (map->atlas->enemies && i < count) {
            c.x = roster[i].start.x;
            c.y = roster[i].start.y;
        } else {
            c.x = map->atlas->enemy_start.x;
            c.y = map->atlas->enemy_start.y;
        }
        c = find_free_cell(c, occupied, n);
        unit_init(&enemies[i], FACTION_ENEMY, ENEMY_KINDS[kind].stats,
                  ENEMY_KINDS[kind].tile_base,
                  ENEMY_OAM_BASE + i * 4u, c.x, c.y);
        if (i >= count) {               // an empty slot: no one there
            enemies[i].hp = 0u;
            enemies[i].visible = 0u;
            continue;
        }
        if (kind == MAP_UNIT_BOSS_2) {  // the stage boss (battle/boss.c)
            boss = &enemies[i];
            boss_init();
            boss_phase_info(&boss_phase);
            boss_anim_timer = 0u;
        }
        occupied[n++] = c;
    }

    // Camera on the player, then draw what it sees.
    camera_snap_to_cell(player.gx, player.gy);
    grid_draw();

    cursor_x = player.gx;
    cursor_y = player.gy;
    cursor_init();
    world_refresh();
    menu_set_stats(&player);

    SHOW_BKG;
    SHOW_SPRITES;
    DISPLAY_ON;
}

void run_battle(void) BANKED
{
    uint8_t keys, pressed, idx;
    uint8_t prev_keys;
    uint8_t title_lcdc = LCDC_REG;   // the title's tile-data mode, put back at the end

    /* One round per map, in Maps/order.txt's order.  Winning goes straight
       on to the next map; winning the last map, or losing any, returns to
       main(), which goes back to the title, and a new game starts again from
       the first map. */
    current_map = MAP_NONE;
    do
    {
        current_map = maps_next(current_map);

        /* Clear all 40 sprites left over from the last round's end screen;
           load_scene() places the ones this round uses. */
        for (idx = 0u; idx < 40u; idx++) move_sprite(idx, 0u, 0u);
        music_next();   /* a new scene: the next song in the playlist */
        load_scene();
        state       = PLAYER_TURN;
        battle_over = 0u;
        player_won  = 0u;
        fadein();
        narrate(maps_story_knot(current_map));   // this map's part of the story

        prev_keys = joypad();   // the title's / last round's A press may still be held
        while (!battle_over)
        {
            battle_frame();

            // ── Button edge detection (one joypad read per frame) ──
            keys      = joypad();
            pressed   = keys & ~prev_keys;
            prev_keys = keys;

            if (state != PLAYER_TURN) continue;

            if (pressed & J_SELECT)
            {
                // SELECT toggles the panel (ignored mid-animation).
                if (menu_is_ready())      menu_close();
                else if (!menu_is_open()) open_menu();
            }
            else if (menu_is_ready())
            {
                // ── UI menu navigation ──
                idx = menu_handle_input(pressed);
                if (idx != MENU_NONE) on_action(idx);
            }
            else if (!menu_is_open())
            {
                // ── Grid game input ──
                if (pressed & J_B) dialogue_toggle();
                // A button: find a path to the cursor and start walking.
                if (pressed & J_A) on_confirm();
                else if (cursor_handle_input(keys)) cursor_draw();
            }
        }
    } while (player_won && current_map < MAP_COUNT - 1u);

    // Leave the screen as the title expects it: its BKG tile-data mode, not
    // scrolled.
    LCDC_REG = (LCDC_REG & ~LCDCF_BG8000) | (title_lcdc & LCDCF_BG8000);
    move_bkg(0u, 0u);
}
