#ifndef GAME_MATERIALPASS_H
#define GAME_MATERIALPASS_H

// The file name is made up (the original's isn't known).
// The pass that draws atomics grouped by material (MaterialPass.cpp), and the sky's pass, which is
// one too (some of it is in PrimitivePasses.cpp). The names are made up.

#include "game/rendering/RenderPass.h"

// An atomic queued in a list
struct PassNode {
    /* 0x00 */ RpAtomic* m_atomic;
    /* 0x04 */ PassNode* m_next;
};

// A list of atomics for each material, and a bit for each list in use
class MaterialPass : public RenderPass {
public:
    MaterialPass(WorldRenderer* a_renderer, int a_type, int a_flags);
    virtual ~MaterialPass();
    virtual void Reset();
    virtual int BeginFrame();
    virtual int Draw();
    virtual RpAtomic* AddAtomic(RpAtomic* a_atomic);

    /* 0x14 */ unsigned int m_atomicCount;
    /* 0x18 */ BlockPool m_nodePool;
    /* 0x2C */ Array<PassNode*> m_lists; // by MaterialEntry::m_index
    /* 0x3C */ Array<unsigned long> m_usedBits;
    /* 0x4C */ unsigned int m_firstWord; // the range of words with bits set
    /* 0x50 */ unsigned int m_lastWord;
};

// Draws the atomics round the camera, without writing z
class SkyPass : public MaterialPass {
public:
    SkyPass(WorldRenderer* a_renderer, int a_type, int a_flags);
    virtual ~SkyPass();
    virtual int Draw();
};

#endif
