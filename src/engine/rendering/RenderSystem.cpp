// The file name is made up (the original's isn't known).
// The screen: the rasters the game draws into, their aspect ratios, the viewports on them, and
// cameras drawing into them. The names are made up; unknown things keep their address names.
#include "game/rendering/Viewport.h"

extern "C" {
RwRaster* RwRasterCreate(int width, int height, int depth, int flags);
bool RwRasterDestroy(RwRaster* raster);
RwCamera* RwCameraCreate();
RwFrame* RwFrameCreate();
void _rwObjectHasFrameSetFrame(void* object, RwFrame* frame);
RwCamera* RwCameraSetProjection(RwCamera* camera, int projection);
RwCamera* RwCameraBeginUpdate(RwCamera* camera);
RwCamera* RwCameraEndUpdate(RwCamera* camera);
}

// The start of RenderWare's engine globals
struct EngineGlobals {
    /* 0x00 */ int unk0[8];  // part of RenderWare's struct, not used here
    /* 0x20 */ bool (*m_setRenderState)(int state, int value);
};
extern "C" EngineGlobals* RwEngineInstance;

// The aspect ratio the screen is shown at
float g_displayAspect = 1.263f;

// 0x800633E8
RenderSystem::RenderSystem() {
    m_raster = 0;
    m_depthRaster = 0;
    m_aspect = 1.0f;
    m_pixelRatio = 1.0f;
    m_isTexture = false;
    m_viewports = 0;
}

// 0x80063418
RenderSystem::~RenderSystem() {
    Destroy();
}

// 0x80063474
bool RenderSystem::Create(int a_width, int a_height, int a_depth, int a_zDepth, int a_type, int a_zType) {
    Destroy();
    if (a_depth != -1) {
        m_raster = RwRasterCreate(a_width, a_height, a_depth, a_type);
        if (m_raster == 0) {
            return false;
        }
    }
    if (a_zDepth != -1) {
        m_depthRaster = RwRasterCreate(a_width, a_height, a_zDepth, a_zType);
        if (m_depthRaster == 0) {
            return false;
        }
    }
    m_isTexture = false;
    // Z buffer or texture rasters
    if (a_type & 5) {
        m_isTexture = true;
    }
    m_aspect = (float)a_width / (float)a_height;
    m_pixelRatio = (m_isTexture ? 1.0f : g_displayAspect) / m_aspect;
    m_viewports = new ViewportManager(this);
    return true;
}

// 0x800635B8
bool RenderSystem::Destroy() {
    if (m_raster != 0) {
        RwRasterDestroy(m_raster);
        m_raster = 0;
    }
    if (m_depthRaster != 0) {
        RwRasterDestroy(m_depthRaster);
        m_depthRaster = 0;
    }
    if (m_viewports != 0) {
        delete m_viewports;
        m_viewports = 0;
    }
    return true;
}

// 0x80063630
RwCamera* RenderSystem::CreateCamera() {
    RwCamera* camera = RwCameraCreate();
    if (camera != 0) {
        _rwObjectHasFrameSetFrame(camera, RwFrameCreate());
        camera->frameBuffer = m_raster;
        camera->zBuffer = m_depthRaster;
        RwCameraSetProjection(camera, 1);  // perspective
        RwCameraBeginUpdate(camera);
        RwEngineInstance->m_setRenderState(20, 1);  // cull mode: none
        RwCameraEndUpdate(camera);
        return camera;
    }
    return 0;
}
