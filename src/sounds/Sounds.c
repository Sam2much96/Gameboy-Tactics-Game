/* The game's music playlist.  See Sounds.h.

   Every .mod file in src/sounds is converted by the Makefile (mod2gbt) into
   <name>_gbt.c, whose song is called song_<name>_Data, in ROM bank 2.
   To add a song: put its .mod in src/sounds (made for GBT Player: channels
   1-2 pulse, 3 wave, 4 noise), then add a line for it to PLAYLIST[] below. */

#include <gb/gb.h>
#include "Sounds.h"
#include "sfx.h"
#include "../gbt_player.h"

#define SONG_BANK 2u   /* the bank the Makefile tells mod2gbt to use */

extern const unsigned char *song_video_demo_Data[];
extern const unsigned char *song_video_demo_2_Data[];
extern const unsigned char *song_video_demo_mode3_Data[];
extern const unsigned char *song_video_demo_4_Data[];

typedef struct {
    const unsigned char **data;
    uint8_t speed;     /* ticks per row until the song's own Fxx command */
} Song;

/* In the order they play. */
static const Song PLAYLIST[] = {
    { song_video_demo_Data,       7u },   /* video_demo.mod       */
    { song_video_demo_2_Data,     6u },   /* video_demo_2.mod     */
    { song_video_demo_mode3_Data, 7u },   /* video_demo_mode3.mod */
    { song_video_demo_4_Data,     8u },   /* video_demo_4.mod     */
};
#define PLAYLIST_LEN ((uint8_t)(sizeof(PLAYLIST) / sizeof(PLAYLIST[0])))

/* Set by GBT Player: 1 while a song plays, 0 once it has finished (with
   looping off, the player stops itself after the song's last pattern). */
extern uint8_t gbt_playing;

static uint8_t current_song = 0xFFu;   /* none yet */

void music_next(void) NONBANKED
{
    uint8_t bank = CURRENT_BANK;

    current_song = (current_song + 1u >= PLAYLIST_LEN) ? 0u
                                                       : current_song + 1u;
    gbt_play((void *)PLAYLIST[current_song].data, SONG_BANK,
             PLAYLIST[current_song].speed);
    gbt_loop(0u);          /* stop at the end, so the next song can start */
    sfx_reset();           /* gbt_play() reset the sound registers */
    SWITCH_ROM(bank);
}

void music_update(void) NONBANKED
{
    uint8_t bank = CURRENT_BANK;

    sfx_update();
    gbt_update();
    SWITCH_ROM(bank);
    if (!gbt_playing) music_next();
}
