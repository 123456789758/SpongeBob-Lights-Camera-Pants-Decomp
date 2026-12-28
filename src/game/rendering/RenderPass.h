#ifndef GAME_RENDERPASS_H
#define GAME_RENDERPASS_H

// The file name is made up (the original's isn't known).
// The base class of the world renderer's passes (RenderPass.cpp) and the RenderWare engine calls
// they use. The names are made up; unknown things keep their address names.

#include "engine/EngineTypes.h"
#include "engine/util/SharedString.h"
#include "engine/memory/EngineHeap.h"
#include "game/rendering/PluginData.h"

// An atomic's data; a macro, as GetAtomicData here gives other code
#define GetAtomicPluginData(atomic) ((AtomicData*)((char*)(atomic) + g_atomicDataOffset))

struct RpAtomic;
struct RpMaterial;
struct RpGeometry;
struct RwCamera;
class WorldRenderer;

// The parts of RenderWare's engine globals that are used
struct RenderWareEngine {
    /* 0x00 */ char unk0[0x18];  // part of RenderWare's struct, not used here
    /* 0x18 */ float m_screenZ; // z of the near plane on the screen
    /* 0x1C */ float m_farScreenZ; // and of the far plane
    /* 0x20 */ int (*m_setRenderState)(int state, void* value);
    /* 0x24 */ int (*unk24)(int state, void* value); // part of RenderWare's struct, not used here
    /* 0x28 */ void* unk28[2];                       // part of RenderWare's struct, not used here
    /* 0x30 */ int (*m_renderPrimitive)(int type, void* vertices, int count);
    /* 0x34 */ int (*m_renderIndexedPrimitive)(int type, void* vertices, int count, void* indices,
                                               int indexCount);
    /* 0x38 */ char unk38[0x134 - 0x38];  // part of RenderWare's struct, not used here
    /* 0x134 */ void* (*m_alloc)(unsigned int size, unsigned int hint); // the allocator
    /* 0x138 */ void (*m_free)(void* p);                               // and its free
};
extern "C" RenderWareEngine* RwEngineInstance;

// Sets a RenderWare render state. As the game uses them: 1 texture, 6 z test, 8 z write, 0xA source
// blend, 0xB destination blend, 0xC blending, 0xE fog, 0xF fog color, 0x14 cull mode, 0x1D alpha
// function, 0x1E alpha reference.
inline void SetRenderState(int a_state, int a_value) {
    RwEngineInstance->m_setRenderState(a_state, (void*)a_value);
}

// What a pass changes on a material for one atomic, and the old values to put back
struct MaterialChange {
    /* 0x00 */ RpAtomic* m_atomic;
    /* 0x04 */ unsigned char m_color[4];
    /* 0x08 */ int m_materialData;     // the material data word
    /* 0x0C */ float m_envCoefficient; // of the environment map
    /* 0x10 */ int m_isApplying;       // else putting the old values back
};

// A pass the renderer draws in
class RenderPass {
public:
    RenderPass(WorldRenderer* a_renderer, int a_type, int a_flags);
    virtual ~RenderPass();
    virtual void Reset(); // for a new world
    virtual int BeginFrame() = 0;
    virtual int Draw() = 0; // returns how much it drew
    virtual void BeginDraw();
    virtual void EndDraw();
#if AVOID_UB
    // The world renderer hands atomics to a pass without knowing its class
    virtual RpAtomic* AddAtomic(RpAtomic* a_atomic) { return 0; }
#endif

    // Sets the render states of a material's data (false if they are set already)
    bool SetMaterialStates(RpMaterial* a_material, RpAtomic* a_atomic);
    void ChangeMaterial(MaterialChange* a_change);

    /* 0x04 */ WorldRenderer* m_renderer;
    /* 0x08 */ int m_type;           // PASS_TYPE_...
    /* 0x0C */ unsigned int m_flags; // PASS_FLAG_...
    /* 0x10 */ String m_name;
};

#endif
