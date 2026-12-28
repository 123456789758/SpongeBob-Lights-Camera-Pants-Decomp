#ifndef GAME_STARTPOSITION_H
#define GAME_STARTPOSITION_H

// The file name is made up (the original's isn't known).
// A player's start position. The names are made up.

#include "engine/scripts/ScriptValues.h"

// IThinkPlayer.cpp: "m_startPos"
extern const char* const g_startPosProperty;

// Asked of the player object's script (-1 if it has none)
static inline int GetStartPosition(const GameObject* a_player) {
    return GetScriptInt(a_player, g_startPosProperty, -1);
}

#endif
