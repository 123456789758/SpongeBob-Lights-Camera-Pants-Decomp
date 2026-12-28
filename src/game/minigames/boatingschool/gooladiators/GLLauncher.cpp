// Goo-ladiators: the goo launcher's object (type 0x4B), which makes the IThink_GL_Launcher think
// part.
// The file name is made up (the original's isn't known). The names are made up.
#include "game/minigames/boatingschool/gooladiators/GLLauncher.h"
#include "game/minigames/boatingschool/gooladiators/IThink_GL_Launcher.h"
#include "game/minigames/boatingschool/gooladiators/IThink_GL_Stream.h"
#include "game/minigames/boatingschool/gooladiators/GLStream.h"
#include "game/minigames/boatingschool/gooladiators/GL_Util.h"
#include "engine/input/Gamepad.h"
#include "engine/world/World.h"
#include "engine/objects/parts/IRenderPart.h"
#include "engine/world/Zone.h"
#include "game/system/GameObjectType.h"
#include <string.h>

extern "C" {
int stricmp(const char* first, const char* second);
}

// 0x8015CA78
GLLauncher::GLLauncher(const GameObjectHandle& a_handle) : ScriptedObject(a_handle, 0) {
    m_streamName = 0;
    m_stream.m_value = 0;
}

// 0x8015CAD0
GLLauncher::~GLLauncher() {
}

// 0x8015CB38
bool GLLauncher::Init(World* a_world, ObjectData* a_data) {
    GLLauncherData* data = static_cast<GLLauncherData*>(a_data);
    ScriptedObject::Init(a_world, a_data);
    m_streamName = data->m_streamName;
    m_think = CreateIThink_GL_Launcher(this, data);
    return true;
}

// 0x8015CB8C
bool GLLauncher::Unload() {
    return GameObject::Unload();
}

// 0x8015CBAC
void GLLauncher::OnLoaded() {
    for (IHierarchy* child = GetOrCreateHierarchy()->GetFirstChild(); child != 0; child = child->GetNextSibling()) {
        GameObject* object = child->GetOwner();
        if (object != 0 && object->m_render != 0 && object->GetType() == GOT_GL_STREAM) {
            GLStream* stream = static_cast<GLStream*>(child->GetOwner());
            if (stricmp(stream->m_streamName, m_streamName) == 0) {
                m_stream = stream->GetHandle();
            }
            stream->m_render->Enable(false);
        }
    }
    IThink_GL_Launcher* launcher = static_cast<IThink_GL_Launcher*>(m_think);
    if (launcher != 0) {
        launcher->SetForce(true, launcher->m_force);
    }
    GameObject::OnLoaded();
}

// 0x8015CCA0
void GLLauncher::SetRider(const GameObjectHandle& a_rider) const {
    GameObject* stream = GL_GetObject(m_stream);
    if (stream != 0 && GL_GetStreamPart(stream) != 0) {
        GL_GetStreamPart(stream)->SetRider(a_rider);
    }
}

// 0x8015CD48
unsigned int GLLauncher::GetType() {
    return GOT_GL_LAUNCHER;
}
