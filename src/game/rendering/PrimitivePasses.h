#ifndef GAME_PRIMITIVEPASSES_H
#define GAME_PRIMITIVEPASSES_H

// The file name is made up (the original's isn't known).
// The passes that draw queued immediate-mode primitives (PrimitivePasses.cpp), and the base of the
// game's screen (game/system/LevelScreenBase.cpp; the front end's screen built on it is in
// FrontEndScreen.cpp). The names are made up.

#include "engine/world/LevelModule.h"
#include "engine/files/ResourceSystem.h"
#include "engine/text/TextRenderer.h"
#include "game/rendering/MaterialPass.h"
#include "game/rendering/SortedPass.h"
#include "game/system/SBGame.h"

class SBFSMDisplayModule;

// A render state to set after so many primitives
struct QueuedState3D {
    /* 0x00 */ int m_primitiveCount;
    /* 0x04 */ int m_state;
    /* 0x08 */ int m_value;
};
struct QueuedState2D {
    /* 0x00 */ int m_primitiveCount;
    /* 0x04 */ int m_state;
    /* 0x08 */ int m_value;
};

// A queued primitive
struct Primitive3D {
    /* 0x00 */ int m_type;
    /* 0x04 */ int m_vertexCount;
    /* 0x08 */ unsigned int m_indexCount;
    // RenderWare's flags for transforming the vertices: the game adds 1 for textured ones and 2
    // for all opaque ones (FxP2P), and gives 8 and 0x10 with all its world primitives
    /* 0x0C */ int m_transformFlags;
};
struct Primitive2D {
    /* 0x00 */ int m_type;
    /* 0x04 */ int m_vertexCount;
    /* 0x08 */ unsigned int m_indexCount;
};

// Draws primitives queued in world space
class WorldPrimitivePass : public RenderPass {
public:
    WorldPrimitivePass(WorldRenderer* a_renderer, int a_type, int a_flags);
    virtual ~WorldPrimitivePass();
    virtual int BeginFrame();
    virtual int Draw();
    virtual void BeginDraw();

    // Queues a render state change
    void QueueRenderState(int a_state, int a_value);
    // Queues a primitive and returns its vertices to fill in (a_transformFlags: see Primitive3D)
    TextVertex3D* AddPrimitive(int a_type, int a_vertexCount, int a_transformFlags);
    TextVertex3D* AddIndexedPrimitive(int a_type, int a_vertexCount, int a_indexCount,
                                      int a_transformFlags, unsigned short** a_indices);
    // Shrinks the last primitive to the counts used (removing it if one is 0)
    void TrimPrimitive(unsigned int a_vertexCount, unsigned int a_indexCount);

    /* 0x14 */ int m_primitiveCount; // added since BeginFrame
    /* 0x18 */ Array<QueuedState3D> m_states;
    /* 0x28 */ Array<TextVertex3D> m_vertices;
    /* 0x38 */ Array<unsigned short> m_indices;
    /* 0x48 */ Array<Primitive3D> m_primitives;
};

// Draws primitives queued in screen space
class ScreenPrimitivePass : public RenderPass {
public:
    ScreenPrimitivePass(WorldRenderer* a_renderer, int a_type, int a_flags);
    virtual ~ScreenPrimitivePass();
    virtual int BeginFrame();
    virtual int Draw();
    virtual void BeginDraw();

    void QueueRenderState(int a_state, int a_value);
    TextVertex2D* AddPrimitive(int a_type, int a_vertexCount);

    /* 0x14 */ int m_primitiveCount;
    /* 0x18 */ Array<QueuedState2D> m_states;
    /* 0x28 */ Array<TextVertex2D> m_vertices;
    /* 0x38 */ Array<unsigned short> m_indices;
    /* 0x48 */ Array<Primitive2D> m_primitives;
};

// Enables or disables a module's updates, or its drawing
inline void SetModuleUpdateEnabled(Module* a_module, bool a_isOn) {
    a_module->m_updateEnabled = a_isOn;
    a_module->OnSetUpdateEnabled(a_isOn);
}
inline void SetModuleDrawEnabled(Module* a_module, bool a_isOn) {
    a_module->m_drawEnabled = a_isOn;
    a_module->OnSetDrawEnabled(a_isOn);
}

// The base of the game's screen. Its state: 0 nothing, 1 loading, 2 menus, 3 playing, 5 and up
// paused or over
class LevelScreenBase : public Screen {
public:
    LevelScreenBase();
    virtual ~LevelScreenBase();
    virtual void CreateModules();
    virtual bool Start();
    virtual bool Update(float a_dt);
    virtual bool Stop();
    virtual bool LoadLevel(const char* a_name, int a_index);
    virtual void UnloadLevel();
    virtual bool SetState(int a_state) = 0;

    void StopLevelModule();
    bool CanSetState(int a_state); // whether it can go to a state from its current one
    void DisableModules();           // stops every module updating and drawing
    void StopRumble();               // stops the first pad's rumble

    /* 0x10 */ LevelModule* m_levelModule;
    /* 0x14 */ SBFSMDisplayModule* m_displayModule;
    /* 0x18 */ char unk18[0x20 - 0x18];  // never used
    /* 0x20 */ int m_state;
    /* 0x24 */ int m_sceneIndex;
};

#endif
