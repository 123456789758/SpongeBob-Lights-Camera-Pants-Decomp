#ifndef GAME_VIEWPORT_H
#define GAME_VIEWPORT_H
// The file name is made up (the original's isn't known).
// The viewports (Viewport.cpp): each one draws the world for a camera on its own part of the
// screen (in RenderSystem.h), and can fade to a color. ViewportManager (the name of its script
// table) and the script functions' names are real (scripts); the other names are made up, and
// unknown things keep their address names.

#include "engine/objects/GameObject.h"
#include "engine/camera/Camera.h"
#include "engine/rendering/RenderSystem.h"
#include "engine/physics/Transform.h"
#include "engine/physics/CollisionMeshData.h"
#include "engine/files/ResourceSystem.h"
#include "engine/rendering/RwRaster.h"

class gmMachine;
class gmThread;

struct RwRect {
    /* 0x00 */ int x;
    /* 0x04 */ int y;
    /* 0x08 */ int w;
    /* 0x0C */ int h;
};

// The fade over a viewport. It signals "FADE" when it gets there.
class ViewportFade : public Signal {
public:
    // The color it has now
    void GetColor(RwRGBAReal* a_color) const {
        float fraction = m_fraction;
        a_color->red = fraction * (m_to.red - m_from.red) + m_from.red;
        a_color->green = fraction * (m_to.green - m_from.green) + m_from.green;
        a_color->blue = fraction * (m_to.blue - m_from.blue) + m_from.blue;
        a_color->alpha = fraction * (m_to.alpha - m_from.alpha) + m_from.alpha;
    }

    /* 0x10 */ RwRGBAReal m_from;
    /* 0x20 */ RwRGBAReal m_to;
    // 1 over the seconds it takes; 0 when it's there
    /* 0x30 */ float m_speed;
    // How far it has got, 0 to 1
    /* 0x34 */ float m_fraction;
    // A new fade only takes over if its number is this or lower
    /* 0x38 */ int m_priority;
};

// A viewport's part of the screen: where it is, how high and how wide, as fractions of it
struct ViewportRect {
    ViewportRect() { m_x = m_y = m_height = m_width = 0.0f; }
    void SetPosition(float a_left, float a_top) {
        m_x = a_left;
        m_y = a_top;
    }
    void SetSize(float a_height, float a_width) {
        m_height = a_height;
        m_width = a_width;
    }
    /* 0x00 */ float m_x;
    /* 0x04 */ float m_y;
    /* 0x08 */ float m_height;
    /* 0x0C */ float m_width;
};

// The part of the screen a maximised viewport had before: here the width comes first
struct SavedViewportRect {
    SavedViewportRect() { m_x = m_y = m_width = m_height = 0.0f; }
    void SetPosition(float a_left, float a_top) {
        m_x = a_left;
        m_y = a_top;
    }
    void SetSize(float a_width, float a_height) {
        m_width = a_width;
        m_height = a_height;
    }
    /* 0x00 */ float m_x;
    /* 0x04 */ float m_y;
    /* 0x08 */ float m_width;
    /* 0x0C */ float m_height;
};

// A transform that starts as the identity
struct ViewportMatrix : public Transform {
    ViewportMatrix() { Reset(); }
    void Reset() {
        Set(1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f);
        SetFlags(0);
    }
    // Sets it: the x of each of right, up, at and position, then the y, then the z
    void Set(float a_rightX, float a_upX, float a_atX, float a_posX, float a_rightY, float a_upY, float a_atY,
             float a_posY, float a_rightZ, float a_upZ, float a_atZ, float a_posZ) {
        m_right.x = a_rightX;
        m_up.x = a_upX;
        m_at.x = a_atX;
        m_pos.x = a_posX;
        m_right.y = a_rightY;
        m_up.y = a_upY;
        m_at.y = a_atY;
        m_pos.y = a_posY;
        m_right.z = a_rightZ;
        m_up.z = a_upZ;
        m_at.z = a_atZ;
        m_pos.z = a_posZ;
    }
    // Sets the word after each of the four vectors
    void SetFlags(int a_flags) {
        m_flags = a_flags;
        m_pad1 = a_flags;
        m_pad2 = a_flags;
        m_pad3 = a_flags;
    }
};

// What draws the world for the cameras on one part of the screen (the sky has one too, with no
// part of its own)
class Viewport {
public:
    Viewport(RenderSystem* a_screen, int a_index);
    virtual ~Viewport();

    // Gets ready to draw for the camera (false if there is nothing to draw)
    bool BeginDraw(RwCamera* a_camera);
    // Finishes drawing: draws the fade and the bars over it
    void EndDraw();
    // The game camera it draws for (NULL if none)
    Camera* GetCamera();
    // Takes the camera off its stack
    void RemoveCamera(Camera* a_camera);
    // Puts the camera on top of its stack, going over to it in a_time seconds
    bool PushCamera(Camera* a_camera, bool a_isReplacing, float a_time);
    // Swaps the top camera of its stack for another one
    bool SwitchCamera(GameObject* a_object, float a_time);
    // Moves it on a frame
    void Update(float a_deltaTime);
    // Takes all the cameras off its stack
    void ResetCameraStack();
    // Takes the top camera off, going back to the one before it in a_time seconds
    void CameraPop(float a_time);
    // Moves the fade on a frame
    void UpdateFade(float a_deltaTime);

    // Whether the index is that of the one for the sky
    static bool IsSkyIndex(int a_index) { return a_index < 0; }
    // Sets the camera's view window
    void SetViewWindow(float a_width, float a_height) {
        m_viewWindowY = a_height;
        m_viewWindowX = a_width;
    }
    bool IsFadeDone() { return m_fade == 0 || m_fade->m_speed < 0.01f; }
    // It draws only if it is active and visible
    bool IsActive() const { return m_isActive != 0; }
    bool IsVisible() const { return m_isVisible != 0; }
    bool IsShown() const { return m_isVisible && m_isActive; }
    void SetActive(bool a_isOn) {
        if (a_isOn != IsActive()) {
            m_isActive = a_isOn;
            if (IsShown()) {
                Camera* camera = GetCamera();
                if (camera != 0) {
                    camera->CameraUpdate(false);
                }
            }
        }
    }
    void SetVisible(bool a_isOn) {
        if (a_isOn != IsVisible()) {
            m_isVisible = a_isOn;
            if (IsShown()) {
                Camera* camera = GetCamera();
                if (camera != 0) {
                    camera->CameraUpdate(false);
                }
            }
        }
    }
    // Moves it to a part of the screen (as parts of the screen), and makes the rasters it draws
    // into if it isn't the whole screen
    void SetRect(float a_left, float a_top, float a_width, float a_height);

    // NULL if none
    /* 0x04 */ ViewportFade* m_fade;
    /* 0x08 */ ViewportRect m_rect;
    // The aspect ratio of its view, and the same allowing for the pixels' shape
    /* 0x18 */ float m_aspect;
    /* 0x1C */ float m_pixelRatio;
    // Its index in the ViewportManager (-1 for the sky)
    /* 0x20 */ int m_index;
    /* 0x24:0 */ signed char m_isActive : 1;
    /* 0x24:1 */ signed char m_isVisible : 1;
    /* 0x24:2 */ signed char m_isFullScreen : 1;
    /* 0x24:3 */ signed char m_ownsRasters : 1;
    // Whether EndDraw draws the black bars at the top and bottom (see DrawBars)
    /* 0x24:4 */ signed char m_showBars : 1;
    /* 0x28 */ RenderSystem* m_screen;
    /* 0x2C */ RwRaster* m_raster;
    /* 0x30 */ RwRaster* m_depthRaster;
    // Its stack of cameras: the last one is the one in use
    /* 0x34 */ Array<GameObjectHandle> m_cameras;
    /* 0x44 */ int unk44[3];  // never used
    // The view window, view matrix and frustum corners of the camera it last drew for
    /* 0x50 */ float m_viewWindowX;
    /* 0x54 */ float m_viewWindowY;
    /* 0x60 */ ViewportMatrix m_view;
    /* 0xA0 */ Vector3 m_corners[8];
    // Whether the three above have been filled in
    /* 0x100 */ bool m_hasView;
};

// The scripts' ViewportManager: up to four viewports and one for the sky
class ViewportManager {  // real (script)
public:
    ViewportManager(RenderSystem* a_screen);
    ~ViewportManager();
    // Moves them on a frame
    void Update(float a_deltaTime);
    // Adds a viewport (NULL if there are already 4); the first one added becomes the current one
    Viewport* AddViewport();
    // Deletes the viewports (but not the sky's)
    void RemoveViewports();
    // Makes one the whole screen and hides the others (false if it isn't active)
    bool MaximiseViewport(int a_index);
    // Undoes MaximiseViewport
    void RestoreViewports();
    // Splits the screen between a first group of viewports and a second one
    bool SetSplitLayout(bool a_isAcross, unsigned int a_firstCount, unsigned int a_secondCount, float a_split);
    // Splits the part of the screen that is safe to draw on between a_count viewports
    bool SetScreenSafeSplits(bool a_isAcross, unsigned int a_count, bool a_isEdgeToEdge);
    // The viewport at a_index (NULL if none)
    Viewport* GetViewport(int a_index) {
        bool isValid = false;
        if (a_index >= 0 && a_index < (int)m_count) {
            isValid = true;
        }
        if (isValid) {
            return m_viewports[a_index];
        }
        return 0;
    }

    // The first viewport (NULL if none)
    Viewport* GetFirstViewport() const { return (int)m_count > 0 ? m_viewports[0] : 0; }

    // How many viewports there are
    /* 0x00 */ unsigned int m_count;
    // The sky's viewport
    /* 0x04 */ Viewport* m_sky;
    /* 0x08 */ Viewport* m_viewports[4];
    // The current viewport, and where it was before it was maximised
    /* 0x18 */ Viewport* m_current;
    /* 0x1C */ SavedViewportRect m_savedRect;
    /* 0x2C */ RenderSystem* m_screen;
};

// The script functions of the viewports, the cameras and the fades
int gmfViewportManagerAddViewport(gmThread* a_thread);
int gmfViewportManagerSetSplitLayout(gmThread* a_thread);
int gmfViewportManagerSetScreenSafeSplits(gmThread* a_thread);
int gmfViewportManagerMaximiseViewport(gmThread* a_thread);
int gmfViewportManagerRestoreViewports(gmThread* a_thread);
int gmfCameraGet(gmThread* a_thread);
int gmfCameraPush(gmThread* a_thread);
int gmfCameraPushSafe(gmThread* a_thread);
int gmfCameraPop(gmThread* a_thread);
int gmfResetCameraStack(gmThread* a_thread);
int gmfFadeIn(gmThread* a_thread);
int gmfFadeOut(gmThread* a_thread);

// The color of the viewport's fade now (false if it has no fade)
extern "C" bool GetViewportFadeColor(Viewport* a_viewport, RwRGBAReal* a_color);
// Fades the viewport to the color in a_time seconds, unless a fade with a lower number is on it
extern "C" void FadeViewportTo(Viewport* a_viewport, float a_time, const RwRGBAReal* a_color, int a_priority);
// Whether the viewport's fade has finished
extern "C" bool IsViewportFadeDone(Viewport* a_viewport);
// Takes the camera's view for the viewport
extern "C" void SetViewportView(Viewport* a_viewport, RwCamera* a_camera);

// Puts a world position into the viewport's view space and gets its view window (a_viewWindow may
// be NULL); false before the viewport has a view
bool GetViewportSpacePosition(const Viewport* a_viewport, const Vector3* a_position, float* a_result,
                              float* a_viewWindow);
// The viewport's part of the screen
void GetViewportRect(const Viewport* a_viewport, float* a_left, float* a_top, float* a_width, float* a_height);
// The plane of one side of the viewport's view
Plane GetViewportSidePlane(const Viewport* a_viewport);
// Fades the viewport's fade away in a_time seconds
void FadeIn(Viewport* a_viewport, int a_priority, float a_time);

// Adds the script functions of the viewports, the cameras and the fades
void BindCameraStackLib(gmMachine* a_machine);

// The viewport being drawn (NULL between viewports)
extern Viewport* g_drawingViewport;
// Whether Update also updates the cameras' modes
extern bool g_updateCameraModes;
extern ViewportManager* g_viewportManager;

// The viewport at a_index (NULL if none)
inline Viewport* ViewportAt(int a_index) {
    return g_viewportManager->GetViewport(a_index);
}

#endif
