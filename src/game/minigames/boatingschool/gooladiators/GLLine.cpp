// Goo-ladiators: the hook's object (type 0x4A): makes the IThink_GL_Line think part and holds the
// beam that draws the line.
// The file name is made up (the original's isn't known). The names are made up.
#include "game/minigames/boatingschool/gooladiators/GLLine.h"
#include "game/minigames/boatingschool/gooladiators/IThink_GL_Line.h"
#include "engine/objects/GameObject.h"
#include "engine/camera/Camera.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/world/World.h"
#include "engine/world/Zone.h"
#include "game/effects/FxP2P.h"

// 0x8015053C
GLLine::GLLine(const GameObjectHandle& a_handle) : ScriptedObject(a_handle, 0) {
    m_beamIndex = 0;
}

// 0x8015058C
GLLine::~GLLine() {
}

// 0x801505F4
bool GLLine::Init(World* a_world, ObjectData* a_data) {
    ScriptedObject::Init(a_world, a_data);
    m_beamIndex = FindResourceIndex(static_cast<GLLineData*>(a_data)->m_beamName);
    m_think = CreateIThink_GL_Line(this, static_cast<GLLineData*>(a_data));
    if (m_render != 0) {
        m_render->m_preDraw = GL_DrawLineBeam;
    }
    return true;
}

// 0x80150668
void GLLine::OnLoaded() {
    m_beam = static_cast<FxP2P*>(GetResourceData(m_beamIndex));
    GameObject::OnLoaded();
}
