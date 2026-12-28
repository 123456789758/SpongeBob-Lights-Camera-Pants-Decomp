#ifndef ENGINE_RENDERSYSTEM_H
#define ENGINE_RENDERSYSTEM_H

// The file name is made up (the original's isn't known).
// The screen. The names are made up; unknown things keep their address names.

#include "engine/camera/Camera.h"
#include "engine/math/RwVector2d.h"
#include "engine/camera/RwCameraView.h"

// RenderWare (only the parts used)
struct RwFrame;
struct RwRaster;
class Camera;

// The game's viewports, and the list of them (Viewport.h)
class Viewport;
class ViewportManager;

// The rasters drawn into, their aspect ratios and the viewports on them
class RenderSystem {
public:
    RenderSystem();
    virtual ~RenderSystem();
    // Makes the rasters (a depth of -1 for none) and the viewport list
    bool Create(int a_width, int a_height, int a_depth, int a_zDepth, int a_type, int a_zType);
    bool Destroy();
    // A new camera drawing into the rasters
    RwCamera* CreateCamera();

    // The aspect ratio things are seen at
    float GetDisplayAspect() { return m_aspect * m_pixelRatio; }
    float GetAspect() const { return m_aspect; }
    float GetPixelRatio() const { return m_pixelRatio; }
    RwRaster* GetRaster() const { return m_raster; }
    RwRaster* GetDepthRaster() const { return m_depthRaster; }

    /* 0x04 */ RwRaster* m_raster;  // color
    /* 0x08 */ RwRaster* m_depthRaster;  // depth
    /* 0x0C */ float m_aspect;      // width / height
    /* 0x10 */ float m_pixelRatio;     // the pixels' aspect ratio
    /* 0x14 */ bool m_isTexture;      // drawn into a texture (its pixels are square)
    /* 0x18 */ ViewportManager* m_viewports;
};

// The screen
extern RenderSystem* g_renderSystem;

#endif
