/* Noise-channel sound effects.  See sfx.h for the registers and how to
   change the hit sound.  Lives in bank 0, so any bank can call it. */

#include <gb/gb.h>
#include <gb/hardware.h>
#include "sfx.h"
#include "../gbt_player.h"

NoiseSfx hit_sfx = {
    HIT_SFX_NR41, HIT_SFX_NR42, HIT_SFX_NR43, HIT_SFX_NR44,
    HIT_SFX_FRAMES, HIT_SFX_TAIL_FRAME, HIT_SFX_TAIL_NR43,
};

static const NoiseSfx *playing;   /* the effect on channel 4, or 0 */
static uint8_t elapsed;

#define ALL_MUSIC_CHANNELS (GBT_CHAN_1 | GBT_CHAN_2 | GBT_CHAN_3 | GBT_CHAN_4)

void sfx_play_noise(const NoiseSfx *sfx)
{
    /* Keep the music off channel 4 while the effect plays. */
    gbt_enable_channels(GBT_CHAN_1 | GBT_CHAN_2 | GBT_CHAN_3);

    if (!(NR52_REG & 0x80u)) {        /* sound is off: no song playing */
        NR52_REG = 0x80u;
        NR50_REG = 0x77u;
    }
    NR51_REG |= 0x88u;                /* channel 4 to both speakers */

    NR41_REG = sfx->nr41;
    NR42_REG = sfx->nr42;
    NR43_REG = sfx->nr43;
    NR44_REG = sfx->nr44;

    playing = sfx;
    elapsed = 0u;
}

void sfx_hit(void)
{
    sfx_play_noise(&hit_sfx);
}

void sfx_update(void)
{
    if (!playing) return;
    elapsed++;
    if (elapsed == playing->tail_frame)
        NR43_REG = playing->tail_nr43;   /* new pitch, no restart */
    if (elapsed >= playing->frames) {
        NR42_REG = 0x00u;                /* silence what's left of it  */
        NR44_REG = 0x80u;
        gbt_enable_channels(ALL_MUSIC_CHANNELS);
        playing = 0;
    }
}

void sfx_reset(void)
{
    playing = 0;   /* gbt_play() already gave the song every channel */
}
