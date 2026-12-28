// The file name is made up (the original's isn't known).
// Flash movies: the "flash" resource type, the movies (played by RenderWare's 2D toolkit), the system
// that steps and draws them over the game, and their script functions. FlashInstance is real (a
// script type), as are the script functions' names (gmf is ours); the other names are made up.
// Unknown things keep their address names.
#include "game/ui/SBScreenFxModule.h"
#include "game/rendering/RenderPass.h"
#include "game/rendering/Viewport.h"
#include "engine/sound/SoundManager.h"
#include "engine/world/World.h"
#include "engine/memory/EngineHeap.h"
#include "engine/macros.h"
#include "gmThread.h"
#include "engine/math/RwVector2d.h"
#include "engine/files/RwStreamTypes.h"
#include "engine/rendering/RwRaster.h"
#include "engine/camera/RwCameraView.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// RenderWare's 2D toolkit (type names unknown): a movie, and a rectangle
struct FlashMaestro;
struct MaestroBounds {
    /* 0x00 */ char unk0[8];  // part of RenderWare's struct, not used here
    /* 0x08 */ float m_width;
    /* 0x0C */ float m_height;
};
struct RwCamera;

extern "C" {
FlashMaestro* Rt2dMaestroStreamRead(int x, struct RwStream* stream);
void _rt2dMaestroDestruct(FlashMaestro* flash);
void Rt2dMaestroPostMessages(FlashMaestro* flash, int* event, int x);
void Rt2dMaestroProcessMessages(FlashMaestro* flash);
void Rt2dMaestroAddDeltaTime(float dt, FlashMaestro* flash);
void Rt2dMaestroUpdateAnimations(FlashMaestro* flash);
void Rt2dMaestroRender(FlashMaestro* flash);
void Rt2dMessageHandlerDefaultCallBack(FlashMaestro* flash, int* event);
void Rt2dMaestroSetMessageHandler(FlashMaestro* flash, void (*cb)(FlashMaestro*, int*));
void Rt2dMaestroForAllAnimations(FlashMaestro* flash, void* (*cb)(void*, void*, void*, void*),
                                 int x);
void* Rt2dMaestroGetScene(FlashMaestro* flash);
MaestroBounds* Rt2dMaestroGetBBox(FlashMaestro* flash);
void Rt2dAnimSetInterpolate(void* a, void* b);
void Rt2dObjectMTMScale(float sx, float sy, void* view);
void Rt2dObjectMTMTranslate(float x, float y, void* view);
void Rt2dObjectMTMChanged(void* view);
void Rt2dDeviceGetStep(float* a, float* b, float* c);
void Rt2dCTMSetIdentity();
void Rt2dCTMPush();
void Rt2dCTMPop();
void Rt2dOpen(RwCamera* camera);
void Rt2dAnimOpen();
void Rt2dDeviceSetFlat(float x);
void Rt2dAnimClose();
void Rt2dClose();
unsigned int RwStreamRead(RwStream* stream, void* buf, unsigned int size);
RwStream* RwStreamOpen(int type, int accessType, const void* data);
bool RwStreamClose(RwStream* stream, void* data);
RwStream* RwStreamReadChunkHeaderInfo(RwStream* stream, RwChunkHeaderInfo* info);
void RwCameraSetViewWindow(RwCamera* camera, const RwV2d* window);
void RwCameraBeginUpdate(RwCamera* camera);
void RwCameraEndUpdate(RwCamera* camera);
}

// The data of a flash file that was read
struct FlashFile {
    FlashFile() {
        m_data = 0;
        m_length = 0;
        m_refCount = 1;
    }
    ~FlashFile() {
        if (m_data != 0) {
            MemFree(m_data);
        }
    }

    /* 0x00 */ void* m_data;
    /* 0x04 */ unsigned int m_length;
    /* 0x08 */ int m_refCount;
};

// The game's camera (GameLoop.cpp) and the stream resources are read through
extern RwCamera* g_rwCamera;
extern RwStreamCustom g_resourceStream;

// The movies' script type, the movie being stepped and the flash system
gmType GM_FLASHINSTANCE;
static FlashInstance* s_updatingFlash;
SBScreenFxModule* g_screenFx;

static inline float SmallerOf(const float& a_first, const float& a_second) {
    return a_first <= a_second ? a_first : a_second;
}

static inline FlashFile* NewFlashFile(void* a_buffer, unsigned int a_length) {
    FlashFile* file = new (MemAlloc(sizeof(FlashFile), 0)) FlashFile;
    file->m_data = a_buffer;
    file->m_length = a_length;
    return file;
}

// The name and segment of the video movie to play (used by SBLevel.cpp, not by this file)
char g_movieName[32];
char g_movieSegmentName[32];

// 0x800D4A20
// The resource type's loader: keeps the file's one chunk, without its header
void* LoadFlashFile(void* a_streamed, void* a_buffer, int a_fileSize, const char* a_name, int* a_size) {
    FlashFile* file = 0;
    *a_size = 0;
    RwStream* stream = RwStreamOpen(4, 1, &g_resourceStream);
    if (stream != 0) {
        RwChunkHeaderInfo chunk;
        if (RwStreamReadChunkHeaderInfo(stream, &chunk) != 0 && chunk.type == 0x1B1) {
            *a_size = a_fileSize - 0xC;  // the chunk header
            void* data = MemAlloc(*a_size, 0);
            if (*a_size == RwStreamRead(stream, data, *a_size)) {
                file = NewFlashFile(data, *a_size);
            } else {
                MemFree(data);
            }
        }
        RwStreamClose(stream, &g_resourceStream);
    }
    return file;
}

// 0x800D4B30
// The resource type's free function
bool FreeFlashFile(void* a_data) {
    FlashFile* file = static_cast<FlashFile*>(a_data);
    if (file != 0) {
        if (--file->m_refCount == 0) {
            file->~FlashFile();
            MemFree(file);
        }
        return true;
    }
    return false;
}

// 0x800D4B98
void RegisterFlashFileType() {
    RegisterResourceType("flash", "swf", 1, 10, LoadFlashFile, FreeFlashFile, 0);
}

FlashInstance::FlashInstance() {
    m_prev = 0;
    m_next = 0;
    m_loadFailed = false;
    m_isPlaying = false;
    m_drawOnce = false;
    m_maestro = 0;
    m_userObject = 0;
}

// 0x800D4BE0
void FlashInstance::Play() {
    if (!m_isPlaying) {
        if (GetMaestro() != 0) {
            int event[4];
            event[0] = 1;  // play
            event[1] = 0;
            event[2] = 0;
            event[3] = 0;
            Rt2dMaestroPostMessages(GetMaestro(), event, 1);
        }
        m_isPlaying = true;
    }
}

FlashInstance::~FlashInstance() {
    if (m_next != 0) {
        m_next->m_prev = m_prev;
        m_prev->m_next = m_next;
        m_prev = 0;
        m_next = 0;
    }
    m_resources.UnloadResources();
    m_resources.DropResources();
    if (GetMaestro() != 0) {
        _rt2dMaestroDestruct(GetMaestro());
    }
    if (m_userObject != 0) {
        SendSignal();
        m_userObject->m_user = 0;
        m_userObject = 0;
    }
}

// 0x800D4C4C
void Destroy(FlashInstance* a_flash) {
    a_flash->~FlashInstance();
    MemFree(a_flash);
}

// 0x800D4D2C
// Makes the player once the file has loaded, then steps it (false if the player can't be made)
bool FlashInstance::Update(float a_dt) {
    if (m_loadFailed) {
        if (m_isPlaying) {
            m_isPlaying = false;
            SendSignal();
        }
        return false;
    }
    if (GetMaestro() == 0) {
        if (!m_resources.m_isLoaded) {
            if (m_fileItems.m_size != 0) {
                m_fileSet.Update();
            }
            return true;
        }
        if (!CreateMaestro()) {
            m_loadFailed = true;
            return false;
        }
        if (!m_isPlaying) {
            SendSignal();
        }
    }
    if (m_isPlaying) {
        s_updatingFlash = this;
        Rt2dMaestroAddDeltaTime(a_dt, GetMaestro());
        Rt2dMaestroUpdateAnimations(GetMaestro());
        Rt2dMaestroProcessMessages(GetMaestro());
    }
    return true;
}

// 0x800D4E20
// Signals the movie's user object: it has loaded, ended or gone
void FlashInstance::SendSignal() {
    if (m_userObject != 0) {
        gmVariable signal(GM_FLASHINSTANCE, (gmptr)m_userObject);
        g_scriptMachine->Signal(signal, 0, 0);
    }
}

// 0x800D4E68
// The player's message handler
static void OnFlashMessage(FlashMaestro* a_maestro, int* a_event) {
    switch (a_event[0]) {
    case 1:  // play
        break;
    case 2:  // stop: its last frame is still drawn once
        s_updatingFlash->m_isPlaying = false;
        s_updatingFlash->m_drawOnce = true;
        s_updatingFlash->SendSignal();
        break;
    }
    Rt2dMessageHandlerDefaultCallBack(a_maestro, a_event);
}

// 0x800D4F04
// Turns interpolation on for one of the movie's animations
static void* InterpolateFlashAnim(void* a_maestro, void* a_anim, void* a_props, void* a_data) {
    Rt2dAnimSetInterpolate(a_anim, a_data);
    return a_maestro;
}

// 0x800D4F3C
// Makes the movie's player from its file, scaled to fit the screen (false if it can't)
bool FlashInstance::CreateMaestro() {
    if (GetMaestro() != 0) {
        return true;
    }
    FlashFile* file = static_cast<FlashFile*>(m_resources.FindResourceData(m_name.m_chars));
    if (file == 0) {
        return false;
    }
    struct {
        /* 0x00 */ void* start;
        /* 0x04 */ unsigned int length;
    } memory;
    memory.start = file->m_data;
    memory.length = file->m_length;
    RwStream* stream = RwStreamOpen(3, 1, &memory);
    if (stream != 0) {
        m_maestro = Rt2dMaestroStreamRead(0, stream);
        if (GetMaestro() != 0) {
            Rt2dMaestroSetMessageHandler(GetMaestro(), OnFlashMessage);
            Rt2dMaestroForAllAnimations(GetMaestro(), InterpolateFlashAnim, 1);
            float xStep[2];
            float yStep[2];
            float origin[2];
            Rt2dDeviceGetStep(xStep, yStep, origin);
            void* scene = Rt2dMaestroGetScene(GetMaestro());
            MaestroBounds* bounds = Rt2dMaestroGetBBox(GetMaestro());
            float scaleY = (480.0f * yStep[1] + 480.0f * yStep[0]) / bounds->m_height;
            float scaleX = (640.0f * xStep[0] + 640.0f * xStep[1]) / bounds->m_width;
            float scale = SmallerOf(scaleY, scaleX);
            Rt2dObjectMTMScale(scale, scale, scene);
            Rt2dObjectMTMTranslate(((640.0f * xStep[0]) / scale - bounds->m_width) / 2.0f,
                                   ((480.0f * yStep[1]) / scale - bounds->m_height) / 2.0f + bounds->m_height,
                                   scene);
            Rt2dObjectMTMChanged(scene);
        }
        RwStreamClose(stream, 0);
    }
    return GetMaestro() != 0;
}

// 0x800D5114
SBScreenFxModule::SBScreenFxModule() {
    g_screenFx = this;
}

// 0x800D516C
SBScreenFxModule::~SBScreenFxModule() {
    g_screenFx = 0;
}

// 0x800D51E8
bool SBScreenFxModule::Start() {
    Rt2dOpen(g_rwCamera);
    Rt2dAnimOpen();
    Rt2dDeviceSetFlat(32.0f);
    return true;
}

// 0x800D521C
bool SBScreenFxModule::Stop() {
    DestroyAll();
    Rt2dAnimClose();
    Rt2dClose();
    return true;
}

// 0x800D5248
bool SBScreenFxModule::Update(float a_dt) {
    ListIterator<FlashInstance> it(&m_flashes);
    while (it.IsValid()) {
        FlashInstance* flash = *it;
        ++it;
        flash->Update(a_dt);
    }
    return true;
}

// 0x800D52C4
// Draws the movies over the whole screen, once a frame (in the sky's viewport pass)
bool SBScreenFxModule::Draw(float a_dt) {
    if (!Viewport::IsSkyIndex(g_drawingViewport->m_index)) {
        return true;
    }
    if (m_flashes.IsEmpty()) {
        return true;
    }
    RwCamera* const camera = g_rwCamera;
    RwV2d window = camera->viewWindow;
    window.x = 1.0f;
    window.y = (float)camera->frameBuffer->height / (float)camera->frameBuffer->width;
    RwCameraSetViewWindow(camera, &window);
    RwCameraBeginUpdate(camera);
    SetRenderState(8, 0);
    SetRenderState(6, 0);
    SetRenderState(7, 2);
    SetRenderState(9, 2);
    SetRenderState(0xC, 1);
    SetRenderState(0x14, 1);
    Rt2dCTMSetIdentity();
    Rt2dCTMPush();
    ListIterator<FlashInstance> it;
    for (it.Begin(&m_flashes); it.IsValid(); ++it) {
        FlashInstance* flash = *it;
        if (flash->GetMaestro() != 0 && (flash->m_isPlaying || flash->m_drawOnce)) {
            Rt2dMaestroRender(flash->GetMaestro());
            flash->m_drawOnce = false;
        }
    }
    Rt2dCTMPop();
    RwCameraEndUpdate(camera);
    return true;
}

// 0x800D54CC
// Makes a movie from the level's pack of that name, or else from the file
FlashInstance* SBScreenFxModule::ScreenFxCreate(const char* a_name) {
    FlashInstance* flash = new (MemAlloc(sizeof(FlashInstance), 0)) FlashInstance;
    int pack = g_world->m_data->FindPackIndex(a_name);
    if (pack < 0) {
        flash->LoadFile(a_name);
    } else {
        flash->m_resources.TakeResources(g_world->GetPackResources(pack));
        flash->m_resources.LoadResources();
    }
    flash->m_name = a_name;
    if (flash != 0) {
        m_flashes.PushBack(flash);
    }
    return flash;
}

// Takes the first movie off a list (NULL if it's empty)
static inline FlashInstance* TakeFirstFlash(LinkList* a_list) {
    FlashInstance* flash = static_cast<FlashInstance*>(a_list->m_next);
    if (a_list->m_next == a_list) {
        return 0;
    }
    Unlink(flash);
    return flash;
}

// 0x800D568C
void SBScreenFxModule::DestroyAll() {
    FlashInstance* flash;
    while ((flash = TakeFirstFlash(&m_flashes)) != 0) {
        Destroy(flash);
    }
}

// 0x800D57D8
// Whether any movie is playing
bool SBScreenFxModule::IsPlaying() {
    ListIterator<FlashInstance> it(&m_flashes);
    while (it.IsValid()) {
        FlashInstance* flash = *it;
        ++it;
        if (flash->m_isPlaying) {
            return true;
        }
    }
    return false;
}

// 0x800D5844
// flash.Play()
static int gmfFlashInstancePlay(gmThread* a_thread) {
    FlashInstance* flash = static_cast<FlashInstance*>(a_thread->ThisUserCheckType(GM_FLASHINSTANCE));
    if (flash != 0) {
        flash->Play();
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800D5908
// flash.Destroy()
static int gmfFlashInstanceDestroy(gmThread* a_thread) {
    void* user = a_thread->ThisUserCheckType(GM_FLASHINSTANCE);
    FlashInstance* flash = static_cast<FlashInstance*>(user);
    if (flash != 0) {
        Destroy(flash);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800D5A60
// flash.IsLoaded(): whether its player has been made
static int gmfFlashInstanceIsLoaded(gmThread* a_thread) {
    FlashInstance* flash = static_cast<FlashInstance*>(a_thread->ThisUserCheckType(GM_FLASHINSTANCE));
    if (flash != 0) {
        if (flash->GetMaestro() != 0) {
            a_thread->PushInt(1);
        } else {
            a_thread->PushInt(0);
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800D5B2C
// ScreenFxCreate(name): the new movie
static int gmfScreenFxCreate(gmThread* a_thread) {
    GM_CHECK_STRING_PARAM(name, 0);
    SBScreenFxModule* screenFx = g_screenFx;
    if (screenFx != 0) {
        FlashInstance* flash = screenFx->ScreenFxCreate(name);
        if (flash != 0) {
            if (flash->m_userObject == 0) {
                flash->m_userObject = g_scriptMachine->AllocUserObject(flash, GM_FLASHINSTANCE);
            }
            a_thread->PushUser(flash->m_userObject);
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

static gmFunctionEntry s_flashInstanceLib[] = {
    {"Play", gmfFlashInstancePlay},
    {"Destroy", gmfFlashInstanceDestroy},
    {"IsLoaded", gmfFlashInstanceIsLoaded},
};

static gmFunctionEntry s_screenFxLib[] = {
    {"ScreenFxCreate", gmfScreenFxCreate},
};

// 0x800D5D7C
void BindFlashInstanceLib(gmMachine* a_machine) {
    a_machine->RegisterLibrary(s_screenFxLib, ARRAY_SIZE(s_screenFxLib), 0);
    GM_FLASHINSTANCE = a_machine->CreateUserType("FlashInstance");
    a_machine->RegisterUserCallbacks(GM_FLASHINSTANCE, 0, FlashInstanceGCDestruct, 0);
    a_machine->RegisterTypeLibrary(GM_FLASHINSTANCE, s_flashInstanceLib, ARRAY_SIZE(s_flashInstanceLib));
}

// 0x800D5E00
// The movie's user object was collected
void FlashInstanceGCDestruct(gmMachine* a_machine, gmUserObject* a_object, unsigned int a_mark) {
    FlashInstance* flash = static_cast<FlashInstance*>(a_object->m_user);
    if (flash == 0) {
        return;
    }
    flash->m_userObject = 0;
}
