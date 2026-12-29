#ifndef GAME_QUICKMENUSCROLLING_H
#define GAME_QUICKMENUSCROLLING_H

// The file name and the names are made up.
// QUICK_MENU_SCROLLING: how fast the menus move while a direction is held (in seconds).

// The main menus, pause menu and character select
const float MENU_REPEAT_DELAY = 0.2f;     // before the first repeat
const float MENU_REPEAT_INTERVAL = 0.1f;  // between the repeats

// The audition selector's time after a step without input, and its thumbnails' slide
const float SELECTOR_STEP_TIME = 0.05f;
const float SELECTOR_SLIDE_TIME = 0.1f;

// The art gallery's and action figures' time for a move (the camera isn't any faster)
const float BROWSER_MOVE_TIME = 0.2f;

// Counts how long a direction has been held: true when it repeats
static inline bool IsMenuRepeatDue(float& a_heldTime, float a_dt) {
    if ((a_heldTime += a_dt) >= MENU_REPEAT_DELAY) {
        a_heldTime = MENU_REPEAT_DELAY - MENU_REPEAT_INTERVAL;
        return true;
    }
    return false;
}

#endif
