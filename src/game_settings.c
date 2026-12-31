/* The player's settings; see game_settings.h.  In bank 0. */

#include <gb/gb.h>
#include "game_settings.h"
#include "sounds/Sounds.h"

uint8_t music_enabled = 1u;
uint8_t sfx_enabled   = 1u;
uint8_t game_speed    = DEFAULT_GAME_SPEED;

/* What's kept in cartridge RAM (0xA000): a signature, so a blank or
   foreign save is ignored, then the values and a checksum. */
#define SAVE_ADDR ((uint8_t *)0xA000)
static const uint8_t SIGNATURE[4] = { 'G', 'B', 'T', 'S' };
#define SAVE_SIZE 8u   /* signature, music, sfx, speed, checksum */

static uint8_t checksum(const uint8_t *b)
{
    return (uint8_t)(0x5Au ^ b[4] ^ (uint8_t)(b[5] << 1) ^ (uint8_t)(b[6] << 2));
}

static void save(void)
{
    uint8_t b[SAVE_SIZE], i;
    for (i = 0u; i < 4u; i++) b[i] = SIGNATURE[i];
    b[4] = music_enabled;
    b[5] = sfx_enabled;
    b[6] = game_speed;
    b[7] = checksum(b);
    ENABLE_RAM;
    for (i = 0u; i < SAVE_SIZE; i++) SAVE_ADDR[i] = b[i];
    DISABLE_RAM;
}

void settings_load(void)
{
    uint8_t b[SAVE_SIZE], i, ok = 1u;
    ENABLE_RAM;
    for (i = 0u; i < SAVE_SIZE; i++) b[i] = SAVE_ADDR[i];
    DISABLE_RAM;
    for (i = 0u; i < 4u; i++) if (b[i] != SIGNATURE[i]) ok = 0u;
    if (ok && b[7] == checksum(b) && b[4] <= 1u && b[5] <= 1u &&
        b[6] >= MIN_GAME_SPEED && b[6] <= MAX_GAME_SPEED) {
        music_enabled = b[4];
        sfx_enabled   = b[5];
        game_speed    = b[6];
    }
    music_set_enabled(music_enabled);
}

void settings_set_music(uint8_t on)
{
    music_enabled = on ? 1u : 0u;
    music_set_enabled(music_enabled);
    save();
}

void settings_set_sfx(uint8_t on)
{
    sfx_enabled = on ? 1u : 0u;
    save();
}

void settings_set_game_speed(uint8_t tenths)
{
    if (tenths < MIN_GAME_SPEED) tenths = MIN_GAME_SPEED;
    if (tenths > MAX_GAME_SPEED) tenths = MAX_GAME_SPEED;
    game_speed = tenths;
    save();
}
