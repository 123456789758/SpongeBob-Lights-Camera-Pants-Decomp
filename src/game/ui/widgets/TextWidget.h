#ifndef GAME_TEXTWIDGET_H
#define GAME_TEXTWIDGET_H

// The file name is made up (the original's isn't known).
// TextWidget, a widget drawing wrapped text in a font, and the matrix and colour helpers the widgets
// draw with. The names are made up, and unknown things keep their address names.

#include "game/ui/widgets/Widget.h"
#include "engine/objects/GameObject.h"
#include "engine/math/MatrixHelpers.h"
#include "engine/objects/parts/IMoveFrame.h"
#include <math.h>

class SBDisplayModule;

// Moves a_matrix along its own axes
static inline void MoveMatrix(RwMatrixTag& a_matrix, float a_moveX, float a_moveY, float a_moveZ) {
    a_matrix.pos.x += a_matrix.right.x * a_moveX + a_matrix.up.x * a_moveY + a_matrix.at.x * a_moveZ;
    a_matrix.pos.y += a_matrix.right.y * a_moveX + a_matrix.up.y * a_moveY + a_matrix.at.y * a_moveZ;
    a_matrix.pos.z += a_matrix.right.z * a_moveX + a_matrix.up.z * a_moveY + a_matrix.at.z * a_moveZ;
}

// Turns a_point from a_matrix's space into the world
static inline void TransformPoint(const RwMatrixTag& a_matrix, RwV3d& a_point) {
    float worldX = a_matrix.pos.x +
        (a_point.x * a_matrix.right.x + a_point.y * a_matrix.up.x + a_point.z * a_matrix.at.x);
    float worldY = a_matrix.pos.y +
        (a_point.x * a_matrix.right.y + a_point.y * a_matrix.up.y + a_point.z * a_matrix.at.y);
    float worldZ = a_matrix.pos.z +
        (a_point.x * a_matrix.right.z + a_point.y * a_matrix.up.z + a_point.z * a_matrix.at.z);
    a_point.x = worldX;
    a_point.y = worldY;
    a_point.z = worldZ;
}
static inline void TransformPoint(const RwMatrixTag& a_matrix, Vector3& a_point) {
    float worldX = a_matrix.pos.x +
        (a_point.x * a_matrix.right.x + a_point.y * a_matrix.up.x + a_point.z * a_matrix.at.x);
    float worldY = a_matrix.pos.y +
        (a_point.x * a_matrix.right.y + a_point.y * a_matrix.up.y + a_point.z * a_matrix.at.y);
    float worldZ = a_matrix.pos.z +
        (a_point.x * a_matrix.right.z + a_point.y * a_matrix.up.z + a_point.z * a_matrix.at.z);
    a_point.x = worldX;
    a_point.y = worldY;
    a_point.z = worldZ;
}

static inline void SetV3d(RwV3d& a_vector, float a_valueX, float a_valueY, float a_valueZ) {
    a_vector.x = a_valueX;
    a_vector.y = a_valueY;
    a_vector.z = a_valueZ;
}

// A widget's angle, with its parent's if it follows that
static inline float GetWidgetAngle(Widget* a_widget) {
    if (a_widget->m_rotationRelativeToParent) {
        return a_widget->m_parent->m_rotation + a_widget->m_rotation;
    }
    return a_widget->m_rotation;
}

static inline float GetWidgetAlpha(Widget* a_widget) {
    return a_widget->m_alpha;
}

// The colour a widget is drawn in: its own, with its alpha and the fades
static inline WidgetColor GetDrawColor(Widget* a_widget) {
    WidgetColor color = a_widget->m_color;
    color.m_alpha = (unsigned char)(255.0f * GetWidgetAlpha(a_widget) * a_widget->GetHierachyFade());
    return color;
}

// TextWidget::m_style, the value the scripts pass to SetStyle
enum TextStyle {
    TEXT_STYLE_PLAIN,  // two passes; any other value too
    TEXT_STYLE_JIGGLE,
    TEXT_STYLE_SHADOW,
    TEXT_STYLE_SHADOW_JIGGLE,
    TEXT_STYLE_CRISP
};

// How far a text's letters jiggle, across and down
struct TextWidgetJiggle {
    /* 0x00 */ float m_x;
    /* 0x04 */ float m_y;
};

class TextWidget : public Widget {
public:
    TextWidget(const String& a_name);
    virtual ~TextWidget();
    virtual bool Load(LayoutElement* a_element);
    virtual bool Init();
    virtual bool Update(float a_dt);
    virtual bool Draw(RwMatrixTag* a_matrix, unsigned int a_depth);
    virtual bool Release();
    virtual bool CopyTo(Widget* a_dest);
    virtual int GetType();
    virtual bool CheckLoaded();
    // 0x801F2C24
    // Sets the text by its id in the string tables
    virtual void SetTextId(const String& a_id) {
        m_textId = a_id;
        m_text = "";
        WrapText();
    }
    virtual const String* GetTextId();  // the string id
    // 0x801F2BD8
    // Sets the text itself
    virtual void SetText(const String& a_text) {
        m_text = a_text;
        m_textId = "";
        WrapText();
    }
    // 0x801F2C70
    virtual const String* GetText() { return &m_text; }

    // Draws a line's shadow and then the line
    void DrawShadowedLine(float a_scaleX, float a_scaleY, const unsigned short* a_text, const Vector3* a_position,
                          const Vector3* a_right, const Vector3* a_up, int a_align, bool a_jiggle);
    void AddLine(const unsigned short* a_line);  // keeps a copy
    void FreeLines();
    void SetFont(const String& a_font);
    // Looks the string up, wraps the text into lines and sizes the widget to them
    bool WrapText();
    bool ChangeFont(const String& a_font);
    void SetCharSpacing(int a_spacing);
    // Sizes the widget to the lines, for a view
    void SizeToLines(SBDisplayModule* a_view);
    void SetJiggle(Vector2 a_jiggle) {
        m_jiggleProperties.m_x = a_jiggle.x;
        m_jiggleProperties.m_y = a_jiggle.y;
    }

    /* 0x74 */ SBDisplayModule* m_view;  // the view it was sized for
    /* 0x78 */ String m_textId;          // empty if the text was given
    /* 0x7C */ String m_text;
    /* 0x80 */ Array<unsigned short*> m_lines;
    /* 0x90 */ String m_font;
    /* 0x94 */ int m_style;  // TextStyle
    /* 0x98 */ TextWidgetJiggle m_jiggleProperties;
    /* 0xA0 */ float m_shadowOffsetX;
    /* 0xA4 */ float m_shadowOffsetY;
    /* 0xA8 */ WidgetColor m_shadowColor;
    /* 0xAC */ int m_charSpacing;
    /* 0xB0 */ float m_top;  // the font's, above and below the baseline
    /* 0xB4 */ float m_bottom;
    /* 0xB8 */ float m_lineHeight;
    /* 0xBC */ int m_widestLine;
    /* 0xC0 */ float m_lineSpacing;
    /* 0xC4 */ float m_textWrapMultiplier;  // of the wrap width
    /* 0xC8 */ float m_textScale;           // the string's own
    /* 0xCC */ bool m_needsWrap;                  // the text needs wrapping again
    /* 0xCD */ bool m_holdsFont;
};

inline void SetLineSpacing(TextWidget* a_text, float a_spacing) {
    a_text->m_lineSpacing = a_spacing;
    a_text->m_needsWrap = true;
}

#endif
