#ifndef GAME_SRMANAGERSCRIPTCALLS_H
#define GAME_SRMANAGERSCRIPTCALLS_H

#include "game/system/CallScriptFunction.h"
#include "gmCallScript.h"
#include "gmVector3Lib.h"

// Surf Resc-Goo: Calling a function of an object's script with a position. The file name and the
// names in it are made up.

// 0x8021AA00
// With a position, as a script vector
inline void SR_CallScript(const GameObject* a_object, const char* a_name, const float* a_pos) {
    if (BeginScriptCall(a_object, a_name)) {
        gmCallScript::AddParamUser(gmVector3_Create(gmCallScript::Thread()->GetMachine(), a_pos));
        gmCallScript::End();
    }
}

#endif
