#ifndef ENGINE_RENDERHELPERS_H
#define ENGINE_RENDERHELPERS_H

// The file name is made up (the original's isn't known).
// Inline helpers shared by the render parts. The names are made up.

#include "engine/objects/GameObject.h"
#include "engine/objects/IRender.h"

// The engine's vector and RenderWare's are laid out the same
static inline Vector3* ToVector(RwV3d* a_vector) {
    return reinterpret_cast<Vector3*>(a_vector);
}

static inline IRender* GetRenderPart(GameObject* a_object) {
    return a_object->m_render;
}

#endif
