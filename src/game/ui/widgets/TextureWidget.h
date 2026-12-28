#ifndef GAME_TEXTUREWIDGET_H
#define GAME_TEXTUREWIDGET_H

// The file name is made up (the original's isn't known).
// TextureWidget, a widget showing a texture (its last functions are in SBHUDisplayModule.cpp's
// range). The AM_ constants are real (scripts); the other names are made up, and unknown things keep
// their address names.

#include "game/ui/widgets/Widget.h"

struct RwTexture;
struct ResourceFile;

// TextureWidget::m_addressMode; the names are real (scripts)
enum TextureAddressMode {
    AM_WRAP,
    AM_MIRROR,
    AM_CLAMP,
    AM_BORDER
};

// TextureWidget::m_flipType
enum TextureFlip {
    FLIP_NONE,
    FLIP_VERTICAL,
    FLIP_HORIZONTAL
};

class TextureWidget : public Widget {
public:
    TextureWidget(const String& a_name);
    virtual ~TextureWidget();
    virtual bool Load(LayoutElement* a_element);
    virtual bool Init();
    virtual bool Update(float a_dt);
    virtual bool Draw(RwMatrixTag* a_matrix, unsigned int a_depth);
    virtual bool Release();
    virtual bool CopyTo(Widget* a_dest);
    // Sets its size (and no longer works it out from the dimensions)
    // 0x80198F18
    virtual void SetExtents(const Vector2* a_size) {
        m_needsSizeUpdate = false;
        m_extents = *a_size;
    }
    // 0x801F659C
    virtual int GetType() {
        return WT_TEXTURE;
    }
    virtual bool CheckLoaded();

    bool SetTexture(const String& a_texture);
    // Changes its texture coordinates over a_time: the corners, or just the two u
    void SetTextureUV(float a_u0, float a_v0, float a_u1, float a_v1, float a_time, int a_ease);
    void SetTextureU(float a_u0, float a_u1, float a_time, int a_ease);
    void GetTextureUV(float* a_uv);
    bool SetDimensions(float a_width, float a_height);
    // Works out its size on the screen from the dimensions (false without a view)
    bool UpdateSize();

    /* 0x74 */ String m_textureName;  // its texture's name
    /* 0x78 */ RwTexture* m_texture;
    /* 0x7C */ ResourceFile* m_textureResource;
    /* 0x80 */ Vector2 m_uv[2];  // texture coordinates of two opposite corners
    /* 0x90 */ Vector2 m_dimensions;    // dimensions, in the view's pixels
    /* 0x98 */ bool m_needsSizeUpdate;  // never set to true
    /* 0x9C */ int m_addressMode;       // TextureAddressMode
    /* 0xA0 */ int m_flipType;          // TextureFlip
};

#endif
