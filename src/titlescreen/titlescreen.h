#ifndef TITLESCREEN_H
#define TITLESCREEN_H

#include <gb/gb.h>

typedef enum {
    TITLE_START       = 0,
    TITLE_CONTINUE    = 1,
    TITLE_MULTIPLAYER = 2,
    TITLE_SETTINGS    = 3     /* the settings screen (UI/settings_screen.c) */
} TitleResult;

/* Display the title screen with a navigable 4-option menu.
   Returns TITLE_START, TITLE_CONTINUE or TITLE_SETTINGS when A is pressed on
   those options.
   TITLE_MULTIPLAYER plays the selection animation but stays on the menu.
   Caller should call fadeout() after this returns.
   In ROM bank 2 with its art (BANKED, so main() in bank 0 can call it). */
TitleResult run_titlescreen(void) BANKED;

#endif /* TITLESCREEN_H */
