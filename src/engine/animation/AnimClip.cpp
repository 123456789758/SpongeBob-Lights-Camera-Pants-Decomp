// The file name is made up (the original's isn't known).
// Makes the shared, reference-counted wrapper round a RenderWare animation (released in
// AnimBlender.cpp). The names are made up.
#include "engine/animation/AnimClip.h"
#include "engine/memory/EngineHeap.h"
#include <new>

// In this file the vector's default constructor is known (and inlined)
inline Vector3::Vector3() {}

// 0x8001BDBC
// A new one for a_rtAnim, on the engine heap
AnimClip* CreateAnimClip(RtAnimAnimation* a_rtAnim) {
    AnimClip* clip = new (MemAlloc(sizeof(AnimClip), 0)) AnimClip;
    clip->m_rtAnim = a_rtAnim;
    return clip;
}
