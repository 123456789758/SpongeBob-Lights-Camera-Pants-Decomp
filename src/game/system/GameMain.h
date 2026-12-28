#ifndef GAME_GAMEMAIN_H
#define GAME_GAMEMAIN_H

// The file name is made up (the original's isn't known).
// Which state main runs next (GameMain.cpp). The names are made up; unknown things keep their
// address names.

// The level to run; runs a level next; runs another kind of state next
int GetCurrentLevel();
void SetNextLevel(int a_level);
void ResetAndSetBootMode(int a_state);

#endif
