#ifndef ENGINE_GAMELOOP_H
#define ENGINE_GAMELOOP_H

// The file name is made up (the original's isn't known).
// The game's top level: starting and shutting down its systems, a frame, and the screens.
// The names are made up; unknown things keep their address names.

#include "engine/input/Input.h"

class MoviePlayer;

extern Input* g_input;  // the pads
extern int g_activeScreen;     // the slot of the screen showing
// The movie player (FMVModule.h), and a second one that's never set
extern MoviePlayer* g_moviePlayer;
extern MoviePlayer* g_secondMoviePlayer;

// The game's screens, one per slot: module lists (SBGame.h)
class Screen;

// Start the game's systems (false on failure), shut them down, and run a frame
bool InitGame();
void ShutdownGame();
void UpdateGame(float a_dt);

// Shows the screen in a slot
void SetActiveScreen(int a_slot);
void SetScreen(int a_slot, Screen* a_screen);  // puts a screen in a slot
Screen* GetScreen(int a_slot);                 // the screen in a slot

#if SCRIPT_MESSAGES_ON_SCREEN
// Keeps a message of the scripts to show at the top of the screen
void AddScriptMessage(const char* a_text);
#endif
#if ON_SCREEN_DEBUG_TEXT
// Shows a line of text on the screen this frame
void AddDebugText(float a_x, float a_y, const char* a_text);
#endif

#endif
