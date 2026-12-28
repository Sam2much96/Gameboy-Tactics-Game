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

#endif /* SOUNDS_SOUNDS_H */
