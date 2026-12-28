#ifndef GAME_WIDGET_H
#define GAME_WIDGET_H

// The file name is made up (the original's isn't known).
// Widget, the base of everything on a screen (Widget.cpp; its script functions are in
// WidgetLib.cpp). The WT_ and JT_ constants are real (scripts); the other names are made up, and
// unknown things keep their address names.

#include <new>
#include "engine/EngineTypes.h"
#include "engine/util/SharedString.h"
#include "engine/files/XmlDocument.h"
#include "game/ui/widgets/WidgetArray.h"
#include "game/ui/widgets/NumberArray.h"
#include "game/ui/widgets/WidgetEffect.h"

class gmMachine;
class gmThread;
class gmUserObject;
struct RwMatrixTag;
// The screens are in DisplayLayout.h
class DisplayLayout;
class Widget;

// The script type of the widgets
typedef int gmType;  // as gmVariable.h has it
extern gmType s_widgetType;

// A widget's type
enum WidgetType {
    // The names are real (scripts)
    WT_TEXT = 0,
    WT_TEXTURE = 1,
    WT_SLIDER = 2,
    WT_OBJECT = 3,
    WT_DUMMY = 4,  // a plain Widget
    WT_TOGGLE = 5,
    // Made up
    WT_SPINNER = 6,
    WT_MENU_TREE = 7,
    //! @bug: the scripts' WT_ANIMATED_TEXTURE (a real name) is 6, so adding a widget of that type
    //! from a script would make a spinner. No script does.
    WT_ANIMATED_TEXTURE = 8
};

// The point of a widget that its position is: column * 3 + row. The names are real (scripts).
enum WidgetJustify {
    JT_TOP_LEFT,
    JT_MIDDLE_LEFT,
    JT_BOTTOM_LEFT,
    JT_TOP_CENTER,
    JT_MIDDLE_CENTER,
    JT_BOTTOM_CENTER,
    JT_TOP_RIGHT,
    JT_MIDDLE_RIGHT,
    JT_BOTTOM_RIGHT
};

// How far a widget's resources have got
enum WidgetLoadState {
    WIDGET_LOAD_FAILED,
    WIDGET_LOADING,
    WIDGET_LOADED
};

// How a change over time eases (the last argument of SetPosition and the like)
enum WidgetEase {
    EASE_SMOOTH,
    EASE_IN,
    EASE_OUT,
    EASE_LINEAR
};

// A colour, a byte a part
#pragma cpp_extensions on
union WidgetColor {
    WidgetColor& operator=(const WidgetColor& a_color) {
        m_rgba = a_color.m_rgba;
        return *this;
    }

    struct {
        /* 0x00 */ unsigned char m_red;  // red
        /* 0x01 */ unsigned char m_green;  // green
        /* 0x02 */ unsigned char m_blue;  // blue
        /* 0x03 */ unsigned char m_alpha;  // alpha
    };
    /* 0x00 */ unsigned int m_rgba;
};
#pragma cpp_extensions reset

// A pair of floats (a size, a position or a texture coordinate)
struct Vector2 {
    // 0x801F6598
    Vector2() {}
    Vector2(float a_valueX, float a_valueY) : x(a_valueX), y(a_valueY) {}

    /* 0x00 */ float x;
    /* 0x04 */ float y;
};

// A node of a screen's file: an element with its attributes
struct LayoutElement {
    XmlAttributes* GetAttributes() { return &m_attributes; }

    /* 0x00 */ int m_link[2];  // in its parent's list of children
    /* 0x08 */ XmlAttributes m_attributes;
};

// A widget on a screen, with an optional parent and children
class Widget {
public:
    Widget(const String& a_name);
    virtual ~Widget();
    // Sets it up from its element of a screen's file
    virtual bool Load(LayoutElement* a_element);
    // Initialises it
    virtual bool Init();
    // Steps it on by a_dt, draws it and releases it
    virtual bool Update(float a_dt);
    virtual bool Draw(RwMatrixTag* a_matrix, unsigned int a_depth);
    virtual bool Release();
    // Copies it onto a_dest
    virtual bool CopyTo(Widget* a_dest);
    // 0x801EAF2C
    // Sets its size
    virtual void SetExtents(const Vector2* a_size) {
        m_extents = *a_size;
    }
    // 0x80198F08
    // Shows or hides it
    virtual void SetVisible(bool a_visible) {
        m_isVisible = a_visible;
    }
    // 0x80198F10
    // Its type
    virtual int GetType() {
        return WT_DUMMY;
    }
    virtual void SetLayout(DisplayLayout* a_layout);  // sets its screen
    virtual bool CheckLoaded();                         // whether it has loaded
    // Adds a child, and takes out one (by name or widget) or all
    virtual bool AttachChild(Widget* a_child);
    virtual bool DetachChild(const String& a_name);
    virtual bool DetachChild(Widget* a_child);
    virtual bool DetachChildren();
    virtual bool HasParent();  // whether it has a parent
    virtual void ClearParent();
    virtual void SetParent(Widget* a_parent);

    // Its fade times its parents' and its screen's
    float GetHierachyFade();
    void BringToFront();
    void SendToBack();
    void SetPosRelativeToParent(bool a_relative, bool a_fromAnchor);
    Widget* GetChildByName(const String& a_name);
    Widget* GetChildByIndex(int a_index);
    WidgetEffect* GetEffect(int a_kind);
    bool HasEffect(int a_type);
    void StopEffect(int a_kind);
    void DeleteEffects();
    gmUserObject* GetScriptObject();  // its script object
    void ClearScriptObject();
    // 0x801EAF24
    // Its screen
    DisplayLayout* GetLayout() const {
        return m_layout;
    }

    bool ReadNumberList(XmlAttributes* a_attributes, const String& a_name, NumberArray<float>* a_out);
    // Deletes it, after its children if asked
    void Destroy(bool a_children);

    // Changes over a_time (at once if it's 0), by effects
    void SetAlpha(float a_alpha, float a_time);
    void SetRGB(const WidgetColor* a_color, float a_time);
    void SetPosition(float a_posX, float a_posY, float a_time, int a_ease);
    void SetRotation(float a_angle, float a_time, int a_ease);
    void SetSpin(float a_speed, float a_time);
    void StopSpin(float a_time);
    // Rock swings the angle; throb and wobble pulse the scale
    void SetRock(float a_angle, float a_period, float a_time);
    void StopRock(float a_time);
    void SetScale(float a_scaleX, float a_scaleY, float a_time, int a_ease);
    void SetScaleX(float a_scaleX, float a_time, int a_ease);
    void SetScaleY(float a_scaleY, float a_time, int a_ease);
    void SetThrob(float a_min, float a_max, float a_period, float a_time);
    void StopThrob(float a_time);
    void SetWobble(float a_min, float a_max, float a_period, float a_time);
    void StopWobble(float a_time);
    void SetFlash(float a_period);
    void StopFlash(bool a_visible);
    // Changes the justification without moving it
    void ChangeJustify(int a_justify);

    // Sets the value at once, stopping the effects that change it
    void SetPositionNow(float a_posX, float a_posY) {
        StopEffect(EFFECT_KIND_POSITION);
        m_x = a_posX;
        m_y = a_posY;
        m_drawX = a_posX;
        m_drawY = a_posY;
    }
    // Sets the parent's point it hangs from, without moving it there
    void SetParentAnchor(float a_anchorX, float a_anchorY) {
        m_parentAnchorX = a_anchorX;
        m_parentAnchorY = a_anchorY;
    }
    void SetColorNow(const WidgetColor& a_color) {
        StopEffect(EFFECT_KIND_COLOR);
        m_color = a_color;
    }
    void SetAlphaNow(float a_alpha);
    bool IsSprite() {
        return GetType() == WT_TEXTURE ? true : false;
    }
    // For the effects themselves: these leave the effects running
    WidgetColor GetColor() const { return m_color; }
    void Recolor(WidgetColor a_color) {
        m_color = a_color;
    }
    void MoveTo(float a_posX, float a_posY) {
        m_x = a_posX;
        m_y = a_posY;
    }
    void MoveTo(const Vector2& a_position) {
        m_x = a_position.x;
        m_y = a_position.y;
    }
    void ScaleTo(float a_scaleX, float a_scaleY) {
        m_scaleX = a_scaleX;
        m_scaleY = a_scaleY;
    }
    void ScaleTo(const Vector2& a_scale) {
        m_scaleX = a_scale.x;
        m_scaleY = a_scale.y;
    }
    void SetScaleNow(float a_scaleX, float a_scaleY) {
        StopEffect(EFFECT_KIND_SCALE);
        m_scaleX = a_scaleX;
        m_scaleY = a_scaleY;
    }

    /* 0x04 */ DisplayLayout* m_layout;  // its screen
    /* 0x08 */ Widget* m_parent;         // its parent
    /* 0x0C */ WidgetArray m_children;  // its children
    /* 0x1C */ gmUserObject* m_scriptObject;
    /* 0x20 */ String m_name;  // its name
    /* 0x24 */ float m_x;   // position
    /* 0x28 */ float m_y;
    /* 0x2C */ float m_drawX;  // where it's drawn (the screen works it out)
    /* 0x30 */ float m_drawY;
    /* 0x34 */ float m_parentAnchorX;  // the point of the parent it hangs from, in parts of the parent's size
    /* 0x38 */ float m_parentAnchorY;
    /* 0x3C */ float m_rotation;  // radians
    /* 0x40 */ Vector2 m_extents;     // size
    /* 0x48 */ float m_scaleX;
    /* 0x4C */ float m_scaleY;
    /* 0x50 */ WidgetColor m_color;  // colour; the alpha byte isn't used
    /* 0x54 */ float m_alpha;
    /* 0x58 */ float m_fade;  // counts for its children too
    /* 0x5C */ ListLink m_effects;
    /* 0x64 */ int m_state;    // WidgetLoadState
    /* 0x68 */ int m_justify;  // WidgetJustify
    /* 0x6C */ bool m_disabled;
    /* 0x6D */ bool m_isVisible;
    /* 0x6E */ bool m_useLayout;  // placed by its screen's column
    /* 0x6F */ bool m_isLoaded;        // loaded
    /* 0x70 */ bool m_isInitialised;
    /* 0x71 */ bool m_posRelativeToParent;
    /* 0x72 */ bool m_rotationRelativeToParent;
    /* 0x73 */ bool m_useParentAnchor;  // the position is from the anchor point
};

// Sets the parent's point that a_widget hangs from
inline void SetWidgetAnchor(Widget* a_widget, float a_anchorX, float a_anchorY) {
    a_widget->m_parentAnchorX = a_anchorX;
    a_widget->m_parentAnchorY = a_anchorY;
}

// Registers the widgets' script type and functions
void BindWidgetLib(gmMachine* a_machine);

// Sets the widget's colour at once
inline void SetWidgetColor(Widget* a_widget, int a_red, int a_green, int a_blue, int a_alpha) {
    WidgetColor color;
    color.m_red = a_red;
    color.m_green = a_green;
    color.m_blue = a_blue;
    color.m_alpha = a_alpha;
    a_widget->SetRGB(&color, 0.0f);
}

// Sets the widget's colour, wholly transparent
template <class Channel>
inline void SetHiddenColor(Widget* a_widget, const Channel* a_rgb) {
    WidgetColor color;
    color.m_red = a_rgb[0];
    color.m_green = a_rgb[1];
    color.m_blue = a_rgb[2];
    color.m_alpha = 0;
    a_widget->SetRGB(&color, 0.0f);
}

#endif
