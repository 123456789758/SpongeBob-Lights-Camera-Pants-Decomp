#ifndef GAME_UNK_801F377C_H
#define GAME_UNK_801F377C_H

#include "game/ui/widgets/unk_801EB138.h"
#include "engine/objects/unk_80021BB0.h"
#include <math.h>

class Struct_801E47AC;

// The text widget (unk_801F377C.cpp). The names are made up.

// Moves m by (x, y, z) along its own axes
static inline void fn_moveBy(RwMatrixTag& m, float x, float y, float z) {
    m.pos.x += m.right.x * x + m.up.x * y + m.at.x * z;
    m.pos.y += m.right.y * x + m.up.y * y + m.at.y * z;
    m.pos.z += m.right.z * x + m.up.z * y + m.at.z * z;
}

// Scales m along its own axes
static inline void fn_scaleBy(RwMatrixTag& m, float x, float y, float z) {
    m.right.x *= x;
    m.right.y *= x;
    m.right.z *= x;
    m.up.x *= y;
    m.up.y *= y;
    m.up.z *= y;
    m.at.x *= z;
    m.at.y *= z;
    m.at.z *= z;
}

// Turns m about its third axis
static inline void fn_turnBy(RwMatrixTag& m, float angle) {
    float s = sinf(angle);
    float c = cosf(angle);
    float x = m.right.x;
    m.right.x = m.right.x * c + m.up.x * s;
    m.up.x = x * -s + m.up.x * c;
    float y = m.right.y;
    m.right.y = m.right.y * c + m.up.y * s;
    m.up.y = y * -s + m.up.y * c;
    float z = m.right.z;
    m.right.z = m.right.z * c + m.up.z * s;
    m.up.z = z * -s + m.up.z * c;
}

// Puts v, given in m's axes, in the world
static inline void fn_placeBy(const RwMatrixTag& m, RwV3d& v) {
    float x = m.pos.x + (v.x * m.right.x + v.y * m.up.x + v.z * m.at.x);
    float y = m.pos.y + (v.x * m.right.y + v.y * m.up.y + v.z * m.at.y);
    float z = m.pos.z + (v.x * m.right.z + v.y * m.up.z + v.z * m.at.z);
    v.x = x;
    v.y = y;
    v.z = z;
}
static inline void fn_placeBy(const RwMatrixTag& m, Struct_80007C74& v) {
    float x = m.pos.x + (v.x * m.right.x + v.y * m.up.x + v.z * m.at.x);
    float y = m.pos.y + (v.x * m.right.y + v.y * m.up.y + v.z * m.at.y);
    float z = m.pos.z + (v.x * m.right.z + v.y * m.up.z + v.z * m.at.z);
    v.x = x;
    v.y = y;
    v.z = z;
}

static inline void fn_setVector(RwV3d& v, float x, float y, float z) {
    v.x = x;
    v.y = y;
    v.z = z;
}

// How far a widget is turned: with the one it's in, if it follows it
static inline float fn_angleOf(Struct_801E8300* widget) {
    if (widget->unk72) {
        return widget->unk8->unk3C + widget->unk3C;
    }
    return widget->unk3C;
}

static inline float fn_getAlpha(Struct_801E8300* widget) {
    return widget->unk54;
}

// The widget's colour, its alpha worked out from the widgets it's in
static inline Struct_801F_Color fn_drawColor(Struct_801E8300* widget) {
    Struct_801F_Color color = widget->unk50;
    color.unk3 = (unsigned char)(255.0f * fn_getAlpha(widget) * widget->fn_801EA3AC());
    return color;
}

// How far a text's letters jiggle, across and down
struct Struct_801F377C_Jiggle {
    /* 0x00 */ float unk0;
    /* 0x04 */ float unk4;
};

// A widget drawing wrapped text in a font
class Struct_801F377C : public Struct_801E8300 {
public:
    Struct_801F377C(const Struct_8009A2A8& name);
    virtual ~Struct_801F377C();
    virtual bool fn_vt0C(Struct_801E890C_Element* e);
    virtual bool fn_vt10();
    virtual bool fn_vt14(float dt);
    virtual bool fn_vt18(RwMatrixTag* m, unsigned int depth);
    virtual bool fn_vt1C();
    virtual bool fn_vt20(Struct_801E8300* dst);
    virtual int fn_vt2C();
    virtual bool fn_vt34();
    // 0x801F2C24
    // Sets its string's id
    virtual void fn_vt54(const Struct_8009A2A8& id) {
        unk78 = id;
        unk7C = "";
        fn_801F47C8();
    }
    virtual const Struct_8009A2A8* fn_vt58();
    // 0x801F2BD8
    // Sets its text
    virtual void fn_vt5C(const Struct_8009A2A8& text) {
        unk7C = text;
        unk78 = "";
        fn_801F47C8();
    }
    // 0x801F2C70
    // Its text
    virtual const Struct_8009A2A8* fn_vt60() { return &unk7C; }

    // Draws a line with its shadow
    void fn_801F4224(float sx, float sy, const unsigned short* text, const Struct_80007C74* pos,
                     const Struct_80007C74* right, const Struct_80007C74* up, int align, bool wobble);
    // Keeps a copy of a wrapped line
    void fn_801F4654(const unsigned short* line);
    // Frees the lines
    void fn_801F46EC();
    // Sets the font
    void fn_801F4774(const Struct_8009A2A8& font);
    // Wraps the text into lines
    bool fn_801F47C8();
    bool fn_801F4CA0(const Struct_8009A2A8& font);
    void fn_801F4E00(int spacing);
    // Works out its size from the lines
    void fn_801F4E08(Struct_801E47AC* view);
    // Sets how far its letters jiggle
    void fn_setJiggle(Struct_801F_Size jiggle) {
        unk98.unk0 = jiggle.unk0;
        unk98.unk4 = jiggle.unk4;
    }

    /* 0x74 */ Struct_801E47AC* unk74;  // the view it was sized for
    /* 0x78 */ Struct_8009A2A8 unk78;  // the string's name
    /* 0x7C */ Struct_8009A2A8 unk7C;  // the text
    /* 0x80 */ Struct_80009A94<unsigned short*> unk80;  // the wrapped lines
    /* 0x90 */ Struct_8009A2A8 unk90;  // the font
    /* 0x94 */ int unk94;  // the style
    /* 0x98 */ Struct_801F377C_Jiggle unk98;
    /* 0xA0 */ float unkA0;  // shadow offset
    /* 0xA4 */ float unkA4;
    /* 0xA8 */ Struct_801F_Color unkA8;  // shadow colour
    /* 0xAC */ int unkAC;  // letter spacing
    /* 0xB0 */ float unkB0;  // the first line's offset, the line's descent and height
    /* 0xB4 */ float unkB4;
    /* 0xB8 */ float unkB8;
    /* 0xBC */ int unkBC;  // the widest line
    /* 0xC0 */ float unkC0;  // line spacing
    /* 0xC4 */ float unkC4;  // wrap width multiplier
    /* 0xC8 */ float unkC8;  // the string's scale
    /* 0xCC */ bool unkCC;  // needs wrapping
    /* 0xCD */ bool unkCD;  // holds its font
};

#endif
