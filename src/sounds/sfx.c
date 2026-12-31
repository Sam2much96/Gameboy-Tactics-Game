/* Noise-channel sound effects.  See sfx.h for the registers and how to
   change the sounds.  Lives in bank 0, so any bank can call it. */

#include <gb/gb.h>
#include <gb/hardware.h>
#include "sfx.h"
#include "../gbt_player.h"
#include "../game_settings.h"

NoiseSfx hit_sfx = {
    HIT_SFX_NR41, HIT_SFX_NR42, HIT_SFX_NR43, HIT_SFX_NR44,
    HIT_SFX_FRAMES, HIT_SFX_TAIL_FRAME, HIT_SFX_TAIL_NR43,
};

#define MUSIC_WITHOUT_CH4  (GBT_CHAN_1 | GBT_CHAN_2 | GBT_CHAN_3)
#define ALL_MUSIC_CHANNELS (GBT_CHAN_1 | GBT_CHAN_2 | GBT_CHAN_3 | GBT_CHAN_4)

static const NoiseSfx   *oneshot;     /* a hit, playing now, or 0 */
static uint8_t           one_elapsed;
static const AmbientSfx *ambient;     /* the map's background sound, or 0 */
static uint8_t           amb_elapsed; /* frames into its period; 0 = start */

/* Take channel 4 from the music and start `sfx` on it. */
static void trigger(const NoiseSfx *sfx)
{
    gbt_enable_channels(MUSIC_WITHOUT_CH4);

    if (!(NR52_REG & 0x80u)) {        /* sound is off: no song playing */
        NR52_REG = 0x80u;
        NR50_REG = 0x77u;
    }
    NR51_REG |= 0x88u;                /* channel 4 to both speakers */

    NR41_REG = sfx->nr41;
    NR42_REG = sfx->nr42;
    NR43_REG = sfx->nr43;
    NR44_REG = sfx->nr44;
}

/* Silence channel 4 and give it back to the music. */
static void release(void)
{
    NR42_REG = 0x00u;
    NR44_REG = 0x80u;
    gbt_enable_channels(ALL_MUSIC_CHANNELS);
}

void sfx_play_noise(const NoiseSfx *sfx)
{
    if (!sfx_enabled) return;
    trigger(sfx);
    oneshot     = sfx;
    one_elapsed = 0u;
}

void sfx_hit(void)
{
    sfx_play_noise(&hit_sfx);
}

void sfx_set_ambient(const AmbientSfx *a)
{
    if (a == ambient) return;
    ambient     = a;
    amb_elapsed = 0u;
    if (!a && !oneshot) release();
}

static void ambient_update(void)
{
    const NoiseSfx *s = &ambient->sound;

    if (!sfx_enabled) return;

    if (amb_elapsed == 0u) trigger(s);
    amb_elapsed++;
    if (amb_elapsed == s->tail_frame)
        NR43_REG = s->tail_nr43;          /* new pitch, no restart */
    if (amb_elapsed == s->frames && s->frames < ambient->period)
        release();                        /* the drums, until the next one */
    if (amb_elapsed >= ambient->period)
        amb_elapsed = 0u;                 /* start it again next frame */
}

void sfx_update(void)
{
    if (oneshot) {
        one_elapsed++;
        if (one_elapsed == oneshot->tail_frame)
            NR43_REG = oneshot->tail_nr43;
        if (one_elapsed < oneshot->frames) return;
        oneshot = 0;
        if (!ambient) { release(); return; }
        amb_elapsed = 0u;                 /* the ambient sound picks up */
    }
    if (ambient) ambient_update();
}

uint8_t sfx_busy(void)
{
    return oneshot != 0 || (ambient != 0 && sfx_enabled);
}

void sfx_reset(void)
{
    /* gbt_play() reset the sound and gave the song every channel: drop any
       hit, and start the ambient sound again on the next frame. */
    oneshot     = 0;
    amb_elapsed = 0u;
}
