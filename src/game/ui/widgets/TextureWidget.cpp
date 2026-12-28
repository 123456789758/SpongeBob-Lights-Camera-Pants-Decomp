// The file name is made up (the original's isn't known).
// The texture widget: it loads a texture by name and draws it as a quad, flipped and with an address
// mode if asked, with texture coordinates that an effect can animate. The AM_ constants are real
// (scripts); the other names are made up, and unknown things keep their address names.
#include "game/ui/widgets/TextureWidget.h"
#include "game/ui/widgets/StopWidgetEffect.h"
#include "game/ui/widgets/WidgetUVEffect.h"
#include "game/ui/DisplayLayout.h"
#include "game/ui/SBDisplayModule.h"
#include "game/ui/widgets/TextWidget.h"
#include "game/rendering/WorldRenderer.h"
#include "game/rendering/PrimitivePasses.h"
#include "engine/files/ResourceSystem.h"
#include "engine/objects/GameObject.h"
#include "engine/rendering/RwRaster.h"
#include "engine/rendering/RwTexture.h"
#include "engine/macros.h"
#include <math.h>
#include <string.h>

// 0x801F4F98
TextureWidget::TextureWidget(const String& a_name) : Widget(a_name) {
    m_texture = 0;
    m_textureResource = 0;
    m_textureName = "";
    m_uv[0].x = 0.0f;
    m_uv[0].y = 0.0f;
    m_uv[1].x = 1.0f;
    m_uv[1].y = 1.0f;
    m_dimensions.x = 640.0f;
    m_dimensions.y = 480.0f;
    m_needsSizeUpdate = false;
    m_addressMode = AM_WRAP;
    m_flipType = FLIP_NONE;
}

// 0x801F505C
TextureWidget::~TextureWidget() {
    Release();
}

// 0x801F50DC
bool TextureWidget::Init() {
    if (m_isInitialised) {
        return true;
    }
    return Widget::Init();
}

// 0x801F5110
// Waits for its texture; its effects run at twice the speed
bool TextureWidget::Update(float a_dt) {
    if (!m_isLoaded) {
        CheckLoaded();
    }
    if (HasParent() && m_parent->m_disabled) {
        return Widget::Update(a_dt);
    }
    if (!m_disabled && m_needsSizeUpdate && !UpdateSize()) {
        return false;
    }
    return Widget::Update(2.0f * a_dt);
}

// 0x801F51E4
bool TextureWidget::Draw(RwMatrixTag* a_matrix, unsigned int a_depth) {
    if (HasParent() && m_parent->m_disabled) {
        return Widget::Draw(a_matrix, 0);
    }
    if (!m_disabled && m_isVisible && m_texture != 0) {
        WidgetColor color = GetDrawColor(this);
        if (color.m_alpha != 0) {
            Matrix matrix = *a_matrix;
            SBDisplayModule* view = m_layout->m_displayModule;
            MoveMatrix(matrix, m_drawX, m_drawY, 0.0f);
            float aspect = view->GetScreenAspect();
            ScaleAxes(matrix, 1.0f, aspect, 1.0f);
            TurnAboutZ(matrix, GetWidgetAngle(this));
            ScaleAxes(matrix, m_scaleX, m_scaleY / aspect, 1.0f);
            float offsetY = 0.0f;
            float offsetX = 0.0f;
            if (m_justify / 3 == 2) {
                offsetX = -m_extents.x;
            } else if (m_justify / 3 == 1) {
                offsetX = -m_extents.x / 2.0f;
            }
            if (m_justify % 3 == 2) {
                offsetY = -m_extents.y;
            } else if (m_justify % 3 == 1) {
                offsetY = -m_extents.y / 2.0f;
            }
            MoveMatrix(matrix, offsetX, offsetY, 0.0f);
            if (a_depth != 0) {
                SetV3d(matrix.pos, matrix.pos.x, matrix.pos.y, matrix.pos.z + 0.5f * a_depth);
            }
            RwV3d corners[4];
            switch (m_flipType) {
            case FLIP_VERTICAL:
                SetV3d(corners[0], 0.0f, m_extents.y, 0.0f);
                SetV3d(corners[1], 0.0f, 0.0f, 0.0f);
                SetV3d(corners[2], m_extents.x, m_extents.y, 0.0f);
                SetV3d(corners[3], m_extents.x, 0.0f, 0.0f);
                break;
            case FLIP_HORIZONTAL:
                SetV3d(corners[0], m_extents.x, 0.0f, 0.0f);
                SetV3d(corners[1], m_extents.x, m_extents.y, 0.0f);
                SetV3d(corners[2], 0.0f, 0.0f, 0.0f);
                SetV3d(corners[3], 0.0f, m_extents.y, 0.0f);
                break;
            case FLIP_NONE:
            default:
                SetV3d(corners[0], 0.0f, 0.0f, 0.0f);
                SetV3d(corners[1], 0.0f, m_extents.y, 0.0f);
                SetV3d(corners[2], m_extents.x, 0.0f, 0.0f);
                SetV3d(corners[3], m_extents.x, m_extents.y, 0.0f);
                break;
            }
            for (int i = 0; i < ARRAY_SIZE(corners); i++) {
                TransformPoint(matrix, corners[i]);
            }
            int red = color.m_red;
            int green = color.m_green;
            int blue = color.m_blue;
            // the renderer's immediate-mode pass for the world
            WorldRenderer* renderer = GetWorldRenderer();
            WorldPrimitivePass* pass = (WorldPrimitivePass*)renderer->m_passes.m_data[6];
            pass->QueueRenderState(1, (int)m_texture->raster);
            switch (m_addressMode) {
            case AM_MIRROR:
                pass->QueueRenderState(2, 2);
                break;
            case AM_CLAMP:
                pass->QueueRenderState(2, 3);
                break;
            case AM_BORDER:
                pass->QueueRenderState(2, 4);
                break;
            case AM_WRAP:
            default:
                pass->QueueRenderState(2, 1);
                break;
            }
            TextVertex3D* vertices = pass->AddPrimitive(4, 4, 0x19);
            for (int i = 0; i < ARRAY_SIZE(corners); i++) {
                TextVertex3D& vertex = vertices[i];
                vertex.m_position.x = corners[i].x;
                vertex.m_position.y = corners[i].y;
                vertex.m_position.z = corners[i].z;
                vertex.m_color.red = red;
                vertex.m_color.green = green;
                vertex.m_color.blue = blue;
                vertex.m_color.alpha = color.m_alpha;
                switch (i) {
                case 0:
                    vertex.m_u = m_uv[0].x;
                    vertex.m_v = m_uv[0].y;
                    break;
                case 1:
                    vertex.m_u = m_uv[0].x;
                    vertex.m_v = m_uv[1].y;
                    break;
                case 2:
                    vertex.m_u = m_uv[1].x;
                    vertex.m_v = m_uv[0].y;
                    break;
                case 3:
                    vertex.m_u = m_uv[1].x;
                    vertex.m_v = m_uv[1].y;
                    break;
                }
            }
        }
    }
    return Widget::Draw(a_matrix, 0);
}

// 0x801F59EC
// Releases its texture
bool TextureWidget::Release() {
    if (m_textureResource != 0) {
        m_textureResource->Release();
        m_textureResource = 0;
    }
    m_texture = 0;
    return Widget::Release();
}

// 0x801F5A3C
// Reads the texture, its coordinates and its dimensions
bool TextureWidget::Load(LayoutElement* a_element) {
    if (Widget::Load(a_element)) {
        XmlAttributes* attributes = a_element->GetAttributes();
        String texture(attributes->Get("texture"));
        if (texture.Length() == 0 || !SetTexture(texture)) {
            return false;
        }
        NumberArray<float> uv;
        if (!ReadNumberList(attributes, "textureCoordinates", &uv)) {
            return false;
        }
        if (uv.m_size == 4) {
            SetTextureUV(uv.m_data[0], uv.m_data[1], uv.m_data[2], uv.m_data[3], 0.0f, EASE_LINEAR);
        } else {
            return false;
        }
        NumberArray<float> dimensions;
        if (!ReadNumberList(attributes, "dimensions", &dimensions)) {
            return false;
        }
        if (dimensions.m_size == 2) {
            if (!SetDimensions(dimensions.m_data[0], dimensions.m_data[1])) {
                return false;
            }
        } else {
            return false;
        }
        return true;
    }
    return false;
}

// 0x801F5CB0
// False if it can't, or if it has that texture already
bool TextureWidget::SetTexture(const String& a_texture) {
    if (a_texture.Length() == 0 || strcmp(m_textureName.m_chars, a_texture.m_chars) == 0) {
        return false;
    }
    if (m_textureResource != 0) {
        m_textureResource->Release();
        m_textureResource = 0;
    }
    m_texture = 0;
    m_textureName = a_texture;
    if (m_textureName.Length() > 0) {
        const char* name = a_texture.m_chars;
        m_textureResource = LoadResourceOfType(name, FindResourceType("texture"), 0);
        if (m_textureResource == 0) {
            m_state = WIDGET_LOAD_FAILED;
            return false;
        }
        if (m_textureResource->GetState() == 2) {
            m_textureResource->Release();
            m_textureResource = 0;
            m_state = WIDGET_LOAD_FAILED;
            return false;
        }
        m_isLoaded = false;
        m_state = WIDGET_LOADED;
    }
    return true;
}

// The widget's effect on its texture coordinates, made if it has none
static inline WidgetUVEffect* GetOrAddUVEffect(TextureWidget* a_widget) {
    WidgetEffect* current = a_widget->GetEffect(EFFECT_KIND_TEXTURE_UV);
    if (current != 0) {
        if (current->GetType() == EFFECT_TEXTURE_UV && current->CanRestart()) {
            return static_cast<WidgetUVEffect*>(current);
        }
        StopWidgetEffect(current);
    }
    WidgetUVEffect* effect = new WidgetUVEffect(a_widget);
    AddWidgetEffect(&a_widget->m_effects, effect);
    return effect;
}

// 0x801F5DC8
void TextureWidget::SetTextureUV(float a_u0, float a_v0, float a_u1, float a_v1, float a_time, int a_ease) {
    if (a_time > 0.000001f) {
        GetOrAddUVEffect(this)->Start(a_u0, a_v0, a_u1, a_v1, a_time, a_ease);
    } else {
        StopEffect(EFFECT_KIND_TEXTURE_UV);
        m_uv[0].x = a_u0;
        m_uv[0].y = a_v0;
        m_uv[1].x = a_u1;
        m_uv[1].y = a_v1;
    }
}

// 0x801F5FE0
void TextureWidget::SetTextureU(float a_u0, float a_u1, float a_time, int a_ease) {
    if (a_time > 0.000001f || HasEffect(EFFECT_TEXTURE_UV)) {
        GetOrAddUVEffect(this)->StartU(a_u0, a_u1, a_time, a_ease);
    } else {
        StopEffect(EFFECT_KIND_TEXTURE_UV);
        m_uv[0].x = a_u0;
        m_uv[1].x = a_u1;
    }
}

// 0x801F61D8
void TextureWidget::GetTextureUV(float* a_uv) {
    a_uv[0] = m_uv[0].x;
    a_uv[1] = m_uv[0].y;
    a_uv[2] = m_uv[1].x;
    a_uv[3] = m_uv[1].y;
}

// 0x801F61FC
// Sets the dimensions, and the size from them
bool TextureWidget::SetDimensions(float a_width, float a_height) {
    m_dimensions.x = a_width;
    m_dimensions.y = a_height;
    UpdateSize();
    return true;
}

// 0x801F6228
bool TextureWidget::CopyTo(Widget* a_dest) {
    if (Widget::CopyTo(a_dest) && a_dest != 0 &&
        (a_dest->GetType() == WT_TEXTURE || a_dest->GetType() == WT_SLIDER) && a_dest != 0) {
        TextureWidget* dest = (TextureWidget*)a_dest;
        if (m_textureName.Length() != 0) {
            dest->SetTexture(m_textureName);
        }
        dest->SetDimensions(m_dimensions.x, m_dimensions.y);
        dest->m_uv[0] = m_uv[0];
        dest->m_uv[1] = m_uv[1];
        return true;
    }
    return false;
}

// 0x801F63D0
// Takes the texture once it has loaded; false while it's loading
bool TextureWidget::CheckLoaded() {
    if (m_texture == 0 && m_textureResource != 0) {
        if (m_textureResource->GetState() == 2) {
            m_textureResource->Release();
            m_textureResource = 0;
            m_state = WIDGET_LOAD_FAILED;
        } else if (m_textureResource->GetState() == 0) {
            m_texture = (RwTexture*)m_textureResource->GetData();
            m_state = WIDGET_LOADED;
            m_isLoaded = true;
            return true;
        } else {
            m_state = WIDGET_LOADING;
        }
    } else if (m_texture == 0 && m_textureResource == 0 && m_state != WIDGET_LOAD_FAILED) {
        m_state = WIDGET_LOAD_FAILED;
        m_isLoaded = true;
        return true;
    }
    m_isLoaded = false;
    return false;
}

// 0x801F64B8
bool TextureWidget::UpdateSize() {
    if (m_layout != 0) {
        SBDisplayModule* view = m_layout->m_displayModule;
        if (view != 0) {
            float height = m_dimensions.y / view->GetHeight() * (view->GetScreenAspect() / view->GetAspectRatio());
            m_extents.x = m_dimensions.x / view->GetWidth();
            m_extents.y = height;
            m_needsSizeUpdate = false;
            return true;
        }
    }
    return false;
}
