#ifndef SOUNDS_SFX_H
#define SOUNDS_SFX_H

#include <gb/gb.h>

/* ── Sound effects on the noise channel (channel 4) ──────────────────────────
   A sound effect takes channel 4 from the music (GBT Player stops writing
   to it) for `frames` frames, then gives it back; the other three channels
   keep playing the song.

   The hit sound is played whenever a player or enemy takes damage
   (characters/unit.c, unit_take_damage()).  With sound effects switched
   off on the settings screen (game_settings.h), none of them play.

   ── Changing the hit sound ──
   Edit the HIT_SFX_* values below and rebuild.  To try values while the
   game runs, the same numbers are in WRAM in `hit_sfx`: look up _hit_sfx in
   my_game.noi (or my_game.map) for its address, then in mGBA open
   Tools > Memory viewer at that address and type new bytes, in this order:
   NR41, NR42, NR43, NR44, frames, tail_frame, tail_nr43.  The next hit uses
   them.  Tools > I/O viewer (Audio) shows the registers themselves, at
   FF20-FF23.

   ── The noise registers ──
   NR41 (FF20)  sound length: bits 5-0 = 64 - length, in 1/256 s; only used
                when NR44 bit 6 is set.
   NR42 (FF21)  volume envelope: bits 7-4 starting volume (0-15),
                bit 3 direction (0 = fade out, 1 = fade in),
                bits 2-0 step time (each volume step lasts n/64 s; 0 = hold).
   NR43 (FF22)  noise: bits 7-4 clock shift s, bit 3 width (0 = 15-bit, a hiss;
                1 = 7-bit, a buzzy metallic tone), bits 2-0 divider r.
                Frequency = 524288 / r / 2^(s+1) Hz (r = 0 counts as 0.5):
                a smaller s or r is higher and brighter, larger is lower.
   NR44 (FF23)  bit 7 = start the sound (always set it),
                bit 6 = stop after the NR41 length (0 = run until the
                envelope fades out). */

/* The hit sound: a sharp, bright crack that drops to a low thud. */
#define HIT_SFX_NR41        0x00u  /* length (unused: NR44 bit 6 is 0)      */
#define HIT_SFX_NR42        0xF1u  /* volume 15, fading out, 1/64 s a step  */
#define HIT_SFX_NR43        0x34u  /* s=3, 15-bit, r=4: about 8 kHz, bright */
#define HIT_SFX_NR44        0x80u  /* start; run until the envelope ends    */
#define HIT_SFX_FRAMES      16u    /* frames before the music gets ch 4 back */
#define HIT_SFX_TAIL_FRAME  3u     /* after this many frames, change NR43 to */
#define HIT_SFX_TAIL_NR43   0x67u  /* s=6, r=7: about 585 Hz, a low thud    */
                                   /* (TAIL_FRAME 0 = no change)            */

typedef struct {
    uint8_t nr41, nr42, nr43, nr44;
    uint8_t frames;      /* frames the effect keeps channel 4               */
    uint8_t tail_frame;  /* frame to write tail_nr43 on (0 = never)         */
    uint8_t tail_nr43;   /* a second NR43 value: the pitch the sound drops to */
} NoiseSfx;

/* In WRAM, so it can be inspected and changed in an emulator (see above). */
extern NoiseSfx hit_sfx;

/* ── Ambient sounds ──
   A map can have a background sound on the noise channel (its atlas's
   `ambient`, Maps/maps.h), e.g. the waterfall's rushing water
   (Maps/waterfall_tiles/waterfall_sfx.h).  It restarts `sound` every
   `period` frames and keeps channel 4 from the music for `sound.frames`
   frames each time: frames >= period gives a sound that never stops (the
   song's drums are silent on that map); a smaller `frames` lets the drums
   back in between.  A hit interrupts it and it picks up again afterwards. */
typedef struct {
    NoiseSfx sound;
    uint8_t  period;
} AmbientSfx;

/* Start an ambient sound, or stop it with 0. */
void sfx_set_ambient(const AmbientSfx *ambient);

/* Play a one-off noise sound effect / the hit sound. */
void sfx_play_noise(const NoiseSfx *sfx);
void sfx_hit(void);

/* Called by music_update() every frame and by music_next() (Sounds.c). */
void sfx_update(void);
void sfx_reset(void);

/* 1 while a sound effect has channel 4. */
uint8_t sfx_busy(void);

#endif /* SOUNDS_SFX_H */
