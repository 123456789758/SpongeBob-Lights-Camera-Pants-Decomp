// Goo-ladiators: the goo launcher's think part.
// The file name is made up (the original's isn't known). The names are made up.
#include "game/minigames/boatingschool/gooladiators/IThink_GL_Launcher.h"
#include "game/minigames/boatingschool/gooladiators/IThink_GL_Stream.h"
#include "game/minigames/boatingschool/gooladiators/GLLauncher.h"
#include "game/minigames/boatingschool/gooladiators/GLStream.h"
#include "engine/memory/EngineHeap.h"
#include "engine/objects/parts/IRenderPart.h"
#include <new>
#include "gmMachine.h"

// 0x8015C524
IThink_GL_Launcher::~IThink_GL_Launcher() {
}

// 0x8015C58C
IThink_GL_Launcher* CreateIThink_GL_Launcher(GameObject* a_object, GLLauncherData* a_data) {
    IThink_GL_Launcher* launcher = new (MemAlloc(sizeof(IThink_GL_Launcher), 0)) IThink_GL_Launcher;
    launcher->SetOwner(a_object);
    launcher->unk2C = a_data->unk7C;
    launcher->unk30 = a_data->unk80;
    BindGLLauncherLib(g_scriptMachine);
    return launcher;
}

// 0x8015C660
void IThink_GL_Launcher::Release() {
    this->~IThink_GL_Launcher();
    MemFree(this);
}

// 0x8015C6A4
void IThink_GL_Launcher::Update(float a_dt) {
}

// 0x8015C6A8
bool IThink_GL_Launcher::Activate() {
    Reset();
    return true;
}

// 0x8015C6CC
void IThink_GL_Launcher::Reset() {
    m_length = 0.0f;
    m_force = 0.0f;
    m_colour = 0;
}

// 0x8015C6E4
void IThink_GL_Launcher::SetForce(bool a_canShow, float a_force) {
    m_force = a_force;
    bool isShown = m_force >= 0.6f;
    if (!a_canShow) {
        isShown = false;
    }
    GameObject* owner = IComponent::m_owner;
    if (owner != 0) {
        IRender* render = owner->m_render;
        if (render != 0) {
            render->Enable(isShown);
        }
    }
}

// 0x8015C738
void IThink_GL_Launcher::Deactivate() {
}

// 0x8015C73C
bool IThink_GL_Launcher::IsFiring() {
    if (m_firedStream.m_value == 0) {
        return false;
    }
    GameObject* object = GetObject(GetFiredStreamHandle());
    IThink_GL_Stream* stream = GL_FindStreamPart(object != 0 ? object : 0);
    if (stream != 0) {
        return stream->IsActive();
    }
    return false;
}

// 0x8015C7C8
// Assumes the tip moves evenly over the extend animation
float IThink_GL_Launcher::GetTimeToReach(float a_distance) {
    IThink_GL_Stream* stream = GetStream();
    if (stream != 0) {
        float reach = stream->GetReach(1.0f);
        float duration = stream->GetExtendDuration();
        return duration * (a_distance / reach);
    }
    return 0.0f;
}

// 0x8015C840
float IThink_GL_Launcher::GetReach() {
    IThink_GL_Stream* stream = GetStream();
    if (stream != 0) {
        return stream->GetReach(m_length);
    }
    return 0.0f;
}

// 0x8015C884
float IThink_GL_Launcher::GetRadius() {
    IThink_GL_Stream* stream = GetStream();
    if (stream != 0) {
        return stream->m_radius;
    }
    return 0.0f;
}

// 0x8015C8B8
IThink_GL_Stream* IThink_GL_Launcher::GetStream() const {
    GLLauncher* owner = static_cast<GLLauncher*>(IComponent::m_owner);
    if (owner == 0) {
        return 0;
    }
    GameObject* stream = GetObject(owner->GetStreamHandle());
    stream = stream != 0 ? stream : 0;
    if (stream == 0) {
        return 0;
    }
    return GL_FindStreamPart(stream);
}

// 0x8015C944
void IThink_GL_Launcher::Fire(bool a_isInstant) {
    IThink_GL_Stream* stream = GetStream();
    if (stream != 0) {
        stream->Fire(m_length, m_charge, m_force, m_colour, a_isInstant);
        m_firedStream = stream->IComponent::m_owner->m_handle;
    }
}

// 0x8015CA24
IThink_GL_Stream* GL_FindStreamPart(GameObject* a_object) {
    if (a_object != 0) {
        return GL_GetStreamPart(a_object);
    }
    return 0;
}

// 0x8015CA54
void BindGLLauncherLib(gmMachine* a_machine) {
}
