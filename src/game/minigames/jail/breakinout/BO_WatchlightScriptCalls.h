#ifndef GAME_BO_WATCHLIGHTSCRIPTCALLS_H
#define GAME_BO_WATCHLIGHTSCRIPTCALLS_H

#include "game/system/CallScriptFunction.h"

// Breakin' Out: the watch light's script call with a player.
// The file name is made up (the original's isn't known). The names are made up.

// 0x80234C2C
// Passes a_player's script object
inline void BO_CallScriptWithPlayer(const GameObject* a_object, const char* a_name, GameObject* a_player) {
    if (BeginScriptCall(a_object, a_name)) {
        gmCallScript::AddParamUser(a_player->m_script->GetUserObject());
        gmCallScript::End();
    }
}

#endif
