// The file name is made up (the original's isn't known).
// WorldDisplay, an object that shows a display module's layouts in the world. The names are made up.

#include "game/ui/SBDisplayModule.h"
#include "game/ui/WorldDisplay.h"
#include "engine/objects/GameObject.h"
#include "game/ui/SBHUDisplayModule.h"
#include "game/ui/widgets/TextWidget.h"
#include "game/ui/widgets/MenuTreeWidget.h"
#include "engine/objects/ScriptedObject.h"
#include "game/ui/IThinkWorldDisplay.h"
#include "engine/objects/parts/IRenderPart.h"
#include "engine/world/World.h"
#include "engine/text/TextRenderer.h"
#include "game/system/GameObjectType.h"
#include "gmCallScript.h"

void DrawWorldDisplay(IRender* a_render);

// 0x801F85F0
WorldDisplay::WorldDisplay(const GameObjectHandle& a_handle) : ScriptedObject(a_handle, 0), m_displayModule(0) {
    m_dt = 0.0f;
}

// 0x801F8648
WorldDisplay::~WorldDisplay() {
}

// 0x801F86B0
bool WorldDisplay::Init(World* a_world, ObjectData* a_data) {
    GameObject::Init(a_world, a_data);
    WorldDisplayData* displayData = static_cast<WorldDisplayData*>(a_data);
    m_fontFile = displayData->m_fontFile;
    SetTextFont(m_fontFile);
    m_isEnabled = displayData->m_isEnabled != 0;
    m_inputEnabled = displayData->m_inputEnabled != 0;
    m_displayModule = new SBDisplayModule;
    if (displayData->m_scriptData != 0) {
        m_script = CreateIScript(this, displayData->m_scriptData, displayData->FindChunk(0xA0006));
    }
    if (displayData->m_soundData != 0) {
        m_sound = CreateISound(a_world->m_sounds, this, displayData->m_soundData);
    }
    ReleaseRender();
    m_render = CreateIRender(this, DrawWorldDisplay);
    ReleaseCollide();
    if (displayData->m_collideData != 0) {
        m_collide = CreateICollide(this, displayData->m_collideData, &m_frame->modelling);
    }
    m_think = CreateIThinkWorldDisplay(this, displayData);
    return true;
}

// 0x801F8800
void WorldDisplay::UpdateDisplay(float a_dt) {
    if (m_isEnabled) {
        m_dt = a_dt;
        if (m_displayModule != 0) {
            RwMatrixTag matrix = *RwFrameGetLTM(m_frame);
            m_displayModule->SetMatrix(&matrix);
            m_displayModule->Update(a_dt);
        }
    }
}

// 0x801F88FC
// Its render part's callback
void DrawWorldDisplay(IRender* a_render) {
    WorldDisplay* display = static_cast<WorldDisplay*>(a_render->IComponent::m_owner);
    if (display->m_isEnabled && display->m_displayModule != 0) {
        display->m_displayModule->Draw(display->m_dt);
    }
}

// 0x801F8948
bool WorldDisplay::Unload() {
    if (m_displayModule != 0) {
        m_displayModule->Stop();
        if (m_displayModule != 0) {
            delete m_displayModule;
            m_displayModule = 0;
        }
        m_displayModule = 0;
    }
    return ScriptedObject::Unload();
}

// 0x801F89C8
void WorldDisplay::OnLoaded() {
    ScriptedObject::OnLoaded();
}

// 0x801F89E8
unsigned int WorldDisplay::GetType() {
    return GOT_WORLD_DISPLAY;
}
