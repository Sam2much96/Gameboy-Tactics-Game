#ifndef SOUNDS_SOUNDS_H
#define SOUNDS_SOUNDS_H

#include <gb/gb.h>

/* ── Music: the playlist ─────────────────────────────────────────────────────
   The songs are the .mod files in src/sounds, listed in PLAYLIST[] in
   Sounds.c in the order they play.  The game moves to the next song:
     - when a scene changes (the title screen, each battle round, the end
       screen): the scene calls music_next();
     - when a song finishes: music_update() starts the next one.
   After the last song it goes back to the first. */

/* Start the next song in the playlist (the first one on the first call). */
void music_next(void) NONBANKED;

/* Call once a frame, from any bank: plays the song, starts the next one when
   it finishes, and hands the noise channel back to the music after a sound
   effect (sfx.h).  gbt_update() can return with another ROM bank mapped, so
   this puts back the bank that was current. */
void music_update(void) NONBANKED;

/* Music on or off (the settings screen; game_settings.c).  Off, the song
   stands still and channels 1-3 are silenced at once; scene changes still
   move on through the playlist.  The noise channel's sound effects follow
   their own switch (sfx_enabled). */
void music_set_enabled(uint8_t on) NONBANKED;

/* ── The narration text sound ────────────────────────────────────────────────
   A short tick on the noise channel as letters type out in the narration
   box (UI/NarrationUI/narration.c), every TEXT_SFX_EVERY letters.  The registers are
   explained in sfx.h.  Change the TEXT_SFX_* values below and rebuild, or
   while the game runs, change `text_sfx` in WRAM (_text_sfx in
   my_game.noi; bytes NR41, NR42, NR43, NR44, frames, tail_frame,
   tail_nr43). */
#define TEXT_SFX_NR41        0x00u  /* length (unused: NR44 bit 6 is 0)      */
#define TEXT_SFX_NR42        0x71u  /* volume 7, fading out, 1/64 s a step   */
#define TEXT_SFX_NR43        0x5Au  /* s=5, 7-bit (a tone), r=2: ~4 kHz tick */
#define TEXT_SFX_NR44        0x80u  /* start; run until the envelope ends    */
#define TEXT_SFX_FRAMES      3u     /* frames before the music gets ch 4 back */
#define TEXT_SFX_TAIL_FRAME  0u     /* no second pitch                       */
#define TEXT_SFX_TAIL_NR43   0x00u
#define TEXT_SFX_EVERY       3u     /* tick on every 3rd letter              */

/* Called by the narration box each time letters appear. */
void sound_text_blip(void);

#endif /* SOUNDS_SOUNDS_H */
