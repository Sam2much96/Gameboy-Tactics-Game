#ifndef GAME_SETTINGS_H
#define GAME_SETTINGS_H

#include <gb/gb.h>

/* ── The player's settings ───────────────────────────────────────────────────
   Godot's game_settings.gd (GameSettings): music on/off, game speed, and
   (GB only) sound effects on/off, changed on the settings screen
   (UI/settings_screen.c).  They're kept in the cartridge's battery-backed
   RAM, like Godot's user://settings.cfg, so they survive switching off.

   Game speed is in tenths, 5-20 (0.5x-2.0x, steps of 0.1), and scales the
   battle (battle.c, battle_frame()) the way Godot's Engine.time_scale scales
   its timers and tweens; the music keeps its own tempo, as in Godot. */

#define MIN_GAME_SPEED      5u    /* 0.5x */
#define MAX_GAME_SPEED     20u    /* 2.0x */
#define DEFAULT_GAME_SPEED 10u    /* 1.0x */

extern uint8_t music_enabled;     /* 1 = on */
extern uint8_t sfx_enabled;       /* 1 = on */
extern uint8_t game_speed;        /* tenths: 10 = 1.0x */

/* Read them from cartridge RAM (defaults if nothing valid is saved), and
   apply them.  Once, at start-up. */
void settings_load(void);

void settings_set_music(uint8_t on);
void settings_set_sfx(uint8_t on);
void settings_set_game_speed(uint8_t tenths);   /* clamped to 5-20 */

#endif /* GAME_SETTINGS_H */
