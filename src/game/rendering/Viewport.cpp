// The file name is made up (the original's isn't known).
// The viewports: each one draws the world for the camera on top of its stack of cameras, on its
// own part of the screen, and can fade to a color; the script functions that add them, split the
// screen, push and pop their cameras and fade them. ViewportManager (the name of its script
// table) and the script functions' names are real (scripts); the other names are made up.
#include "game/rendering/Viewport.h"
#include "game/minigames/krustykrab/flippinout/IThink_PM_Player.h"
#include "game/rendering/WorldRenderer.h"
#include "engine/objects/parts/IMove.h"
#include "engine/sound/SoundManager.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/camera/CameraMode.h"
#include "engine/world/World.h"
#include "engine/math/MatrixUtil.h"
#include "engine/macros.h"
#include "gmThread.h"
#include "gmMachine.h"
#include <math.h>

inline Vector3::Vector3() {}

extern "C" {
RwRaster* RwRasterCreate(int width, int height, int depth, int flags);
bool RwRasterDestroy(RwRaster* raster);
RwRaster* RwRasterSubRaster(RwRaster* sub, RwRaster* raster, RwRect* rect);
void fn_800A149C(RwCamera* camera);
void fn_800A14A4();
}

extern gmType GM_VECTOR3;
// The camera that is drawing, and the viewport being drawn
extern RwCamera* g_rwCamera;
Viewport* g_drawingViewport;
// Whether the cameras' modes move
bool g_updateCameraModes;
ViewportManager* g_viewportManager;

#pragma explicit_zero_data on
// The range SetSplitLayout keeps its split in
float g_minSplit = 0.0f;
float g_maxSplit = 1.0f;
#pragma explicit_zero_data off

// 0x8010BC20
Viewport::Viewport(RenderSystem* a_screen, int a_index) {
    m_hasView = false;
    SetViewWindow(0.0f, 0.0f);
    m_index = a_index;
    m_rect.SetPosition(0.0f, 0.0f);
    m_rect.SetSize(1.0f, 1.0f);
    m_aspect = a_screen->GetAspect();
    m_pixelRatio = a_screen->GetPixelRatio();
    m_fade = 0;
    m_isActive = m_isVisible = IsSkyIndex(a_index);
    m_isFullScreen = true;
    m_ownsRasters = false;
    m_showBars = false;
    m_screen = a_screen;
    m_raster = a_screen->GetRaster();
    m_depthRaster = a_screen->GetDepthRaster();
}

// 0x8010BDA0
Viewport::~Viewport() {
    if (m_fade != 0) {
        delete m_fade;
        m_fade = 0;
    }
    ResetCameraStack();
    if (m_ownsRasters) {
        RwRasterDestroy(m_raster);
        RwRasterDestroy(m_depthRaster);
    }
}

// 0x8010BE7C
// Moves it on a frame: its camera's mode, where the camera is for the sound, and the fade
void Viewport::Update(float a_deltaTime) {
    if (m_isVisible) {
        Camera* camera = GetCamera();
        if (camera != 0 && g_updateCameraModes) {
            if (camera->m_think != 0) {
                camera->m_think->Update(a_deltaTime);
            }
            if (g_world != 0) {
                SoundManager* sound = g_world->m_sounds;
                if (sound != 0) {
                    Transform matrix = *(const Transform*)RwFrameGetLTM(camera->m_frame);
                    sound->AddListener(&matrix);
                }
            }
        }
    }
    UpdateFade(a_deltaTime);
}

// 0x8010BFDC
// Gets ready to draw the world for the camera: gives it the viewport's rasters. False if it isn't
// visible, or if the fade covers it all (then the fade is all that is drawn).
bool Viewport::BeginDraw(RwCamera* a_camera) {
    if (!m_isVisible) {
        return false;
    }
    a_camera->frameBuffer = m_raster;
    a_camera->zBuffer = m_depthRaster;
    if (!m_showBars) {
        if (m_fade != 0 && m_fade->m_fraction == 1.0f && m_fade->m_to.alpha > 0.99f) {
            GetWorldRenderer()->BeginFrame(a_camera, -1);
            GetWorldRenderer()->FillScreen(&m_fade->m_to.red);
            GetWorldRenderer()->EndFrame();
            return false;
        }
    }
    g_drawingViewport = this;
    fn_800A149C(a_camera);
    return true;
}

// 0x8010C0BC
// Finishes drawing: draws the fade, and the bars if they are on, over what was drawn
void Viewport::EndDraw() {
    g_drawingViewport = 0;
    fn_800A14A4();
    RwRGBAReal color;
    bool isFaded = GetViewportFadeColor(this, &color);
    if (isFaded || m_showBars) {
        RwCamera* camera = g_rwCamera;
        GetWorldRenderer()->BeginFrame(camera, -1);
        if (isFaded) {
            GetWorldRenderer()->FillScreen(&color.red);
        }
        if (m_showBars) {
            GetWorldRenderer()->DrawBars(m_aspect);
        }
        GetWorldRenderer()->EndFrame();
    }
}

// Moves it to a part of the screen, and makes the rasters it draws into
void Viewport::SetRect(float a_left, float a_top, float a_width, float a_height) {
    m_rect.m_x = a_left;
    m_rect.m_y = a_top;
    m_rect.m_height = a_height;
    m_rect.m_width = a_width;
    float aspect = a_width / a_height;
    m_aspect = aspect * m_screen->m_aspect;
    m_pixelRatio = aspect * m_screen->m_pixelRatio;
    m_isFullScreen = a_left == 0.0f && a_top == 0.0f && a_width == 1.0f && 1.0f == a_height;
    if (!m_isFullScreen && !m_ownsRasters) {
        m_ownsRasters = true;
        // RenderWare's raster types: a camera's picture (2) and its depth buffer (1)
        m_raster = RwRasterCreate(0, 0, m_screen->m_raster->depth, 2);
        m_depthRaster = RwRasterCreate(0, 0, m_screen->m_depthRaster->depth, 1);
    }
    if (m_ownsRasters) {
        RwRaster* screen = m_screen->m_raster;
        unsigned int width = screen->width;
        unsigned int height = screen->height;
        RwRect rect = {0, 0, 0, 0};
        rect.x = (int)(a_left * width);
        rect.y = (int)(a_top * height);
        rect.w = (int)(a_width * width);
        rect.h = (int)(a_height * height);
        RwRasterSubRaster(m_raster, screen, &rect);
        RwRasterSubRaster(m_depthRaster, m_screen->m_depthRaster, &rect);
    }
}

// 0x8010C17C
// The viewport's part of the screen
void GetViewportRect(const Viewport* a_viewport, float* a_left, float* a_top, float* a_width, float* a_height) {
    *a_left = a_viewport->m_rect.m_x;
    *a_top = a_viewport->m_rect.m_y;
    *a_width = a_viewport->m_rect.m_width;
    *a_height = a_viewport->m_rect.m_height;
}

// 0x8010C1A0
// The camera on top of its stack (NULL if none). Handles of cameras that are gone are dropped.
Camera* Viewport::GetCamera() {
    while (m_cameras.m_size != 0) {
        Camera* camera = static_cast<Camera*>(GetObject(m_cameras.m_data[m_cameras.m_size - 1]));
        if (camera != 0) {
            return camera;
        }
        m_cameras.m_size--;
    }
    return 0;
}

// 0x8010C218
// Takes the camera off its stack (as many times as it's on it)
void Viewport::RemoveCamera(Camera* a_camera) {
    while (TakeOut(m_cameras, a_camera->m_handle)) {
    }
}

// 0x8010C2F0
// Takes all the cameras off its stack
void Viewport::ResetCameraStack() {
    for (unsigned int i = 0; i < m_cameras.m_size; i++) {
        Camera* camera = static_cast<Camera*>(GetObject(m_cameras.m_data[i]));
        if (camera != 0) {
            camera->m_viewport = 0;
        }
    }
    m_cameras.Resize(0);
}

// 0x8010C3A8
// Puts the camera on top of the stack (or in place of all of them), going over to it from the
// last one in a_time seconds. False for the sky's viewport, or if the camera is on a stack already
// (unless it is this one and it is being replaced).
bool Viewport::PushCamera(Camera* a_camera, bool a_isReplacing, float a_time) {
    if (m_index < 0) {
        return false;
    }
    if (a_camera == 0) {
        return false;
    }
    Camera* last = GetCamera();
    if (a_camera->m_viewport != 0 && (a_camera->m_viewport != this || !a_isReplacing)) {
        return false;
    }
    RwV3d pos;
    pos.x = 0.0f;
    pos.y = 0.0f;
    pos.z = 0.0f;
    RwV3d target;
    target.x = 0.0f;
    target.y = 0.0f;
    target.z = 0.0f;
    float fov;
    float roll = 0.0f;
    fov = a_camera->m_fovX;
    if (last != 0 && last != a_camera && last->m_think != 0) {
        CameraMode* const mode = last->GetMode();
        if (a_time >= 0.1f) {
            pos = RwFrameGetLTM(last->m_frame)->pos;
            target = mode->GetTarget();
            fov = last->m_fovX;
            roll = mode->GetRoll();
            a_camera->SetFov(fov);
        }
        mode->ApplyFov();
    } else {
        a_time = 0.0f;
    }
    if (a_isReplacing) {
        ResetCameraStack();
    }
    m_cameras.AddNew() = a_camera;
    a_camera->m_viewport = this;
    if (a_camera != last && a_camera->m_think != 0) {
        if (a_time >= 0.1f) {
            if (last->m_zoneCount != 0) {
                a_camera->SetZones(last->m_zones, last->m_zoneCount);
            }
        }
        a_camera->GetMode()->BlendFrom(a_time, fov, roll, &pos, &target);
    }
    return true;
}

// 0x8010C6DC
// Puts the camera on its stack in place of the top one, going over to it in a_time seconds. False
// if the camera is on a viewport's stack already.
bool Viewport::SwitchCamera(GameObject* a_object, float a_time) {
    if (m_index < 0) {
        return false;
    }
    if (a_object == 0) {
        return false;
    }
    Camera* last = GetCamera();
    if (last == a_object) {
        return true;
    }
    Camera* camera = static_cast<Camera*>(a_object);
    if (camera->m_viewport != 0) {
        return false;
    }
    RwV3d pos;
    pos.x = 0.0f;
    pos.y = 0.0f;
    pos.z = 0.0f;
    RwV3d target;
    target.x = 0.0f;
    target.y = 0.0f;
    target.z = 0.0f;
    float fov;
    float blend = 0.0f;
    float roll = 0.0f;
    fov = camera->m_fovX;
    if (last != 0) {
        if (last->m_think != 0) {
            CameraMode* const mode = last->GetMode();
            if (a_time >= 0.1f) {
                pos = RwFrameGetLTM(last->m_frame)->pos;
                target = mode->GetTarget();
                fov = last->m_fovX;
                roll = mode->GetRoll();
                camera->SetFov(fov);
                blend = a_time;
            }
            mode->ApplyFov();
        }
        last->m_viewport = 0;
        m_cameras.m_size--;
    }
    m_cameras.AddNew() = camera;
    camera->m_viewport = this;
    if (camera->m_think != 0) {
        if (a_time >= 0.1f) {
            //! @bug: last is NULL if the viewport had no camera, and is read all the same. Nothing
            //! uses this: the one caller switches away from a camera that is on the viewport.
#if FIX_BUGS
            if (last != 0 && last->m_zoneCount != 0)
#else
            if (last->m_zoneCount != 0)
#endif
            {
                camera->SetZones(last->m_zones, last->m_zoneCount);
            }
        }
        camera->GetMode()->BlendFrom(blend, fov, roll, &pos, &target);
    }
    return true;
}

// 0x8010C9A0
// Takes the top camera off, going back to the one before it in a_time seconds
void Viewport::CameraPop(float a_time) {
    Camera* top = GetCamera();
    if (top == 0) {
        return;
    }
    m_cameras.m_size--;
    Camera* next = GetCamera();
    if (top != next) {
        top->m_viewport = 0;
        RwV3d pos;
        pos.x = 0.0f;
        pos.y = 0.0f;
        pos.z = 0.0f;
        RwV3d target;
        target.x = 0.0f;
        target.y = 0.0f;
        target.z = 0.0f;
        float fov;
        float roll = 0.0f;
        fov = top->m_fovX;
        if (top->m_think != 0) {
            pos = RwFrameGetLTM(top->m_frame)->pos;
            CameraMode* mode = top->GetMode();
            target = mode->GetTarget();
            roll = mode->GetRoll();
            mode->ApplyFov();
        } else {
            a_time = 0.0f;
        }
        if (next != 0 && next->m_think != 0) {
            if (a_time >= 0.1f) {
                if (top->m_zoneCount != 0) {
                    next->SetZones(top->m_zones, top->m_zoneCount);
                }
                next->SetFov(fov);
            }
            next->GetMode()->BlendFrom(a_time, fov, roll, &pos, &target);
        }
    }
}

// 0x8010CC1C
// Fades the viewport to the color in a_time seconds, from the color it has now. Nothing happens if
// the fade on it has a lower number than a_priority.
void FadeViewportTo(Viewport* a_viewport, float a_time, const RwRGBAReal* a_color, int a_priority) {
    if (a_viewport->m_fade == 0) {
        a_viewport->m_fade = new ViewportFade;
        a_viewport->m_fade->m_from = *a_color;
        a_viewport->m_fade->m_from.alpha = 0.0f;
        a_viewport->m_fade->m_to = *a_color;
    } else {
        if (a_viewport->m_fade->m_priority < a_priority) {
            return;
        }
        // It goes on from where it is now
        a_viewport->m_fade->GetColor(&a_viewport->m_fade->m_from);
        if (a_viewport->m_fade->m_from.alpha < 0.01f) {
            a_viewport->m_fade->m_from = *a_color;
            a_viewport->m_fade->m_from.alpha = 0.0f;
        }
        a_viewport->m_fade->m_to = *a_color;
    }
    a_viewport->m_fade->m_priority = a_priority;
    if (a_time <= 0.01f) {
        // Still fast enough for UpdateFade to run once and send "FADE"
        a_viewport->m_fade->m_speed = 0.011f;
        a_viewport->m_fade->m_fraction = 1.0f;
        return;
    }
    a_viewport->m_fade->m_speed = 1.0f / a_time;
    a_viewport->m_fade->m_fraction = 0.0f;
}

// 0x8010CE40
// Whether the viewport's fade has finished
bool IsViewportFadeDone(Viewport* a_viewport) {
    return a_viewport->m_fade == 0 || a_viewport->m_fade->m_speed < 0.01f;
}

// 0x8010CE68
// Puts a world position into the viewport's view space and gets its view window (a_viewWindow may
// be NULL); false before the viewport has a view
bool GetViewportSpacePosition(const Viewport* a_viewport, const Vector3* a_position, float* a_result,
                              float* a_viewWindow) {
    if (!a_viewport->m_hasView) {
        return false;
    }
    Vector3* position = reinterpret_cast<Vector3*>(a_result);
    *position = *a_position;
    TransformInPlace(position, &a_viewport->m_view);
    if (a_viewWindow != 0) {
        a_viewWindow[0] = a_viewport->m_viewWindowX;
        a_viewWindow[1] = a_viewport->m_viewWindowY;
    }
    return true;
}

// Makes a vector a unit vector (one with no length is left as zero)
// Its own, not Vector3Normalize.h's, which changes the code here
static void Normalize(Vector3& a_vector) {
    float length = sqrtf(a_vector.LengthSquared());
    if (length == 0.0f) {
        a_vector.x = a_vector.y = a_vector.z = 0.0f;
    } else {
        a_vector *= 1.0f / length;
    }
}

// The way from a_from to a_to
static inline Vector3 Difference(const Vector3& a_to, const Vector3& a_from) {
    Vector3 result;
    result.x = a_to.x - a_from.x;
    result.y = a_to.y - a_from.y;
    result.z = a_to.z - a_from.z;
    return result;
}

// 0x8010CF2C
// The plane through corners 5, 0 and 1 of the viewport's view: one side of it
Plane GetViewportSidePlane(const Viewport* a_viewport) {
    Plane plane;
    Vector3 edge0 = Difference(a_viewport->m_corners[0], a_viewport->m_corners[5]);
    Vector3 edge1 = Difference(a_viewport->m_corners[1], a_viewport->m_corners[5]);
    plane.m_normal = Cross(edge1, edge0);
    Normalize(plane.m_normal);
    plane.m_distance = plane.m_normal.x * a_viewport->m_corners[5].x + plane.m_normal.y * a_viewport->m_corners[5].y +
                       plane.m_normal.z * a_viewport->m_corners[5].z;
    return plane;
}

// A matrix as its words
struct MatrixWords {
    /* 0x00 */ unsigned int m_words[16];
};

// Copies all 16 words of a matrix
static inline void CopyFrameMatrix(RwMatrixTag& a_out, const RwMatrixTag& a_matrix) {
    reinterpret_cast<MatrixWords&>(a_out) = reinterpret_cast<const MatrixWords&>(a_matrix);
}

// 0x8010D110
// Takes the camera's view for the viewport
void SetViewportView(Viewport* a_viewport, RwCamera* a_camera) {
    a_viewport->m_viewWindowX = a_camera->viewWindow.x;
    a_viewport->m_viewWindowY = a_camera->viewWindow.y;
    CopyFrameMatrix(reinterpret_cast<RwMatrixTag&>(a_viewport->m_view),
                    *RwFrameGetLTM(static_cast<RwFrame*>(a_camera->object.object.parent)));
    TransformInvertRigid(&a_viewport->m_view);
    for (int i = 0; i < ARRAY_SIZE(a_viewport->m_corners); i++) {
        a_viewport->m_corners[i].x = a_camera->frustumCorners[i].x;
        a_viewport->m_corners[i].y = a_camera->frustumCorners[i].y;
        a_viewport->m_corners[i].z = a_camera->frustumCorners[i].z;
    }
    a_viewport->m_hasView = true;
}

// 0x8010D2AC
// Moves the fade on a frame
void Viewport::UpdateFade(float a_deltaTime) {
    if (!IsFadeDone()) {
        m_fade->m_fraction += m_fade->m_speed * a_deltaTime;
        if (m_fade->m_fraction >= 1.0f) {
            m_fade->m_fraction = 1.0f;
            m_fade->m_speed = 0.0f;
            m_fade->Send("FADE");
            if (m_fade->m_to.alpha < 0.01f) {
                if (m_fade != 0) {
                    delete m_fade;
                    m_fade = 0;
                }
            }
        }
    }
}

// 0x8010D39C
// The color of the viewport's fade now (false if it has no fade)
bool GetViewportFadeColor(Viewport* a_viewport, RwRGBAReal* a_color) {
    ViewportFade* fade = a_viewport->m_fade;
    if (fade == 0) {
        return false;
    }
    fade->GetColor(a_color);
    return true;
}

// 0x8010D40C
ViewportManager::ViewportManager(RenderSystem* a_screen) {
    g_viewportManager = this;
    m_screen = a_screen;
    m_count = 0;
    m_sky = new Viewport(m_screen, -1);
    m_current = 0;
    m_savedRect.SetPosition(0.0f, 0.0f);
    m_savedRect.SetSize(1.0f, 1.0f);
}

// 0x8010D4A0
ViewportManager::~ViewportManager() {
    RemoveViewports();
    if (m_sky != 0) {
        delete m_sky;
        m_sky = 0;
    }
    g_viewportManager = 0;
}

// 0x8010D524
// Moves them on a frame
void ViewportManager::Update(float a_deltaTime) {
    if (g_world != 0) {
        SoundManager* sound = g_world->m_sounds;
        if (sound != 0) {
            sound->ClearListeners();
        }
    }
    for (int i = 0; i < (int)m_count; i++) {
        m_viewports[i]->Update(a_deltaTime);
    }
    m_sky->Update(a_deltaTime);
}

// 0x8010D5BC
// Adds a viewport (NULL if there are already 4); the first one added becomes the current one
Viewport* ViewportManager::AddViewport() {
    if (m_count < ARRAY_SIZEU(m_viewports)) {
        Viewport* viewport = new Viewport(m_screen, m_count);
        m_viewports[m_count++] = viewport;
        if (m_count == 1) {
            m_current = viewport;
            viewport->SetActive(true);
            viewport->SetVisible(true);
        }
        return viewport;
    }
    return 0;
}

// 0x8010D7FC
// Deletes the viewports (but not the sky's)
void ViewportManager::RemoveViewports() {
    for (int i = 0; i < (int)m_count; i++) {
        if (m_viewports[i] != 0) {
            delete m_viewports[i];
            m_viewports[i] = 0;
        }
    }
    m_count = 0;
    m_current = 0;
}

// 0x8010D894
// Makes one viewport the whole screen and hides the others (false if it isn't active)
bool ViewportManager::MaximiseViewport(int a_index) {
    if (a_index < 0 || a_index >= (int)m_count || !m_viewports[a_index]->m_isActive) {
        return false;
    }
    if (m_current != 0) {
        m_current->SetRect(m_savedRect.m_x, m_savedRect.m_y, m_savedRect.m_width, m_savedRect.m_height);
    }
    m_current = m_viewports[a_index];
    GetViewportRect(m_current, &m_savedRect.m_x, &m_savedRect.m_y, &m_savedRect.m_width, &m_savedRect.m_height);
    m_current->SetRect(0.0f, 0.0f, 1.0f, 1.0f);
    for (int j = 0; j < (int)m_count; j++) {
        m_viewports[j]->SetVisible(j == a_index);
    }
    return true;
}

// 0x8010DE64
// Undoes MaximiseViewport: moves the viewport back and shows all the active ones
void ViewportManager::RestoreViewports() {
    if (m_current != 0) {
        m_current->SetRect(m_savedRect.m_x, m_savedRect.m_y, m_savedRect.m_width, m_savedRect.m_height);
        for (int j = 0; j < (int)m_count; j++) {
            m_viewports[j]->SetVisible(m_viewports[j]->IsActive());
        }
        m_current = 0;
    }
}

// How much of the screen is left after a part of it
static inline float Remainder(float a_part) {
    return 1.0f - a_part;
}

// 0x8010E20C
// Splits the screen between a first group of viewports and a second one. The first group takes
// a_split of it (the top if a_isAcross, else the left side), and each group is cut up evenly between
// its viewports. False if there aren't that many viewports, or if a group with none in it would get
// some of the screen.
bool ViewportManager::SetSplitLayout(bool a_isAcross, unsigned int a_firstCount, unsigned int a_secondCount,
                                     float a_split) {
    unsigned int total = a_firstCount + a_secondCount;
    float split = Clamp(a_split, g_minSplit, g_maxSplit);
#if AVOID_UB
    // a negative count wraps around, and the sum can hide it: the loops would run past the viewports
    if (a_firstCount > m_count || a_secondCount > m_count) {
        return false;
    }
#endif
    if (m_count < total || (a_firstCount == 0 && split > 0.0f) || (a_secondCount == 0 && split < 1.0f)) {
        return false;
    }
    m_current = 0;
    unsigned int i;
    float step;
    if (a_isAcross) {
        if (a_firstCount > 1) {
            step = 1.0f / a_firstCount;
            for (i = 0; i < a_firstCount; i++) {
                m_viewports[i]->SetRect(i * step, 0.0f, step, split);
            }
        } else if (a_firstCount != 0) {
            m_viewports[0]->SetRect(0.0f, 0.0f, 1.0f, split);
        }
        if (a_secondCount > 1) {
            step = 1.0f / a_secondCount;
            for (i = 0; i < a_secondCount; i++) {
                m_viewports[a_firstCount + i]->SetRect(i * step, split, step, Remainder(split));
            }
        } else if (a_secondCount != 0) {
            m_viewports[a_firstCount]->SetRect(0.0f, split, 1.0f, Remainder(split));
        }
    } else {
        if (a_firstCount > 1) {
            step = 1.0f / a_firstCount;
            for (i = 0; i < a_firstCount; i++) {
                m_viewports[i]->SetRect(0.0f, i * step, split, step);
            }
        } else if (a_firstCount != 0) {
            m_viewports[0]->SetRect(0.0f, 0.0f, split, 1.0f);
        }
        if (a_secondCount > 1) {
            step = 1.0f / a_secondCount;
            for (i = 0; i < a_secondCount; i++) {
                m_viewports[a_firstCount + i]->SetRect(split, i * step, Remainder(split), step);
            }
        } else if (a_secondCount != 0) {
            m_viewports[a_firstCount]->SetRect(split, 0.0f, Remainder(split), 1.0f);
        }
    }
    for (i = 0; i < m_count; i++) {
        bool isOn = i < total;
        m_viewports[i]->SetActive(isOn);
        m_viewports[i]->SetVisible(isOn);
    }
    return true;
}

// 0x8010F608
// Splits the part of the screen that is safe to draw on between a_count viewports, one above the
// other if a_isAcross, else side by side. With a_isEdgeToEdge each one goes from edge to edge of the
// screen in the direction that isn't split (not if there is only one).
bool ViewportManager::SetScreenSafeSplits(bool a_isAcross, unsigned int a_count, bool a_isEdgeToEdge) {
    if (m_count < a_count || a_count == 0) {
        return false;
    }
    // The safe part of the screen is 0.844 by 0.808 of it, in the middle
    const float left = (1.0f - 0.844f) / 2.0f;
    const float top = (1.0f - 0.808f) / 2.0f;
    m_current = 0;
    unsigned int i;
    if (a_count == 1) {
        m_viewports[0]->SetRect(left, top, 0.844f, 0.808f);
    } else {
        float step = 1.0f / a_count;
        if (a_isAcross) {
            step *= 0.808f;
            for (i = 0; i < a_count; i++) {
                if (a_isEdgeToEdge) {
                    m_viewports[i]->SetRect(0.0f, i * step + top, 1.0f, step);
                } else {
                    m_viewports[i]->SetRect(left, i * step + top, 0.844f, step);
                }
            }
        } else {
            step *= 0.844f;
            for (i = 0; i < a_count; i++) {
                if (a_isEdgeToEdge) {
                    m_viewports[i]->SetRect(i * step + left, 0.0f, step, 1.0f);
                } else {
                    m_viewports[i]->SetRect(i * step + left, top, step, 0.808f);
                }
            }
        }
    }
    for (i = 0; i < m_count; i++) {
        bool isOn = i < a_count;
        m_viewports[i]->SetActive(isOn);
        m_viewports[i]->SetVisible(isOn);
    }
    return true;
}

// Gets the viewport a script function works on: the one with the index in the first parameter if
// that is an int, else the current one (or the sky's). a_nextParam gets the number of the
// parameter after it. False if there is no such viewport.
static bool GetViewportParam(gmThread* a_thread, int* a_nextParam, bool a_isSkyDefault, Viewport*& a_viewport) {
    *a_nextParam = 0;
    if (a_thread->ParamType(0) == GM_INT) {
        a_viewport = g_viewportManager->GetViewport(a_thread->ParamRef((*a_nextParam)++));
    } else {
        a_viewport = a_isSkyDefault ? g_viewportManager->m_sky : g_viewportManager->m_current;
    }
    return a_viewport != 0;
}

// A parameter that is known to be a string
static inline const char* GetStringParam(gmThread* a_thread, int a_index) {
    return *((gmStringObject*)GM_OBJECT(a_thread->ParamRef(a_index)));
}

static inline gmVariable& GetParam(gmThread* a_thread, int a_index) {
    return (a_thread->GetBottom() + a_thread->GetIntBase())[a_index];
}

// The pointer of a parameter that is known to be a user object
static inline void* GetUserParam(gmThread* a_thread, int a_index) {
    return ((gmUserObject*)GM_OBJECT(GetParam(a_thread, a_index).m_value.m_ref))->m_user;
}

// Gets a number parameter of the given type (false if it isn't a number)
static inline bool GetNumberParam(gmThread* a_thread, gmType a_type, int a_index, float* a_value) {
    if (a_type == GM_INT) {
        *a_value = (float)GetParam(a_thread, a_index).m_value.m_int;
        return true;
    }
    if (a_type == GM_FLOAT) {
        *a_value = GetParam(a_thread, a_index).m_value.m_float;
        return true;
    }
    return false;
}

static inline ViewportManager* GetViewportManager() {
    return g_viewportManager;
}

// 0x801102DC
// AddViewport(camera): adds a viewport that draws for the camera (an object or its name) and
// returns its index
int gmfViewportManagerAddViewport(gmThread* a_thread) {
    ViewportManager* const manager = GetViewportManager();
    if (manager != 0) {
        GameObject* object;
        if (a_thread->ParamType(0) == GM_GAMEOBJECT) {
            object = (GameObject*)a_thread->ParamUser_NoCheckTypeOrParam(0);
        } else if (a_thread->ParamType(0) == GM_STRING) {
            object = g_world->FindObject(GetStringParam(a_thread, 0));
        } else {
            return GM_EXCEPTION;
        }
        if (object != 0 && (object->m_typeFlags & TYPE_FLAG_CAMERA)) {
            Viewport* viewport = manager->AddViewport();
            if (viewport != 0) {
                viewport->PushCamera(static_cast<Camera*>(object), false, 0.0f);
                a_thread->PushInt(viewport->m_index);
                return GM_OK;
            }
        }
    }
    return GM_EXCEPTION;
}

// 0x801103E8
// SetSplitLayout([across], [split], [firstCount], [secondCount])
int gmfViewportManagerSetSplitLayout(gmThread* a_thread) {
    ViewportManager* manager = GetViewportManager();
    if (manager != 0) {
        int isAcross = a_thread->ParamInt(0, 1);
        float split = a_thread->ParamFloat(1, 0.5f);
        int firstCount = a_thread->ParamInt(2, 1);
        int secondCount = a_thread->ParamInt(3, 1);
        manager->SetSplitLayout(isAcross != 0, firstCount, secondCount, split);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8011054C
// SetScreenSafeSplits([across], [count], [edgeToEdge])
int gmfViewportManagerSetScreenSafeSplits(gmThread* a_thread) {
    ViewportManager* manager = GetViewportManager();
    if (manager != 0) {
        int isAcross = a_thread->ParamInt(0, 1);
        int count = a_thread->ParamInt(1, 1);
        int isEdgeToEdge = a_thread->ParamInt(2, 0);
        manager->SetScreenSafeSplits(isAcross ? true : false, count, isEdgeToEdge ? true : false);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x80110654
// MaximiseViewport([index])
int gmfViewportManagerMaximiseViewport(gmThread* a_thread) {
    ViewportManager* manager = GetViewportManager();
    if (manager != 0) {
        int index = a_thread->ParamInt(0, 0);
        manager->MaximiseViewport(index);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801106CC
// RestoreViewports()
int gmfViewportManagerRestoreViewports(gmThread* a_thread) {
    ViewportManager* manager = GetViewportManager();
    if (manager != 0) {
        manager->RestoreViewports();
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x80110704
// CameraGet([viewport]): the camera the viewport draws for
int gmfCameraGet(gmThread* a_thread) {
    int nextParam;
    Viewport* viewport;
    if (!GetViewportParam(a_thread, &nextParam, false, viewport)) {
        return GM_EXCEPTION;
    }
    Camera* camera = viewport->GetCamera();
    if (camera != 0) {
        IScript* script = camera->m_script;
        a_thread->PushUser(script->GetUserObject());
    }
    return GM_OK;
}

// 0x8011087C
// CameraPush([viewport], camera, [replace], [time], [reset]): puts the camera on the viewport's
// stack, going over from the last one in time seconds. With replace and reset the last one is also
// put back where it started.
int gmfCameraPush(gmThread* a_thread) {
    int nextParam;
    Viewport* viewport;
    if (!GetViewportParam(a_thread, &nextParam, false, viewport)) {
        return GM_EXCEPTION;
    }
    if (a_thread->GetNumParams() < nextParam + 1) {
        return GM_EXCEPTION;
    }
    if (a_thread->ParamType(nextParam) != GM_GAMEOBJECT) {
        return GM_EXCEPTION;
    }
    GameObject* object = (GameObject*)a_thread->ParamUser_NoCheckTypeOrParam(nextParam);
    int isReplacing = a_thread->ParamInt(nextParam + 1, 0);
    float time = a_thread->ParamFloat(nextParam + 2, 0.0f);
    int isReset = a_thread->ParamInt(nextParam + 3, 0);
    if (object != 0 && (object->m_typeFlags & TYPE_FLAG_CAMERA)) {
        Camera* camera = static_cast<Camera*>(object);
        Camera* last = viewport->GetCamera();
        if (viewport->PushCamera(camera, isReplacing != 0, time)) {
            if (isReplacing != 0 && isReset != 0 && last != 0) {
                last->Restore();
            }
            return GM_OK;
        }
    }
    return GM_EXCEPTION;
}

// 0x80110B0C
// CameraPushSafe([viewport], name, [replace], [time], [reset]): the same, for the camera with that
// name, which is put back where it started first
int gmfCameraPushSafe(gmThread* a_thread) {
    int nextParam;
    Viewport* viewport;
    if (!GetViewportParam(a_thread, &nextParam, false, viewport)) {
        return GM_EXCEPTION;
    }
    if (a_thread->ParamType(nextParam) != GM_STRING) {
        return GM_EXCEPTION;
    }
    const char* name = GetStringParam(a_thread, nextParam);
    int isReplacing = a_thread->ParamInt(nextParam + 1, 0);
    float time = a_thread->ParamFloat(nextParam + 2, 0.0f);
    int isReset = a_thread->ParamInt(nextParam + 3, 0);
    GameObject* object = g_world->FindObject(name);
    if (object != 0 && (object->m_typeFlags & TYPE_FLAG_CAMERA)) {
        Camera* camera = static_cast<Camera*>(object);
        Camera* last = viewport->GetCamera();
        camera->Restore();
        if (viewport->PushCamera(camera, isReplacing != 0, time)) {
            if (isReplacing != 0 && isReset != 0 && last != 0) {
                last->Restore();
            }
            return GM_OK;
        }
    }
    return GM_EXCEPTION;
}

// 0x80110DA4
// CameraPop([viewport], [time]): goes back to the camera before the top one in time seconds
int gmfCameraPop(gmThread* a_thread) {
    int nextParam;
    Viewport* viewport;
    if (!GetViewportParam(a_thread, &nextParam, false, viewport)) {
        return GM_EXCEPTION;
    }
    viewport->CameraPop(a_thread->ParamFloat(nextParam, 0.0f));
    return GM_OK;
}

// 0x80110EB4
// ResetCameraStack([viewport]): takes all the cameras off the stack
int gmfResetCameraStack(gmThread* a_thread) {
    int nextParam;
    Viewport* viewport;
    if (!GetViewportParam(a_thread, &nextParam, false, viewport)) {
        return GM_EXCEPTION;
    }
    viewport->ResetCameraStack();
    return GM_OK;
}

// 0x80110FF0
// FadeIn([viewport], [time]): fades the viewport's fade away in time seconds (the sky's viewport if
// none is given). Returns the fade, which scripts can wait on.
int gmfFadeIn(gmThread* a_thread) {
    int nextParam;
    Viewport* viewport;
    if (!GetViewportParam(a_thread, &nextParam, true, viewport)) {
        return GM_EXCEPTION;
    }
    float time = a_thread->ParamFloat(nextParam, 0.0f);
    FadeIn(viewport, 0, time);
    Signal* fade = viewport->m_fade;
    a_thread->PushUser(fade != 0 ? fade->GetUserObject() : 0);
    return GM_OK;
}

// 0x80111174
// FadeOut([viewport], [time], [color], [alpha]): fades the viewport (the sky's if none is given) to
// the color, a vector of 0 to 255 (black if none is given), and alpha, also 0 to 255, in time
// seconds. Returns the fade, which scripts can wait on.
int gmfFadeOut(gmThread* a_thread) {
    int nextParam;
    Viewport* viewport;
    if (!GetViewportParam(a_thread, &nextParam, true, viewport)) {
        return GM_EXCEPTION;
    }
    float time = a_thread->ParamFloat(nextParam, 0.0f);
    RwRGBAReal color;
    color.red = 0.0f;
    color.green = 0.0f;
    color.blue = 0.0f;
    color.alpha = 1.0f;
    if (a_thread->GetNumParams() > nextParam + 1) {
        if ((a_thread->GetBottom() + a_thread->GetIntBase())[nextParam + 1].m_type != GM_VECTOR3) {
            return GM_EXCEPTION;
        }
        Vector3* rgb = (Vector3*)GetUserParam(a_thread, nextParam + 1);
        SetColor(&color, 1.0f / 255.0f * rgb->x, 1.0f / 255.0f * rgb->y, 1.0f / 255.0f * rgb->z, 1.0f);
    }
    if (a_thread->GetNumParams() > nextParam + 2) {
        float alpha = 255.0f;
        gmType type = (a_thread->GetBottom() + a_thread->GetIntBase())[nextParam + 2].m_type;
        if (GetNumberParam(a_thread, type, nextParam + 2, &alpha)) {
            color.alpha = alpha * (1.0f / 255.0f);
        }
    }
    FadeViewportTo(viewport, time, &color, 0);
    Signal* fade = viewport->m_fade;
    a_thread->PushUser(fade != 0 ? fade->GetUserObject() : 0);
    return GM_OK;
}

// ViewportManager's script functions, and the global ones of the cameras and fades
gmFunctionEntry s_viewportManagerLib[] = {
    {"AddViewport", gmfViewportManagerAddViewport},
    {"SetSplitLayout", gmfViewportManagerSetSplitLayout},
    {"SetScreenSafeSplits", gmfViewportManagerSetScreenSafeSplits},
    {"MaximiseViewport", gmfViewportManagerMaximiseViewport},
    {"RestoreViewports", gmfViewportManagerRestoreViewports},
};

gmFunctionEntry s_cameraStackLib[] = {
    {"CameraGet", gmfCameraGet},
    {"CameraPush", gmfCameraPush},
    {"CameraPushSafe", gmfCameraPushSafe},
    {"CameraPop", gmfCameraPop},
    {"ResetCameraStack", gmfResetCameraStack},
    {"FadeIn", gmfFadeIn},
    {"FadeOut", gmfFadeOut},
};

// 0x80111438
// Adds the script functions of the viewports, the cameras and the fades
void BindCameraStackLib(gmMachine* a_machine) {
    a_machine->RegisterLibrary(s_cameraStackLib, ARRAY_SIZE(s_cameraStackLib), NULL);
    a_machine->RegisterLibrary(s_viewportManagerLib, ARRAY_SIZE(s_viewportManagerLib), "ViewportManager");
}

// 0x80111494
// Fades the viewport's fade away: from the color it has now to the same color with no alpha
void FadeIn(Viewport* a_viewport, int a_priority, float a_time) {
    RwRGBAReal color;
    color.red = 0.0f;
    color.green = 0.0f;
    color.blue = 0.0f;
    color.alpha = 0.0f;
    if (GetViewportFadeColor(a_viewport, &color)) {
        color.alpha = 0.0f;
    }
    FadeViewportTo(a_viewport, a_time, &color, a_priority);
}
