#ifndef GAME_WORLDRENDERER_H
#define GAME_WORLDRENDERER_H

// The file name is made up (the original's isn't known).
// The world renderer: the passes atomics are queued in, the materials, lights and view frustum
// (WorldRenderer.cpp). The names are made up; unknown things keep their address names.

#include "engine/EngineTypes.h"
#include "engine/math/Frustum.h"
#include "game/rendering/LightManager.h"
#include "game/rendering/MaterialManager.h"

struct RpWorld;
struct RpAtomic;
struct RpClump;
struct RwCamera;
class RenderPass;

// Pass types (AddPass)
enum {
    PASS_TYPE_MATERIAL = 0x10, // atomics grouped by material
    PASS_TYPE_SORTED = 0x11,   // atomics back to front
    PASS_TYPE_SKY = 0x30,
    PASS_TYPE_DECAL = 0x90, // a material pass too
    PASS_TYPE_WORLD_PRIMITIVES = 0x1000,
    PASS_TYPE_SCREEN_PRIMITIVES = 0x2000
};
// Pass flags (RenderPass::m_flags)
enum {
    PASS_FLAG_UNK1 = 1,       // set on every pass, never read
    PASS_FLAG_UNK4 = 4,       // set on SkyBox, Diffuse0 and DiffuseX, never read
    PASS_FLAG_UNK8 = 8,       // set on Diffuse0, never read
    PASS_FLAG_NUDGED = 0x10  // drawn with the depth nudged forward
};

class WorldRenderer {
public:
    WorldRenderer() {
        m_world = 0;
        m_camera = 0;
        m_useFrustum = 0;
        m_isFogOn = 0;
        m_frameStamp = 0;
        m_lightSetLock = 0;
    }
    ~WorldRenderer();

    bool ResetPasses(); // lets go of the materials and resets the passes
    // Gives a clump's atomics the render callback and their materials entries
    bool AddClump(RpClump* a_clump, int a_unused);
    RenderPass* AddPass(int a_type, int a_flags);
    // Starts queuing a frame seen by a camera; a_stamp says which frame it is
    bool BeginFrame(RwCamera* a_camera, int a_stamp);
    bool EndFrame(); // draws the passes
    MaterialManager* GetMaterials() { return &m_materials; }
    // Covers the screen with an RGBA color (0 to 1 each)
    void FillScreen(const float* a_color);
    // Draws black bars above and below a 16:9 picture
    void DrawBars(float a_aspect);

    /* 0x00 */ Array<RenderPass*> m_passes;  // the passes, in drawing order
    /* 0x10 */ MaterialManager m_materials;    // the materials
    /* 0x4C */ RpWorld* m_world;           // the RenderWare world
    /* 0x50 */ RwCamera* m_camera;          // the camera drawn with
    /* 0x54 */ Frustum m_frustum;            // used if m_useFrustum (a portal's view)
    /* 0xF0 */ int m_useFrustum;                // cull by m_frustum, not the camera
    /* 0xF4 */ unsigned int m_frameStamp; // -1 lets an atomic be queued more than once
    /* 0xF8 */ int m_isFogOn;
    /* 0xFC */ float m_fogDistance;
    /* 0x100 */ unsigned int m_fogColor;
    /* 0x104 */ unsigned int m_currentFogColor;
    /* 0x108 */ LightManager m_lights;          // the lights
    /* 0xD04 */ Array<LightSet> m_lightSets;   // stack of light sets; the top lights atomics
    /* 0xD14 */ int m_lightSetLock;                      // while not 0, nothing is pushed or popped
};

// Makes the renderer and its passes (NULL if there already is one)
WorldRenderer* CreateWorldRenderer();
bool DestroyWorldRenderer();                // destroys it
WorldRenderer* GetWorldRenderer();    // the renderer

extern "C" {
// The render callback given to every atomic
RpAtomic* RenderAtomicInPass(RpAtomic* a_atomic);
RpAtomic* SetUpAtomic(RpAtomic* a_atomic, void* a_data);
}

#endif
