// The file name is made up (the original's isn't known).
// SBHUDisplayModule, the HUD: a display module drawn over the game with a parallel camera and three
// lights of its own, with the splits layout, the overlay and a flashing message in demos.
// SBHUDisplayModule is real (a script global); the other names are made up.
#include "game/ui/SBHUDisplayModule.h"
#include "game/ui/widgets/TextureWidget.h"
#include "game/menus/SBLoadingModule.h"
#include "game/ui/widgets/TextWidget.h"
#include "game/ui/OverlayLayout.h"
#include "game/rendering/Viewport.h"
#include "game/system/SBGame.h"
#include "game/util/RenderMatrix.h"
#include "game/rendering/WorldRenderer.h"
#include "game/UnlockIds.h"
#include "game/rendering/PrimitivePasses.h"
#include "engine/sound/StringArray.h"
#include "engine/system/GameLoop.h"
#include "engine/files/ResourceSystem.h"
#include "engine/text/TextRenderer.h"
#include "engine/rendering/RwRaster.h"
#include "engine/world/RpLight.h"
#include <math.h>
#include <string.h>

struct RpWorld;
extern "C" {
RpLight* RpLightCreate(int type);
bool RpLightDestroy(RpLight* light);
RpLight* RpLightSetColor(RpLight* light, const RwRGBAReal* color);
void _rwObjectHasFrameSetFrame(void* object, RwFrame* frame);
RwMatrixTag* RwMatrixRotate(RwMatrixTag* m, const RwV3d* axis, float angle, int combine);
RwMatrixTag* RwMatrixOrthoNormalize(RwMatrixTag* out, const RwMatrixTag* in);
RwFrame* RwFrameUpdateObjects(RwFrame* frame);
RwCamera* RwCameraCreate();
bool RwCameraDestroy(RwCamera* camera);
RwCamera* RwCameraSetProjection(RwCamera* camera, int projection);
RwCamera* RwCameraSetNearClipPlane(RwCamera* camera, float distance);
RwCamera* RwCameraSetFarClipPlane(RwCamera* camera, float distance);
RwCamera* RwCameraSetViewWindow(RwCamera* camera, const RwV2d* window);
RwCamera* RwCameraClear(RwCamera* camera, const RwRGBA* color, int mode);
RpWorld* RpWorldAddCamera(RpWorld* world, RwCamera* camera);
RpWorld* RpWorldRemoveCamera(RpWorld* world, RwCamera* camera);
// Platform.cpp (it has no header; both are stubs there, taking nothing)
void fn_800A14A4();
void fn_800A149C(RwCamera* camera);
}

// Where the line from a_start to a_end crosses the other one (a_fraction: how far along that one)
bool SegmentHitsBox(const Vector3Inline* a_start, const Vector3Inline* a_end, const Vector3Inline* a_otherStart,
                    const Vector3Inline* a_otherEnd, float* a_fraction);

// GameLoop.cpp
extern RwCamera* g_rwCamera;
// SBDisplayModuleLib.cpp
extern bool g_messagesOn;
// RenderSystem.cpp
extern float g_displayAspect;

// The HUD that has started, and the one to use while a game screen is made
SBHUDisplayModule* g_startedHUD;
SBHUDisplayModule* g_pendingHUD;

// The limits of a point pulled into the view
#pragma push
#pragma explicit_zero_data on
float g_minSafeX = 0.0f;
float g_maxSafeX = 1.0f;
float g_minSafeY = 0.0f;
float g_maxSafeY = 1.0f;
#pragma pop

// The renderer's pass for the world's immediate-mode drawing
static inline WorldPrimitivePass* GetPass3D() {
    return ((WorldPrimitivePass**)GetWorldRenderer()->m_passes.m_data)[6];
}

// a_angle is in degrees
static inline void RotateAboutAxis(RwMatrixTag* a_matrix, float a_x, float a_y, float a_z, float a_angle,
                                   int a_combine) {
    RwV3d axis;
    axis.x = a_x;
    axis.y = a_y;
    axis.z = a_z;
    RwMatrixRotate(a_matrix, &axis, a_angle, a_combine);
}

// The renderer's stack of light sets
static inline void PushLights(WorldRenderer* a_renderer, const LightSet& a_lights) {
    if (a_renderer->m_lightSetLock == 0) {
        a_renderer->m_lightSets.Add(a_lights);
    }
}
static inline void PopLights(WorldRenderer* a_renderer) {
    if (a_renderer->m_lightSetLock == 0 && a_renderer->m_lightSets.m_size > 1) {
        a_renderer->m_lightSets.m_size--;
    }
}

static inline LightManager* GetLights()
{
    LightManager* lights = &GetWorldRenderer()->m_lights;
    return lights;
}

// Returns the ambient light's slot in use before
static inline unsigned char SwapAmbientLight(LightManager* a_lights, unsigned char a_slot)
{
    unsigned char old = a_lights->m_ambientSlot;
    a_lights->SetAmbientLight(a_slot);
    return old;
}

// 0x801F65A4
SBHUDisplayModule::SBHUDisplayModule() {
    m_isStarted = false;
    m_camera = 0;
    m_viewHeight = 0.0f;
    m_viewWidth = 0.0f;
    m_viewY = 0.0f;
    m_viewX = 0.0f;
    m_screenHeight = 0.0f;
    m_screenWidth = 0.0f;
    m_resolution.x = m_viewWidth;
    m_resolution.y = m_viewHeight;
    g_messagesOn = true;
    m_demoLayout = 0;
    m_topLayout = 0;
    m_splitsLayout = 0;
    m_lightSet.m_all = -1;
    m_fillLight = 0;
    m_keyLight = 0;
    m_ambientLight = 0;
    m_fillLightSlot = 0xFF;
    m_keyLightSlot = 0xFF;
    m_ambientLightSlot = 0xFF;
}

// 0x801F6660
SBHUDisplayModule::~SBHUDisplayModule() {
    if (this == g_pendingHUD) {
        g_pendingHUD = 0;
    }
}

// 0x801F66E8
SBHUDisplayModule* GetHUD() {
    if (g_pendingHUD != 0) {
        return g_pendingHUD;
    }
    ModuleList* game = GetScreen(g_activeScreen);
    if (game != 0) {
        return (SBHUDisplayModule*)game->GetModule("HUD");
    }
    return 0;
}

// 0x801F673C
bool SBHUDisplayModule::Update(float a_dt) {
    if (!SBDisplayModule::Update(a_dt)) {
        return false;
    }
    if (m_topLayout != 0) {
        m_topLayout->Update(a_dt);
    }
    if (m_splitsLayout != 0) {
        m_splitsLayout->Update(a_dt);
    }
    return m_overlay->Update(a_dt);
}

static inline void TranslateMatrix(RenderMatrix& a_matrix, float a_x, float a_y, float a_z)
{
    a_matrix.m_matrix.pos.x += a_x;
    a_matrix.m_matrix.pos.y += a_y;
    a_matrix.m_matrix.pos.z += a_z;
}

// 0x801F67DC
// Only draws in the sky viewport's pass
bool SBHUDisplayModule::Draw(float a_dt) {
    if (m_camera != 0 && Viewport::IsSkyIndex(g_drawingViewport->m_index)) {
        static RenderMatrix s_matrix;
        Vector2 size(m_viewWidth, m_viewHeight);
        s_matrix.SetIdentity();
        s_matrix.m_matrix.right.x = size.x;
        s_matrix.m_matrix.up.y = size.y;
        s_matrix.m_matrix.at.z = size.y;
        TranslateMatrix(s_matrix, m_viewX, m_viewY, 500.0f);
        fn_800A14A4();
        fn_800A149C(m_camera);
        RwRGBA color = {0, 0, 0, 0};
        // RenderWare's clear flags: the depth buffer only
        RwCameraClear(m_camera, &color, 2);
        DrawLayout(m_splitsLayout, &s_matrix.m_matrix);
        DrawLayout(m_activeLayout, &s_matrix.m_matrix);
        DrawLayout(m_topLayout, &s_matrix.m_matrix);
        DrawLayout(m_overlay, &s_matrix.m_matrix);
        if (IsDemoRunning(false)) {
            if (m_demoLayout == 0) {
                CreateDemoMessage();
            }
            m_demoFlashTime += a_dt;
            if (m_demoFlashTime >= 1.0f) {
                m_demoFlashTime -= 1.0f;
            }
            if (m_demoFlashTime < 0.5f) {
                DrawLayout(m_demoLayout, &s_matrix.m_matrix);
            }
        }
        fn_800A14A4();
        fn_800A149C(g_rwCamera);
    }
    return true;
}

// 0x801F69D8
// Draws it with the HUD's camera and lights, if it has anything to show
void SBHUDisplayModule::DrawLayout(DisplayLayout* a_layout, RwMatrixTag* a_matrix) {
    if (a_layout != 0 && a_layout->m_visible && a_layout->GetVisibleWidgetCount() > 0) {
        SetTextCamera(m_camera);
        LightManager* lights = GetLights();
        unsigned char ambient = SwapAmbientLight(lights, m_ambientLightSlot);
        PushLights(GetWorldRenderer(), m_lightSet);
        GetWorldRenderer()->m_lightSetLock++;
        GetWorldRenderer()->BeginFrame(m_camera, -1);
        WorldPrimitivePass* pass = GetPass3D();
        pass->QueueRenderState(6, 1);
        pass->QueueRenderState(8, 0);
        pass->QueueRenderState(0x1D, 5);
        pass->QueueRenderState(0x1E, 2);
        pass->QueueRenderState(9, 2);
        pass->QueueRenderState(10, 5);
        pass->QueueRenderState(11, 6);
        pass->QueueRenderState(12, 1);
        pass->QueueRenderState(0x14, 1);
        a_layout->Draw(a_matrix);
        GetWorldRenderer()->EndFrame();
        GetWorldRenderer()->m_lightSetLock--;
        PopLights(GetWorldRenderer());
        lights->SetAmbientLight(ambient);
        DrawText(true);
    }
}

// 0x801F6BBC
// Makes the camera, the splits layout, the overlay and the lights
bool SBHUDisplayModule::Start() {
    if (!SBDisplayModule::Start()) {
        return false;
    }
    if (!CreateCamera()) {
        return false;
    }
    SetViewArea(0.844f, 0.808f);
    m_isStarted = true;
    g_startedHUD = this;
    if (m_screenWidth == 0.0f) {
        SetViewArea(0.844f, 0.808f);
    }
    m_splitsLayout = new DisplayLayout("SplitsLayout");
    if (m_splitsLayout != 0 && m_splitsLayout->Init()) {
        m_splitsLayout->m_displayModule = this;
        m_splitsLayout->m_visible = true;
    }
    m_overlay = new OverlayLayout("Overlay");
    m_overlay->m_displayModule = this;
    m_overlay->Init();
    m_overlay->fn_vt14(true);
    LightManager* lights = GetLights();
    if (lights != 0) {
        m_ambientLight = RpLightCreate(2);
        m_keyLight = RpLightCreate(1);
        RwFrame* frame = RwFrameCreate();
        _rwObjectHasFrameSetFrame(m_keyLight, frame);
        RwMatrixTag matrix;
        RotateAboutAxis(&matrix, 0.0f, 1.0f, 0.0f, 30.0f, 0);
        RotateAboutAxis(&matrix, 1.0f, 0.0f, 0.0f, -40.0f, 2);
        RwFrameTransform(frame, &matrix, 0);
        m_fillLight = RpLightCreate(1);
        frame = RwFrameCreate();
        _rwObjectHasFrameSetFrame(m_fillLight, frame);
        RotateAboutAxis(&matrix, 0.0f, 1.0f, 0.0f, -10.0f, 0);
        RotateAboutAxis(&matrix, 1.0f, 0.0f, 0.0f, 50.0f, 2);
        RwFrameTransform(frame, &matrix, 0);
        m_ambientLightSlot = lights->AddLight(m_ambientLight, 0);
        m_keyLightSlot = lights->AddLight(m_keyLight, 0);
        m_fillLightSlot = lights->AddLight(m_fillLight, 0);
        RwRGBAReal ambient;
        ambient.red = 0.3f;
        ambient.green = 0.4f;
        ambient.blue = 0.4f;
        ambient.alpha = 1.0f;
        RpLightSetColor(m_ambientLight, &ambient);
        RwRGBAReal key;
        key.red = 0.8f;
        key.green = 0.7f;
        key.blue = 0.05f;
        key.alpha = 1.0f;
        RpLightSetColor(m_keyLight, &key);
        RwRGBAReal fill;
        fill.red = 0.8f;
        fill.green = 0.3f;
        fill.blue = 0.8f;
        fill.alpha = 1.0f;
        RpLightSetColor(m_fillLight, &fill);
        m_lightSet.m_all = -1;
        m_lightSet.m_slots[0] = m_keyLightSlot;
        m_lightSet.m_slots[1] = m_fillLightSlot;
    }
    return SBDisplayModule::Start();
}

// 0x801F6F68
bool SBHUDisplayModule::Stop() {
    if (m_overlay != 0) {
        m_overlay->Release();
        if (m_overlay != 0) {
            delete m_overlay;
            m_overlay = 0;
        }
    }
    if (m_splitsLayout != 0) {
        m_splitsLayout->Release();
        if (m_splitsLayout != 0) {
            delete m_splitsLayout;
            m_splitsLayout = 0;
        }
    }
    if (m_demoLayout != 0) {
        m_demoLayout->Release();
        if (m_demoLayout != 0) {
            delete m_demoLayout;
            m_demoLayout = 0;
        }
    }
    DestroyCamera();
    LightManager* lights = GetLights();
    if (lights != 0) {
        if (m_fillLightSlot != 0xFF) {
            lights->RemoveLight(m_fillLightSlot);
            m_fillLightSlot = 0xFF;
        }
        if (m_keyLightSlot != 0xFF) {
            lights->RemoveLight(m_keyLightSlot);
            m_keyLightSlot = 0xFF;
        }
        if (m_ambientLightSlot != 0xFF) {
            lights->RemoveLight(m_ambientLightSlot);
            m_ambientLightSlot = 0xFF;
        }
    }
    if (m_ambientLight != 0) {
        RpLightDestroy(m_ambientLight);
        m_ambientLight = 0;
    }
    if (m_fillLight != 0) {
        RwFrame* frame = static_cast<RwFrame*>(m_fillLight->object.object.parent);
        _rwObjectHasFrameSetFrame(m_fillLight, 0);
        RpLightDestroy(m_fillLight);
        m_fillLight = 0;
        RwFrameDestroy(frame);
    }
    if (m_keyLight != 0) {
        RwFrame* frame = static_cast<RwFrame*>(m_keyLight->object.object.parent);
        _rwObjectHasFrameSetFrame(m_keyLight, 0);
        RpLightDestroy(m_keyLight);
        m_keyLight = 0;
        RwFrameDestroy(frame);
    }
    m_isStarted = false;
    g_startedHUD = 0;
    return SBDisplayModule::Stop();
}

// 0x801F7164
// A parallel camera, looking flat at the screen
bool SBHUDisplayModule::CreateCamera() {
    if ((m_camera = RwCameraCreate()) == 0) {
        return false;
    }
    _rwObjectHasFrameSetFrame(m_camera, RwFrameCreate());
    m_camera->frameBuffer = g_renderSystem->m_raster;
    m_camera->zBuffer = g_renderSystem->m_depthRaster;
    if (m_camera->object.object.parent != 0 && m_camera->frameBuffer != 0) {
        RwCameraSetProjection(m_camera, 2);
        RwCameraSetNearClipPlane(m_camera, 1.0f);
        RwCameraSetFarClipPlane(m_camera, 1000.0f);
        RwMatrixTag* matrix = &static_cast<RwFrame*>(m_camera->object.object.parent)->modelling;
        matrix->at.z = 1.0f;
        matrix->up.y = 1.0f;
        matrix->right.x = 1.0f;
        matrix->up.x = 0.0f;
        matrix->right.z = 0.0f;
        matrix->right.y = 0.0f;
        matrix->at.y = 0.0f;
        matrix->at.x = 0.0f;
        matrix->up.z = 0.0f;
        matrix->pos.z = 0.0f;
        matrix->pos.y = 0.0f;
        matrix->pos.x = 0.0f;
        matrix->flags |= MATRIX_IDENTITY | MATRIX_UNIT_AXES | MATRIX_ORTHOGONAL_AXES;
        RwV2d window;
        window.x = m_camera->frameBuffer->width;
        window.y = m_camera->frameBuffer->height;
        window.x *= 0.5f;
        window.y *= 0.5f;
        RwCameraSetViewWindow(m_camera, &window);
        matrix->pos.x = window.x;
        matrix->pos.y = window.y;
        matrix->pos.z = 0.0f;
        matrix->up.y = -1.0f;
        matrix->right.x = -1.0f;
        RwMatrixOrthoNormalize(matrix, matrix);
        RwFrameUpdateObjects(static_cast<RwFrame*>(m_camera->object.object.parent));
        RpWorldAddCamera(GetWorldRenderer()->m_world, m_camera);
    } else {
        RwCameraDestroy(m_camera);
        return false;
    }
    return true;
}

// 0x801F7330
void SBHUDisplayModule::DestroyCamera() {
    if (m_camera != 0) {
        RpWorld* world = GetWorldRenderer()->m_world;
        RpWorldRemoveCamera(world, m_camera);
        RwFrame* frame = static_cast<RwFrame*>(m_camera->object.object.parent);
        if (frame != 0) {
            _rwObjectHasFrameSetFrame(m_camera, 0);
            RwFrameDestroy(frame);
        }
        m_camera->frameBuffer = 0;
        m_camera->zBuffer = 0;
        RwCameraDestroy(m_camera);
        m_camera = 0;
    }
}

// 0x801F73C0
// Centred
void SBHUDisplayModule::SetViewArea(float a_width, float a_height) {
    float margin = 0.5f * (1.0f - a_width);
    m_screenWidth = g_renderSystem->m_raster->width;
    m_screenHeight = g_renderSystem->m_raster->height;
    m_viewX = ceil(margin * m_screenWidth);
    m_viewWidth = ceil(a_width * m_screenWidth);
    m_viewY = floor(0.5f * (1.0f - a_height) * m_screenHeight);
    m_viewHeight = floor(a_height * m_screenHeight);
    m_resolution.x = m_viewWidth;
    m_resolution.y = m_viewHeight;
}

// 0x801F74E0
void SBHUDisplayModule::GetViewArea(float* a_x, float* a_y, float* a_width, float* a_height) {
    *a_x = m_viewX;
    *a_y = m_viewY;
    *a_width = m_viewWidth;
    *a_height = m_viewHeight;
}

// 0x801F7504
void SBHUDisplayModule::GetScreenSize(float* a_width, float* a_height) {
    *a_width = m_screenWidth;
    *a_height = m_screenHeight;
}

// 0x801F7518
void ClampToScreenSafe(float a_margin, float* a_x, float* a_y) {
    Vector3Inline middle(0.5f, 0.5f, 0.0f);
    Vector3Inline corner(0.5f - a_margin, 0.5f - a_margin, 0.5f);
    Vector3Inline towards(0.5f, 0.5f, 0.0f);
    Vector3Inline point(*a_x, *a_y, 0.0f);
    float fraction = 0.0f;
    if (SegmentHitsBox(&middle, &corner, &point, &towards, &fraction)) {
        *a_x = Clamp(point.x + fraction * (towards.x - point.x), g_minSafeX, g_maxSafeX);
        *a_y = Clamp(point.y + fraction * (towards.y - point.y), g_minSafeY, g_maxSafeY);
    }
}

// 0x801F762C
bool SBHUDisplayModule::SwitchLayout(const String& a_name, bool a_direct) {
    if (a_direct) {
        return SBDisplayModule::SetActiveLayout(a_name);
    }
    return SetActiveLayout(a_name);
}

// 0x801F7668
bool SBHUDisplayModule::SetActiveLayout(const String& a_name) {
    ModuleList* game = GetScreen(g_activeScreen);
    if (game != 0) {
        SBLoadingModule* loading = (SBLoadingModule*)game->GetModule("SBLoadingModule");
        if (loading != 0 && !loading->IsFadedOut()) {
            loading->m_pendingLayouts.Add(String(a_name.m_chars));
            return true;
        }
    }
    return SBDisplayModule::SetActiveLayout(a_name);
}

// 0x801F774C
void SBHUDisplayModule::CreateDemoMessage() {
    if (m_demoLayout == 0) {
        m_demoLayout = new DisplayLayout("DemoLayout");
        if (m_demoLayout != 0) {
            m_demoLayout->m_displayModule = this;
            Widget* widget = m_demoLayout->AddWidget("demo_message", WT_TEXT, -1);
            if (widget != 0) {
                widget->m_useLayout = false;
                TextWidget* message = (TextWidget*)widget;
                message->SetTextId("999-600");
                message->SetPosition(0.5f, 0.8f, 0.0f, 3);
                message->m_justify = JT_TOP_CENTER;
                message->SetFont("sbspongeboy.fon");
                message->SetVisible(true);
            }
            m_demoLayout->m_visible = true;
        }
        m_demoFlashTime = 0.0f;
    }
}

// Dummy, not in the game: the linker stripped whatever used this string. What it did is unknown.
static const char* dummy() {
    return "999-602";
}

// 0x801F78F0
bool SBHUDisplayModule::IsHUD() {
    return true;
}

// 0x801F78F8
float SBHUDisplayModule::GetScreenAspect() {
    if (g_renderSystem->m_isTexture) {
        return 1.0f;
    }
    return g_displayAspect;
}

// 0x801F7918
bool SBHUDisplayModule::UsesWidgetDepth() {
    return true;
}
