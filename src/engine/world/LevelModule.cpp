// The file name is made up (the original's isn't known).
// The module of the level being played: makes the world, loads a level into it, updates it and
// draws it through the camera. The names are made up; unknown things keep their address names.
#include "engine/world/LevelModule.h"
#include "engine/world/World.h"
#include "engine/camera/Camera.h"
#include "game/rendering/Viewport.h"
#include "game/rendering/WorldRenderer.h"

extern "C" {
void _rwFrameSyncDirty();
}

extern Viewport* g_drawingViewport;
extern RwCamera* g_rwCamera;
// Whether the level is being updated (the cameras only move then)
extern bool g_updateCameraModes;

// Start and stop drawing to a camera
void SetTextCamera(RwCamera* a_camera);
void DrawText(bool a_update);

// 0x80061BC0
LevelModule::LevelModule() {
    m_world = 0;
    m_noStartZone = false;
}

// 0x80061C10
LevelModule::~LevelModule() {
    UnloadLevel();
}

// 0x80061C98
bool LevelModule::Start() {
    UnloadLevel();
    return true;
}

// 0x80061CC8
bool LevelModule::Update(float a_dt) {
    m_world->Update(a_dt);
    return true;
}

// 0x80061CFC
bool LevelModule::Draw(float a_dt) {
    if (g_drawingViewport->m_index < 0) {
        return true;
    }
    RwCamera* const camera = g_rwCamera;
    SetTextCamera(camera);
    Camera* gameCamera = g_drawingViewport->GetCamera();
    if (gameCamera != 0) {
        gameCamera->ApplyTo(camera);
    }
    GetWorldRenderer()->BeginFrame(camera, m_world->m_drawFrame);
    _rwFrameSyncDirty();
    SetViewportView(g_drawingViewport, camera);
    m_world->Draw();
    GetWorldRenderer()->EndFrame();
    DrawText(1);
    return true;
}

// 0x80061DC0
bool LevelModule::Stop() {
    UnloadLevel();
    return true;
}

// 0x80061DF0
bool LevelModule::LoadLevel(const char* a_name) {
    UnloadLevel();
    m_world = CreateWorld();
    if (!m_world->Load(a_name)) {
        m_world->Destroy();
        m_world = 0;
        return false;
    }
    // Load the zone groups "A" and "B"
    m_world->LoadLockBegin();
    m_world->LoadLockLoad("A");
    m_world->LoadLockLoad("B");
    m_world->LoadLockEnd();
    const char* startZone = m_world->m_data->m_startZone;
    if (startZone != 0 && *startZone != '\0') {
        m_noStartZone = false;
        m_world->WaitOnZonePlayable(m_world->m_data->m_startZone);
    } else {
        m_noStartZone = true;
    }
    return true;
}

// 0x80061F3C
void LevelModule::UnloadLevel() {
    if (m_world != 0) {
        m_world->Destroy();
        m_world = 0;
    }
}

// 0x80061F88
void LevelModule::OnSetUpdateEnabled(bool a_updated) {
    g_updateCameraModes = a_updated;
}

// 0x80061F90
World* LevelModule::CreateWorld() {
    return new World;
}
