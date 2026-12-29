// The file name is made up (the original's isn't known).
// The game's top level: starting and shutting down its systems, a frame (update, draw, debug text,
// frame rate), and the screens. The names are made up; unknown things keep their address names.
#include "engine/system/GameLoop.h"
#include "engine/text/FontCache.h"
#include "engine/sound/SoundSystem.h"
#include "engine/files/MemoryCard.h"
#include "engine/physics/CollisionIndex.h"
#include "engine/objects/GameObject.h"
#include "engine/objects/GameObjectMaker.h"
#include "engine/rendering/RenderSystem.h"
#include "engine/files/ResourceSystem.h"
#if FASTER_LOADING
#include "engine/files/DiscCache.h"
#endif
#include "engine/util/SharedString.h"
#include "engine/util/Clock.h"
#include "engine/memory/EngineHeap.h"
#include "engine/util/ValueArray.h"
#include "engine/camera/Camera.h"
#include "engine/cutscenes/CutSceneObject.h"
#include "engine/objects/ModelObject.h"
#include "engine/objects/Light.h"
#include "engine/objects/ScriptedObject.h"
#include "engine/objects/Spline.h"
#include "engine/objects/EffectObject.h"
#include "engine/objects/Trigger.h"
#include "game/system/ResetAndDisc.h"
#include "game/movies/FMVModule.h"
#include "game/rendering/Viewport.h"
#include "game/rendering/WorldRenderer.h"
#include "game/system/SBGame.h"
#include "gmMachine.h"
#include "engine/rendering/RwColor.h"
#include "engine/files/RwStreamTypes.h"
#include "engine/system/RwVideoMode.h"
#include "game/system/GameObjectType.h"
#if SCRIPT_MESSAGES_ON_SCREEN
#include "engine/macros.h"
#endif
#if SCRIPT_MESSAGES_ON_SCREEN && ON_SCREEN_DEBUG_TEXT
#include <math.h>
#endif

// From RenderWare (only the parts used)
struct RwFrame;
struct RpWorld;

// RenderWare's boolean
typedef int RwBool;

extern "C" {
int RwEngineGetCurrentVideoMode();
RwVideoMode* RwEngineGetVideoModeInfo(RwVideoMode* modeinfo, int modeIndex);
RwCamera* RwCameraClear(RwCamera* camera, RwRGBA* color, int clearMode);
RwCamera* RwCameraShowRaster(RwCamera* camera, void* dev, unsigned int flags);
bool RwCameraDestroy(RwCamera* camera);
bool RwFrameDestroy(RwFrame* frame);
void _rwObjectHasFrameSetFrame(void* object, RwFrame* frame);
RpWorld* RpWorldAddCamera(RpWorld* world, RwCamera* camera);
RpWorld* RpWorldRemoveCamera(RpWorld* world, RwCamera* camera);
}

// The stream the resources are read through (ScriptSystem.cpp)
extern RwStreamCustom g_resourceStream;
RwBool ResourceStreamClose(void* a_data);
unsigned int ResourceStreamRead(void* a_data, void* a_buffer, unsigned int a_length);
RwBool ResourceStreamWrite(void* a_data, const void* a_buffer, unsigned int a_length);
RwBool ResourceStreamSkip(void* a_data, unsigned int a_offset);

// Platform checks (Platform.cpp)
bool fn_800A148C();
bool fn_800A1494();
// Text drawing (TextRenderer.cpp): set up, shut down, start and stop drawing to a camera
void InitText();
void ShutdownText();
void SetTextCamera(RwCamera* a_camera);
void DrawText(bool a_update);
bool SetTextFont(const char* a_font);  // sets the font
void QueueString(const char* a_text, int a_x, float a_left, float a_top);
void SetTextColor(int a_red, int a_green, int a_blue, int a_alpha);  // sets the color

// The game's systems
SoundSystem* CreateSoundSystem();
gmMachine* BindEngineLib(int a_debugMode, int a_memoryUsage);
void FreeScriptMachine(gmMachine* a_machine);
void RegisterScriptLoader();
void InitStringTables();
void ShutdownStringTables();
void RegisterFxLoader();
void RegisterAnimationLoader();
void RegisterModelLoaders();
void InitTextures();
void ShutdownTextures();
int UpdateResourceLoading();
void InitResourceSystem();
void ShutdownResourceSystem();
bool StartRenderWare();
void StopRenderWare();
void RegisterCamTrackLoader();
extern int g_memoryCardBusyCount;

// The script parts' pool (IScript.cpp)
extern FreeList g_iscriptPool;

// A line of debug text
struct DebugTextLine {
    /* 0x00 */ String m_text;
    /* 0x04 */ float m_x;
    /* 0x08 */ float m_y;
};

int g_gameStarted;
int g_activeScreen;   // the slot of the screen showing
bool g_scriptsPaused;  // scripts paused
bool g_animationPaused;  // material animation paused
RwCamera* g_rwCamera;
// The systems
SoundSystem* g_soundSystem;
Input* g_input;
MoviePlayer* g_moviePlayer;
MoviePlayer* g_secondMoviePlayer;
IMemoryCard* g_memoryCard;
RenderSystem* g_renderSystem;
gmMachine* g_scriptMachine;
int g_frameInterval;   // video frames per game frame: 1 or 2
bool g_autoFrameRate;  // whether that's picked from the speed
bool g_forceHalfRate;  // holds it at 2
float g_averageFps;
// The debug text
ValueArray<DebugTextLine>* g_debugText;
unsigned int g_timeMs;  // total time in milliseconds
unsigned int g_frameTimeMs;
float g_frameTime;  // the last frame's time in seconds

Screen* g_screens[10];
Stopwatch g_smoothingTimer;
Stopwatch g_workTimer;

#if SCRIPT_MESSAGES_ON_SCREEN
// The scripts' last messages, and where they're shown
static char s_scriptMessages[12][64];
static int s_oldestScriptMessage;  // the next to be replaced
static const float SCRIPT_MESSAGE_X = 24.0f;
static const float SCRIPT_MESSAGE_Y = 40.0f;  // of the first
static const float SCRIPT_MESSAGE_LINE_HEIGHT = 16.0f;

void AddScriptMessage(const char* a_text) {
    if (*a_text == '\0') {
        return;
    }
    char* message = s_scriptMessages[s_oldestScriptMessage];
    int i;
    for (i = 0; i < ARRAY_SIZE(s_scriptMessages[0]) - 1 && a_text[i] != '\0'; i++) {
        // a line break would draw over the next message
        message[i] = a_text[i] < ' ' ? ' ' : a_text[i];
    }
    message[i] = '\0';
    s_oldestScriptMessage = (s_oldestScriptMessage + 1) % ARRAY_SIZE(s_scriptMessages);
}
#endif

#if SCRIPT_MESSAGES_ON_SCREEN && ON_SCREEN_DEBUG_TEXT
// Whether this frame's debug text is in the way of a message at a_y
static bool IsDebugTextNear(float a_y) {
    for (unsigned int i = 0; i < g_debugText->m_size; i++) {
        if (fabsf(g_debugText->m_data[i].m_y - a_y) < SCRIPT_MESSAGE_LINE_HEIGHT) {
            return true;
        }
    }
    return false;
}
#endif

#if SCRIPT_MESSAGES_ON_SCREEN
// Oldest first
static void QueueScriptMessages() {
    float y = SCRIPT_MESSAGE_Y;
    for (int i = 0; i < ARRAY_SIZE(s_scriptMessages); i++) {
        const char* message = s_scriptMessages[(s_oldestScriptMessage + i) % ARRAY_SIZE(s_scriptMessages)];
        if (*message == '\0') {
            continue;
        }
#if ON_SCREEN_DEBUG_TEXT
        while (IsDebugTextNear(y)) {
            y += SCRIPT_MESSAGE_LINE_HEIGHT;
        }
#endif
        QueueString(message, 0, SCRIPT_MESSAGE_X, y);
        y += SCRIPT_MESSAGE_LINE_HEIGHT;
    }
}
#endif

#if ON_SCREEN_DEBUG_TEXT
void AddDebugText(float a_x, float a_y, const char* a_text) {
    if (g_debugText == 0) {
        return;
    }
    DebugTextLine line;
    line.m_text = a_text;
    line.m_x = a_x;
    line.m_y = a_y;
    g_debugText->Add(line);
}
#endif

// 0x8002096C
bool InitGame() {
    if (g_gameStarted != 0) {
        return false;
    }
    g_memoryCardBusyCount = 0;
    StartRenderWare();
    InitResourceSystem();
    g_resourceStream.sfnclose = ResourceStreamClose;
    g_resourceStream.sfnread = ResourceStreamRead;
    g_resourceStream.sfnwrite = ResourceStreamWrite;
    g_resourceStream.sfnskip = ResourceStreamSkip;
    g_resourceStream.data = 0;
    InitTextures();
    RegisterModelLoaders();
    RegisterFontLoader();
    RegisterAnimationLoader();
    RegisterScriptLoader();
    RegisterFxLoader();
    RegisterCamTrackLoader();
    InitGameObjectSlots();
    RegisterGameObjectType(GOT_GAME_OBJECT, new GameObjectMakerFor<GameObject>);
    RegisterGameObjectType(GOT_MODEL_OBJECT, new GameObjectMakerFor<ModelObject>);
    RegisterGameObjectType(GOT_SCRIPTED_OBJECT, new GameObjectMakerFor<ScriptedObject>);
    RegisterGameObjectType(GOT_CAMERA, new GameObjectMakerFor<Camera>);
    RegisterGameObjectType(GOT_TRIGGER, new GameObjectMakerFor<Trigger>);
    RegisterGameObjectType(GOT_SPLINE, new GameObjectMakerFor<Spline>);
    RegisterGameObjectType(GOT_EFFECT_OBJECT, new GameObjectMakerFor<EffectObject>);
    RegisterGameObjectType(GOT_LIGHT, new GameObjectMakerFor<Light>);
    RegisterGameObjectType(GOT_CUT_SCENE_OBJECT, new GameObjectMakerFor<CutSceneObject>);
    g_input = CreateInput();
    g_soundSystem = CreateSoundSystem();
#if FASTER_LOADING
    g_discCache.Start();
#endif
    g_moviePlayer = CreateMoviePlayer();
    g_secondMoviePlayer = 0;
    g_memoryCard = CreateMemoryCard();
    g_renderSystem = new RenderSystem;
    RwVideoMode mode;
    RwEngineGetVideoModeInfo(&mode, RwEngineGetCurrentVideoMode());
    if (!g_renderSystem->Create(mode.width, mode.height, 0, 0, 2, 1)) {
        return false;
    }
    g_scriptMachine = BindEngineLib(0, 0x20000);
    g_scriptsPaused = false;
    g_rwCamera = g_renderSystem->CreateCamera();
    if (g_rwCamera == 0) {
        return false;
    }
    for (int i = 0; i < 9; i++) {
        g_screens[i] = 0;
    }
    g_activeScreen = 0;
    g_smoothingTimer.Restart();
    g_workTimer.Restart();
    g_averageFps = 60.0f;
    g_frameInterval = 1;
    g_autoFrameRate = false;
    g_forceHalfRate = false;
    CreateWorldRenderer();
    RpWorldAddCamera(GetWorldRenderer()->m_world, g_rwCamera);
    fn_800A148C();
    InitText();
    InitStringTables();
    g_debugText = new ValueArray<DebugTextLine>;
    g_gameStarted = 1;
    return true;
}

// 0x80020D74
void ShutdownGame() {
    if (g_gameStarted != 0) {
        g_gameStarted = 0;
        if (g_debugText != 0) {
            delete g_debugText;
            g_debugText = 0;
        }
        ShutdownStringTables();
        fn_800A1494();
        ShutdownText();
        FreeUnusedResources(0);
        GetWorldRenderer()->ResetPasses();
        if (g_scriptMachine != 0) {
            FreeScriptMachine(g_scriptMachine);
            g_scriptMachine = 0;
        }
        ShutdownResourceSystem();
        ShutdownTextures();
        RpWorldRemoveCamera(GetWorldRenderer()->m_world, g_rwCamera);
        DestroyWorldRenderer();
        if (g_moviePlayer != 0) {
            g_moviePlayer->Release();
            g_moviePlayer = 0;
        }
        if (g_secondMoviePlayer != 0) {
            g_secondMoviePlayer->Release();
            g_secondMoviePlayer = 0;
        }
        if (g_input != 0) {
            g_input->Release();
            g_input = 0;
        }
#if FASTER_LOADING
        g_discCache.Stop();
#endif
        if (g_soundSystem != 0) {
            g_soundSystem->Release();
            g_soundSystem = 0;
        }
        if (g_memoryCard != 0) {
            g_memoryCard->Release();
            g_memoryCard = 0;
        }
        if (g_renderSystem != 0) {
            delete g_renderSystem;
            g_renderSystem = 0;
        }
        if (g_rwCamera != 0) {
            RwFrame* frame = static_cast<RwFrame*>(g_rwCamera->object.object.parent);
            _rwObjectHasFrameSetFrame(g_rwCamera, 0);
            RwCameraDestroy(g_rwCamera);
            RwFrameDestroy(frame);
            g_rwCamera = 0;
        }
        ShutdownGameObjectSlots();
        StopRenderWare();
        g_iscriptPool.m_free = 0;
        g_iscriptPool.m_pool.Clear();
    }
}

// Updates the viewports and returns them
static inline ViewportManager* UpdateViewports(float a_dt) {
    ViewportManager* viewports = g_renderSystem->m_viewports;
    viewports->Update(a_dt);
    return viewports;
}

// 0x80020F50
void UpdateGame(float a_dt) {
    if (g_gameStarted == 0) {
        return;
    }
    WaitForDisc(a_dt);
    g_frameTime = a_dt;
    g_frameTimeMs = 1000.0f * a_dt;
    g_timeMs += g_frameTimeMs;
    g_input->Update(a_dt);
    if (g_scriptMachine != 0 && !g_scriptsPaused) {
        g_scriptMachine->Execute(g_frameTimeMs);
    }
    RwRGBA color = {0, 0, 0, 0};
    // RenderWare's clear flags: the depth buffer only
    RwCameraClear(g_rwCamera, &color, 2);
    Screen* screen = g_screens[g_activeScreen];
    if (screen != 0 && screen->m_isActive) {
        screen->Update(a_dt);
    }
    ViewportManager* viewports = UpdateViewports(a_dt);
    if (!g_animationPaused && GetWorldRenderer() != 0 && GetWorldRenderer()->GetMaterials() != 0) {
        GetWorldRenderer()->GetMaterials()->Update(a_dt);
    }
    // Draw the screen once for each viewport
    if (g_screens[g_activeScreen] != 0 && g_screens[g_activeScreen]->m_isActive) {
        Viewport* viewport;
        for (unsigned int i = 0; i < viewports->m_count; i++) {
            viewport = viewports->GetViewport(i);
            if (viewport != 0 && viewport->BeginDraw(g_rwCamera)) {
                g_screens[g_activeScreen]->Draw(a_dt);
                viewport->EndDraw();
            }
        }
        viewport = viewports->m_sky;
        if (viewport != 0 && viewport->BeginDraw(g_rwCamera)) {
            g_screens[g_activeScreen]->Draw(a_dt);
            viewport->EndDraw();
        }
    }
    SetTextColor(0xFF, 0xFF, 0xFF, 0xFF);
    SetTextCamera(g_rwCamera);
#if SCRIPT_MESSAGES_ON_SCREEN || ON_SCREEN_DEBUG_TEXT
    // boot.fon isn't loaded, which would leave the text in whatever font was used last
    SetTextFont("sbhud.fon");
#else
    SetTextFont("boot.fon");
#endif
#if SCRIPT_MESSAGES_ON_SCREEN
    QueueScriptMessages();
#endif
    for (unsigned int i = 0; i < g_debugText->m_size; i++) {
        DebugTextLine* line = &g_debugText->m_data[i];
        QueueString(line->m_text.m_chars, 0, line->m_x, line->m_y);
    }
    g_debugText->Resize(0);
    DrawText(1);
    if (g_autoFrameRate) {
        // Halve the frame rate if the game runs slow (under 52 fps), until it's back over 59
        float fps = 1.0f / g_workTimer.Lap();
        g_averageFps += (fps - g_averageFps) * (g_smoothingTimer.Lap() / 5.0f);
        if (g_frameInterval == 1) {
            if (g_averageFps < 52.0f) {
                g_frameInterval = 2;
            }
        } else if (g_averageFps > 59.0f) {
            g_frameInterval = 1;
        }
        if (g_forceHalfRate) {
            g_frameInterval = 2;
        }
    } else {
        g_frameInterval = 1;
    }
    // The last argument is one of RenderWare's flip flags
    RwCameraShowRaster(g_rwCamera, 0, 1);
    UpdateResourceLoading();
    g_workTimer.Lap();
    g_soundSystem->Update(a_dt);
    g_memoryCard->Update(a_dt);
}

// 0x800213BC
void SetActiveScreen(int a_slot) {
    if (g_gameStarted == 0) {
        return;
    }
    g_activeScreen = a_slot;
}

// 0x800213D0
void SetScreen(int a_slot, Screen* a_screen) {
    if (g_gameStarted == 0) {
        return;
    }
    g_screens[a_slot] = a_screen;
}

// 0x800213F0
Screen* GetScreen(int a_slot) {
    if (g_gameStarted != 0) {
        return g_screens[a_slot];
    }
    return 0;
}
