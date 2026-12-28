#ifndef GAME_SORTEDPASS_H
#define GAME_SORTEDPASS_H

// The file name is made up (the original's isn't known).
// The pass that draws atomics back to front (SortedPass.cpp). The names are made up.

// Not needed for the class itself: without its arrays declared first, the two Array::Reserve copies
// come out in the other order in SortedPass.o
#include "game/rendering/MaterialPass.h"

// An atomic queued in one of the slices
struct SortedNode {
    /* 0x00 */ RpAtomic* m_atomic;
    /* 0x04 */ SortedNode* m_next;
};

// A list of atomics for each slice of distance from the camera, and a bit for each list in use
class SortedPass : public RenderPass {
public:
    SortedPass(WorldRenderer* a_renderer, int a_type, int a_flags);
    virtual ~SortedPass();
    virtual int BeginFrame();
    virtual int Draw();
    virtual RpAtomic* AddAtomic(RpAtomic* a_atomic);

    /* 0x14 */ BlockPool m_nodePool;
    /* 0x28 */ Array<SortedNode*> m_slices;
    /* 0x38 */ Array<unsigned long> m_usedBits;
    /* 0x48 */ unsigned int m_sliceCount;
    /* 0x4C */ unsigned int m_atomicCount;
    /* 0x50 */ float m_farPlane; // of the camera
    /* 0x54 */ float m_invFarPlane;
    /* 0x58 */ unsigned int m_firstWord; // the range of words with bits set
    /* 0x5C */ unsigned int m_lastWord;
};

// The distance from the camera to the middle of an atomic's bounding sphere
float GetAtomicDistance(RpAtomic* a_atomic);

#endif
