#ifndef ENGINE_IRENDERPART_H
#define ENGINE_IRENDERPART_H

#include "engine/objects/GameObject.h"

// The file name is made up (the original's isn't known).
// IRender's script functions and its maker (IRenderPart.cpp). The names are made up; unknown
// things keep their address names.

class gmMachine;

// Makes an object's render part; a_draw is called before it's drawn
IRender* CreateIRender(GameObject* a_object, void (*a_draw)(IRender*));
void BindIRenderLib(gmMachine* a_machine, int a_type);

#endif
