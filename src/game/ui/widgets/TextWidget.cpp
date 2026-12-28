// The file name is made up (the original's isn't known).
// The text widget: it takes a string (by id from the string tables, or as given), wraps it to its
// width in its font, draws the lines in the world in one of its styles and sizes itself to them. The
// names are made up, and unknown things keep their address names.
#include "game/ui/widgets/TextWidget.h"
#include "game/ui/DisplayLayout.h"
#include "game/ui/SBDisplayModule.h"
#include "game/ui/widgets/SliderWidget.h"
#include "engine/text/FontCache.h"
#include "engine/objects/GameObject.h"
#include "engine/text/StringTable.h"
#include "engine/memory/EngineHeap.h"
#include "engine/text/TextRenderer.h"
#include "engine/math/VectorSet.h"
#include <math.h>
#include <string.h>

// The text system's current colour
static inline WidgetColor GetTextColor() {
    WidgetColor color;
    color.m_red = g_textRed;
    color.m_green = g_textGreen;
    color.m_blue = g_textBlue;
    color.m_alpha = g_textAlpha;
    return color;
}

// Called before a font is loaded, if set
void (*g_fontLoadCallback)();

inline Vector3::Vector3() {}

// The view of a widget's screen
static inline SBDisplayModule* GetView(Widget* a_widget) {
    return a_widget->m_layout->m_displayModule;
}

// 0x801F377C
TextWidget::TextWidget(const String& a_name) : Widget(a_name) {
    m_needsWrap = false;
    m_top = 0.0f;
    m_bottom = 0.0f;
    m_lineHeight = 0.0f;
    m_widestLine = 0;
    m_lineSpacing = 1.0f;
    m_textWrapMultiplier = 1.0f;
    m_textId = "";
    m_text = "";
    m_holdsFont = false;
    SetFont("SBSpongeBoy.fon");
    m_style = TEXT_STYLE_PLAIN;
    m_jiggleProperties.m_x = 0.01f;
    m_jiggleProperties.m_y = 0.05f;
    m_shadowOffsetX = -0.03f;
    m_shadowOffsetY = -0.03f;
    m_shadowColor.m_alpha = 0xFF;
    m_shadowColor.m_red = 0;
    m_shadowColor.m_green = 0;
    m_shadowColor.m_blue = 0;
    m_charSpacing = 0;
    m_view = 0;
    m_textScale = 1.0f;
}

// 0x801F38D4
TextWidget::~TextWidget() {
    Release();
}

// 0x801F3984
bool TextWidget::Init() {
    if (m_isInitialised) {
        return true;
    }
    return Widget::Init();
}

// 0x801F39B8
// Wraps the text again if it changed, and sizes it again if the view did
bool TextWidget::Update(float a_dt) {
    if (HasParent() && m_parent->m_disabled) {
        return Widget::Update(a_dt);
    }
    if (!m_disabled && m_needsWrap && !WrapText()) {
        return false;
    }
    if (m_layout->m_displayModule != 0 && m_layout->m_displayModule != m_view) {
        SizeToLines(m_layout->m_displayModule);
    }
    return Widget::Update(a_dt);
}

// Scales a_matrix by the widget's scale and its string's
static inline void ApplyTextScale(RwMatrixTag& a_matrix, TextWidget* a_widget, float a_aspect) {
    ScaleAxes(a_matrix, a_widget->m_scaleX * a_widget->m_textScale,
              a_widget->m_scaleY * a_widget->m_textScale / a_aspect, 1.0f);
}

// 0x801F3A84
bool TextWidget::Draw(RwMatrixTag* a_matrix, unsigned int a_depth) {
    if (HasParent() && m_parent->m_disabled) {
        return Widget::Draw(a_matrix, 0);
    }
    if (!m_disabled && m_isVisible) {
        WidgetColor color = GetDrawColor(this);
        if (color.m_alpha != 0) {
            Matrix matrix = *a_matrix;
            SBDisplayModule* view = m_layout->m_displayModule;
            MoveMatrix(matrix, m_drawX, m_drawY, 0.0f);
            float aspect = view->GetScreenAspect();
            ScaleAxes(matrix, 1.0f, aspect, 1.0f);
            TurnAboutZ(matrix, GetWidgetAngle(this));
            ApplyTextScale(matrix, this, aspect);
            float posY = 0.0f;
            if (m_justify % 3 == 2) {
                posY = -m_extents.y;
            } else if (m_justify % 3 == 1) {
                posY = -m_extents.y / 2.0f;
            }
            SetTextColorRGBA(color.m_rgba);
            SetTextFont(m_font.m_chars);
            SetLetterSpacing(m_charSpacing);
            int align = m_justify / 3;
            Vector3 origin(0.0f, posY + m_top, 0.0f);
            TransformPoint(matrix, origin);
            if (a_depth != 0) {
                origin.z += 0.5f * a_depth;
            }
            Vector3 up;
            Vector3 right(matrix.right);
            up = matrix.up;
            float scaleX = 1.0f / GetView(this)->GetWidth();
            float scaleY = 1.0f / GetView(this)->GetHeight() * (aspect / view->GetAspectRatio());
            for (int i = 0; i < (int)m_lines.m_size; i++) {
                switch (m_style) {
                case TEXT_STYLE_JIGGLE: {
                    SetTextBlend(true, true);
                    Vector3 down(-up.x, -up.y, -up.z);
                    QueueWobblingText(scaleX, scaleY, m_lines[i], &origin, &right, &down, align, m_jiggleProperties.m_x,
                                      m_jiggleProperties.m_y);
                    break;
                }
                case TEXT_STYLE_SHADOW:
                    SetTextBlend(true, false);
                    DrawShadowedLine(scaleX, scaleY, m_lines[i], &origin, &right, &up, align, false);
                    break;
                case TEXT_STYLE_SHADOW_JIGGLE:
                    SetTextBlend(true, false);
                    DrawShadowedLine(scaleX, scaleY, m_lines[i], &origin, &right, &up, align, true);
                    break;
                case TEXT_STYLE_CRISP: {
                    SetTextBlend(true, false);
                    Vector3 down(-up.x, -up.y, -up.z);
                    QueueTextInWorld(scaleX, scaleY, m_lines[i], &origin, &right, &down, align);
                    break;
                }
                case TEXT_STYLE_PLAIN:
                default: {
                    SetTextBlend(true, true);
                    Vector3 down(-up.x, -up.y, -up.z);
                    QueueTextInWorld(scaleX, scaleY, m_lines[i], &origin, &right, &down, align);
                    break;
                }
                }
                AddScaled(origin, up, m_lineHeight);
            }
            SetTextBlend(false, false);
        }
    }
    return Widget::Draw(a_matrix, 0);
}

// 0x801F4224
void TextWidget::DrawShadowedLine(float a_scaleX, float a_scaleY, const unsigned short* a_text,
                                  const Vector3* a_position, const Vector3* a_right,
                                  const Vector3* a_up, int a_align, bool a_jiggle) {
    WidgetColor saved = GetTextColor();
    float widgetAlpha = m_alpha;
    int alpha = (int)(255.0f * widgetAlpha * GetHierachyFade());
    Vector3 shadow = *a_position;
    AddScaled(shadow, *a_right, m_shadowOffsetX * a_scaleX);
    AddScaled(shadow, *a_up, m_shadowOffsetY * a_scaleY);
    shadow.z += 1.5f * m_shadowOffsetX;
    SetTextColor(m_shadowColor.m_red, m_shadowColor.m_green, m_shadowColor.m_blue, alpha);
    if (a_jiggle) {
        Vector3 down = -*a_up;
        QueueWobblingText(a_scaleX, a_scaleY, a_text, &shadow, a_right, &down, a_align, m_jiggleProperties.m_x,
                          m_jiggleProperties.m_y);
    } else {
        Vector3 down = -*a_up;
        QueueTextInWorld(a_scaleX, a_scaleY, a_text, &shadow, a_right, &down, a_align);
    }
    SetTextColor(saved.m_red, saved.m_green, saved.m_blue, alpha);
    if (a_jiggle) {
        Vector3 down = -*a_up;
        QueueWobblingText(a_scaleX, a_scaleY, a_text, a_position, a_right, &down, a_align, m_jiggleProperties.m_x,
                          m_jiggleProperties.m_y);
    } else {
        Vector3 down = -*a_up;
        QueueTextInWorld(a_scaleX, a_scaleY, a_text, a_position, a_right, &down, a_align);
    }
}

// 0x801F44C0
// Frees its lines and its font
bool TextWidget::Release() {
    FreeLines();
    if (m_holdsFont && FindFont(m_font.m_chars) != 0) {
        UnloadFont(m_font.m_chars);
        m_holdsFont = false;
    }
    return Widget::Release();
}

// 0x801F4520
// Reads the string's id and the font
bool TextWidget::Load(LayoutElement* a_element) {
    if (Widget::Load(a_element)) {
        XmlAttributes* attributes = &a_element->m_attributes;
        String id(attributes->Get("id"));
        SetTextId(id);
        String font(attributes->Get("font"));
        if (font.Length() != 0) {
            SetFont(font);
        } else {
            return false;
        }
        return true;
    }
    return false;
}

// 0x801F4620
// Takes each line from the text system's wrapping
void AddWrappedLine(void* a_user, const unsigned short* a_line, int, int, int, bool) {
    if (a_line != 0 && *a_line != 0) {
        ((TextWidget*)a_user)->AddLine(a_line);
    }
}

// 0x801F4654
void TextWidget::AddLine(const unsigned short* a_line) {
    int length = WideStringLength(a_line);
    unsigned short* copy = (unsigned short*)MemAlloc((length + 1) * sizeof(unsigned short), 0);
    CopyWideString(copy, a_line);
    m_lines.Add(copy);
}

// 0x801F46EC
void TextWidget::FreeLines() {
    for (unsigned int i = 0; i < m_lines.m_size; i++) {
        MemFree(m_lines.m_data[i]);
    }
    m_lines.Resize(0);
}

// 0x801F4774
void TextWidget::SetFont(const String& a_font) {
    if (stricmp(m_font.m_chars, a_font.m_chars) != 0) {
        ChangeFont(a_font);
    }
}

static inline int WideLength(const unsigned short* a_text) {
    int length = 0;
    while (*a_text != 0) {
        a_text++;
        length++;
    }
    return length;
}

// 0x801F47C8
bool TextWidget::WrapText() {
    const unsigned short* text = 0;
    unsigned short* buffer = 0;
    m_textScale = 1.0f;
    if (m_textId.Length() != 0) {
        if (!GetTableStringAndValue(m_textId.m_chars, &text, &m_textScale)) {
            m_state = WIDGET_LOAD_FAILED;
            m_needsWrap = false;
            m_text = m_textId;
            m_textId.Empty();
        } else {
            if (m_textScale < 0.001f) {
                m_textScale = 0.001f;
            }
            int length = WideLength(text);
            if (length > 0) {
                char* out = m_text.GetBufferSetLength(length);
                for (int i = 0; i < length; i++) {
                    out[i] = (char)text[i];
                }
                m_text.ReleaseBuffer(-1);
            } else {
                m_text = String::EmptyString();
            }
        }
    }
    if (m_textId.Length() == 0) {
        int length = m_text.Length();
        buffer = (unsigned short*)MemAlloc((length + 1) * sizeof(unsigned short), 0);
        for (int i = 0; i < length; i++) {
            buffer[i] = m_text.m_chars[i];
        }
        buffer[length] = 0;
        text = buffer;
    }
    if (text == 0) {
        m_state = WIDGET_LOAD_FAILED;
        m_needsWrap = false;
        return false;
    }
    SBDisplayModule* view = GetView(this);
    view->GetWidth();
    float ratio = 1.0f / view->GetHeight() * (view->GetScreenAspect() / view->GetAspectRatio());
    SetTextFont(m_font.m_chars);
    SetLetterSpacing(m_charSpacing);
    int top;
    int bottom;
    MeasureText(text, &m_widestLine, &top, &bottom);
    m_top = top * ratio;
    m_bottom = bottom * ratio;
    m_lineHeight = m_lineSpacing * ratio + (m_top - m_bottom);
    FreeLines();
    ::WrapText(text, (int)(float)floor(m_textWrapMultiplier / m_textScale * view->GetWidth()), AddWrappedLine, this);
    if (buffer != 0) {
        MemFree(buffer);
    }
    SizeToLines(view);
    m_needsWrap = false;
    return true;
}

// 0x801F4CA0
// Frees its font and loads another
bool TextWidget::ChangeFont(const String& a_font) {
    if (m_holdsFont && FindFont(m_font.m_chars) != 0) {
        UnloadFont(m_font.m_chars);
        m_holdsFont = false;
    }
    if (g_fontLoadCallback != 0) {
        g_fontLoadCallback();
    }
    bool loaded = LoadFont(a_font.m_chars);
    if (!loaded) {
        return false;
    }
    m_font = a_font;
    m_holdsFont = true;
    m_needsWrap = true;
    return true;
}

// 0x801F4D48
bool TextWidget::CopyTo(Widget* a_dest) {
    if (Widget::CopyTo(a_dest) && a_dest != 0 && a_dest->GetType() == WT_TEXT && a_dest != 0) {
        TextWidget* text = (TextWidget*)a_dest;
        text->m_textId = m_textId;
        text->m_text = m_text;
        text->m_textScale = m_textScale;
        text->m_needsWrap = true;
        return true;
    }
    return false;
}

// 0x801F4DE8
bool TextWidget::CheckLoaded() {
    m_state = WIDGET_LOADED;
    m_isLoaded = true;
    return true;
}

// 0x801F4E00
void TextWidget::SetCharSpacing(int a_spacing) {
    m_charSpacing = a_spacing;
}

// With more than one line: the widest one's width and the height of them all
static inline void FitLines(TextWidget* a_widget, int a_count, float a_scaleX, float& a_width, float& a_height)
{
    if (a_count > 1) {
        int widest = 0;
        for (int i = 0; i < a_widget->m_lines.m_size; i++) {
            int lineWidth = GetLineWidth(a_widget->m_lines.m_data[i]);
            if (widest < lineWidth) {
                widest = lineWidth;
            }
        }
        a_width = a_scaleX * widest;
        a_height = a_widget->m_lineHeight * (a_count - 1) + a_height;
    }
}

// 0x801F4E08
void TextWidget::SizeToLines(SBDisplayModule* a_view) {
    m_view = a_view;
    float scaleX = 1.0f / a_view->GetWidth();
    a_view->GetAspectRatio();
    a_view->GetScreenAspect();
    a_view->GetHeight();
    float width = m_widestLine * scaleX;
    float height = m_top - m_bottom;
    FitLines(this, m_lines.m_size, scaleX, width, height);
    Vector2 size;
    size.x = width;
    size.y = height;
    SetExtents(&size);
}

// 0x801F4F88
int TextWidget::GetType() {
    return WT_TEXT;
}

// 0x801F4F90
const String* TextWidget::GetTextId() {
    return &m_textId;
}
