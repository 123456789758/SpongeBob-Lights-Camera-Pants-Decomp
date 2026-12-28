#ifndef GAME_MODELRENDER_H
#define GAME_MODELRENDER_H

// The file name is made up (the original's isn't known).
// The model part of objects (ModelRender.cpp; the class is in IRenderModel.h). The names are made
// up.

#include "engine/objects/parts/IRenderModel.h"

// Gives the model its own frame, a child of the object's, so that it can move by itself
void GiveOwnFrame(IRenderModel* a_part);

#endif
