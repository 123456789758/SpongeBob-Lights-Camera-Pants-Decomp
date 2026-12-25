// The file name is made up (the original's isn't known).
// The text widget: it takes a string (by name from the string tables, or as given), wraps it to its
// width in its font and draws the lines in the world with a shadow, plain, wobbling or in the other
// styles, and sizes itself to them. The names are made up.
// NON-MATCHING: 3 functions
#include "game/ui/widgets/unk_801F377C.h"
#include "game/ui/unk_801E1008.h"
#include "game/ui/unk_801E47AC.h"
#include "game/ui/widgets/unk_801F2C78.h"
#include "engine/system/unk_80020014.h"
#include "engine/objects/unk_80021BB0.h"
#include "engine/scripts/unk_8006D004.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/text/unk_800A14C0.h"
#include <math.h>
#include <string.h>

static inline Struct_801F_Color fn_getTextColor() {
    // NON-MATCHING: first draft
    Struct_801F_Color color;
    color.unk0 = lbl_804E6914;
    color.unk1 = lbl_804E6915;
    color.unk2 = lbl_804E6916;
    color.unk3 = lbl_804E6917;
    return color;
}

// Called before a font is taken on (if set)
void (*lbl_804E6A70)();

// 0x801F377C
Struct_801F377C::Struct_801F377C(const Struct_8009A2A8& name) : Struct_801E8300(name) {
    unkCC = false;
    unkB0 = 0.0f;
    unkB4 = 0.0f;
    unkB8 = 0.0f;
    unkBC = 0;
    unkC0 = 1.0f;
    unkC4 = 1.0f;
    unk78 = "";
    unk7C = "";
    unkCD = false;
    fn_801F4774("SBSpongeBoy.fon");
    unk94 = 0;
    unk98.unk0 = 0.01f;
    unk98.unk4 = 0.05f;
    unkA0 = -0.03f;
    unkA4 = -0.03f;
    unkA8.unk3 = 0xFF;
    unkA8.unk0 = 0;
    unkA8.unk1 = 0;
    unkA8.unk2 = 0;
    unkAC = 0;
    unk74 = 0;
    unkC8 = 1.0f;
}

// 0x801F38D4
Struct_801F377C::~Struct_801F377C() {
    fn_vt1C();
}

// 0x801F3984
bool Struct_801F377C::fn_vt10() {
    if (unk70) {
        return true;
    }
    return Struct_801E8300::fn_vt10();
}

// 0x801F39B8
// Wraps the text again if it's changed, and sizes it again if the view has
bool Struct_801F377C::fn_vt14(float dt) {
    if (fn_vt48() && unk8->unk6C) {
        return Struct_801E8300::fn_vt14(dt);
    }
    if (!unk6C && unkCC && !fn_801F47C8()) {
        return false;
    }
    if (unk4->unk1C != 0 && unk4->unk1C != unk74) {
        fn_801F4E08(unk4->unk1C);
    }
    return Struct_801E8300::fn_vt14(dt);
}

// Moves p by s along dir
static inline void fn_step(Struct_80007C74& p, const Struct_80007C74& dir, float s) {
    p.x += dir.x * s;
    p.y += dir.y * s;
    p.z += dir.z * s;
}

// 0x801F3A84
// Draws the lines
bool Struct_801F377C::fn_vt18(RwMatrix* m, unsigned int depth) {
    // NON-MATCHING: first draft
    if (fn_vt48() && unk8->unk6C) {
        return Struct_801E8300::fn_vt18(m, 0);
    }
    if (!unk6C && unk6D) {
        Struct_801F_Color color = fn_drawColor(this);
        if (color.unk3 != 0) {
            Struct_80031DC8_Matrix mat = *m;
            Struct_801E47AC* view = unk4->unk1C;
            fn_moveBy(mat, unk2C, unk30, 0.0f);
            float height = view->fn_vt8C();
            fn_scaleBy(mat, 1.0f, height, 1.0f);
            fn_turnBy(mat, unk72 ? unk8->unk3C + unk3C : unk3C);
            fn_scaleBy(mat, unk48 * unkC8, unk4C * unkC8 / height, 1.0f);
            float y = 0.0f;
            if (unk68 % 3 == 2) {
                y = -unk40.unk4;
            } else if (unk68 % 3 == 1) {
                y = -unk40.unk4 * 0.5f;
            }
            fn_800A3DA8(*(unsigned int*)&color);
            fn_800A1AB0(unk90.unk0);
            fn_800A5398(unkAC);
            int align = unk68 / 3;
            Struct_80007C74 origin(0.0f, y + unkB0, 0.0f);
            fn_placeBy(mat, origin);
            if (depth != 0) {
                origin.z += 0.5f * depth;
            }
            Struct_80007C74 right(mat.unk0);
            Struct_80007C74 up(mat.unk10);
            float sx = 1.0f / unk4->unk1C->fn_vt80();
            Struct_801E47AC* v = unk4->unk1C;
            float sy = height / view->fn_vt88();
            sy = 1.0f / v->fn_vt84() * sy;
            for (int i = 0; i < (int)unk80.unk4; i++) {
                switch (unk94) {
                case 1: {
                    fn_800A1B68(true, true);
                    Struct_80007C74 down = -up;
                    fn_800A2E78(sx, sy, unk98.unk0, unk98.unk4, unk80[i], &origin, &right, &down, align);
                    break;
                }
                case 2:
                    fn_800A1B68(true, false);
                    fn_801F4224(sx, sy, unk80[i], &origin, &right, &up, align, false);
                    break;
                case 3:
                    fn_800A1B68(true, false);
                    fn_801F4224(sx, sy, unk80[i], &origin, &right, &up, align, true);
                    break;
                case 4: {
                    fn_800A1B68(true, false);
                    Struct_80007C74 down = -up;
                    fn_800A25A0(sx, sy, unk80[i], &origin, &right, &down, align);
                    break;
                }
                case 0:
                default: {
                    fn_800A1B68(true, true);
                    Struct_80007C74 down = -up;
                    fn_800A25A0(sx, sy, unk80[i], &origin, &right, &down, align);
                    break;
                }
                }
                fn_step(origin, up, unkB8);
            }
            fn_800A1B68(false, false);
        }
    }
    return Struct_801E8300::fn_vt18(m, 0);
}

// 0x801F4224
// Draws a line's shadow and then the line
void Struct_801F377C::fn_801F4224(float sx, float sy, const unsigned short* text,
                                  const Struct_80007C74* pos, const Struct_80007C74* right,
                                  const Struct_80007C74* up, int align, bool wobble) {
    Struct_801F_Color saved = fn_getTextColor();
    float a = unk54;
    int alpha = (int)(255.0f * a * fn_801EA3AC());
    Struct_80007C74 shadow = *pos;
    fn_step(shadow, *right, unkA0 * sx);
    fn_step(shadow, *up, unkA4 * sy);
    shadow.z += 1.5f * unkA0;
    fn_800A3DC8(unkA8.unk0, unkA8.unk1, unkA8.unk2, alpha);
    if (wobble) {
        Struct_80007C74 down = -*up;
        fn_800A2E78(sx, sy, unk98.unk0, unk98.unk4, text, &shadow, right, &down, align);
    } else {
        Struct_80007C74 down = -*up;
        fn_800A25A0(sx, sy, text, &shadow, right, &down, align);
    }
    fn_800A3DC8(saved.unk0, saved.unk1, saved.unk2, alpha);
    if (wobble) {
        Struct_80007C74 down = -*up;
        fn_800A2E78(sx, sy, unk98.unk0, unk98.unk4, text, pos, right, &down, align);
    } else {
        Struct_80007C74 down = -*up;
        fn_800A25A0(sx, sy, text, pos, right, &down, align);
    }
}

// 0x801F44C0
// Lets go of its lines and its font
bool Struct_801F377C::fn_vt1C() {
    fn_801F46EC();
    if (unkCD && fn_800A1A08(unk90.unk0) != 0) {
        fn_8002084C(unk90.unk0);
        unkCD = false;
    }
    return Struct_801E8300::fn_vt1C();
}

// 0x801F4520
// Sets it up from its element: the string ("id") and the font
bool Struct_801F377C::fn_vt0C(Struct_801E890C_Element* e) {
    if (Struct_801E8300::fn_vt0C(e)) {
        Struct_8009EB0C* params = &e->unk8;
        Struct_8009A2A8 id(params->fn_8009EB0C("id"));
        fn_vt54(id);
        Struct_8009A2A8 font(params->fn_8009EB0C("font"));
        if (font.fn_length() != 0) {
            fn_801F4774(font);
        } else {
            return false;
        }
        return true;
    }
    return false;
}

// 0x801F4620
// Keeps each line of the wrapped text
void fn_801F4620(void* user, const unsigned short* line, int, int, int, bool) {
    if (line != 0 && *line != 0) {
        ((Struct_801F377C*)user)->fn_801F4654(line);
    }
}

// 0x801F4654
// Keeps a copy of a wrapped line
void Struct_801F377C::fn_801F4654(const unsigned short* line) {
    int n = fn_8006DCF8(line);
    unsigned short* copy = (unsigned short*)fn_800959F4((n + 1) * sizeof(unsigned short), 0);
    fn_8006DCBC(copy, line);
    unk80.fn_80009A94(copy);
}

// 0x801F46EC
// Frees the lines
void Struct_801F377C::fn_801F46EC() {
    for (unsigned int i = 0; i < unk80.unk4; i++) {
        fn_80095A24(unk80.unk0[i]);
    }
    unk80.fn_resize(0);
}

// 0x801F4774
// Sets the font
void Struct_801F377C::fn_801F4774(const Struct_8009A2A8& font) {
    if (stricmp(unk90.unk0, font.unk0) != 0) {
        fn_801F4CA0(font);
    }
}

// How many characters text has
static inline int fn_wideLength(const unsigned short* text) {
    int n = 0;
    while (*text != 0) {
        text++;
        n++;
    }
    return n;
}

// 0x801F47C8
// Looks the string up, wraps the text to the width and sizes itself to the lines
bool Struct_801F377C::fn_801F47C8() {
    // NON-MATCHING: first draft
    const unsigned short* text = 0;
    unsigned short* buffer = 0;
    unkC8 = 1.0f;
    if (unk78.fn_length() != 0) {
        if (!fn_8006E144(unk78.unk0, &text, &unkC8)) {
            unk64 = 0;
            unkCC = false;
            unk7C = unk78;
            unk78.fn_8009A2FC();
        } else {
            if (unkC8 < 0.001f) {
                unkC8 = 0.001f;
            }
            int n = fn_wideLength(text);
            if (n > 0) {
                char* out = unk7C.fn_8009BB80(n);
                for (int i = 0; i < n; i++) {
                    out[i] = (char)text[i];
                }
                unk7C.fn_8009BC10(-1);
            } else {
                unk7C = Struct_8009A2A8::fn_empty();
            }
        }
    }
    if (unk78.fn_length() == 0) {
        int length = unk7C.fn_length();
        buffer = (unsigned short*)fn_800959F4((length + 1) * sizeof(unsigned short), 0);
        for (int i = 0; i < length; i++) {
            buffer[i] = (unsigned char)unk7C.unk0[i];
        }
        buffer[length] = 0;
        text = buffer;
    }
    if (text == 0) {
        unk64 = 0;
        unkCC = false;
        return false;
    }
    Struct_801E47AC* view = unk4->unk1C;
    view->fn_vt80();
    float height = view->fn_vt88();
    float scale = view->fn_vt8C();
    float ratio = scale / height;
    ratio = 1.0f / view->fn_vt84() * ratio;
    fn_800A1AB0(unk90.unk0);
    fn_800A5398(unkAC);
    int top;
    int bottom;
    fn_800A3DDC(text, &unkBC, &top, &bottom);
    unkB0 = top * ratio;
    unkB4 = bottom * ratio;
    unkB8 = unkC0 * ratio + (unkB0 - unkB4);
    fn_801F46EC();
    fn_800A3F74(text, (int)(float)floor(unkC4 / unkC8 * view->fn_vt80()), fn_801F4620, this);
    if (buffer != 0) {
        fn_80095A24(buffer);
    }
    fn_801F4E08(view);
    unkCC = false;
    return true;
}

// 0x801F4CA0
// Lets go of its font and takes on another
bool Struct_801F377C::fn_801F4CA0(const Struct_8009A2A8& font) {
    if (unkCD && fn_800A1A08(unk90.unk0) != 0) {
        fn_8002084C(unk90.unk0);
        unkCD = false;
    }
    if (lbl_804E6A70 != 0) {
        lbl_804E6A70();
    }
    bool ok = fn_80020510(font.unk0);
    if (!ok) {
        return false;
    }
    unk90 = font;
    unkCD = true;
    unkCC = true;
    return true;
}

// 0x801F4D48
// Copies it onto dst
bool Struct_801F377C::fn_vt20(Struct_801E8300* dst) {
    if (Struct_801E8300::fn_vt20(dst) && dst != 0 && dst->fn_vt2C() == 0 && dst != 0) {
        Struct_801F377C* text = (Struct_801F377C*)dst;
        text->unk78 = unk78;
        text->unk7C = unk7C;
        text->unkC8 = unkC8;
        text->unkCC = true;
        return true;
    }
    return false;
}

// 0x801F4DE8
bool Struct_801F377C::fn_vt34() {
    unk64 = 2;
    unk6F = true;
    return true;
}

// 0x801F4E00
void Struct_801F377C::fn_801F4E00(int spacing) {
    unkAC = spacing;
}

// 0x801F4E08
// Works out its size from the lines, for a view
void Struct_801F377C::fn_801F4E08(Struct_801E47AC* view) {
    // NON-MATCHING: first draft
    unk74 = view;
    float sx = 1.0f / view->fn_vt80();
    view->fn_vt88();
    view->fn_vt8C();
    view->fn_vt84();
    int n = unk80.unk4;
    float width = unkBC * sx;
    float height = unkB0 - unkB4;
    if (n > 1) {
        int widest = 0;
        for (unsigned int i = 0; i < unk80.unk4; i++) {
            int w = fn_800A3ED0(unk80[i]);
            if (widest < w) {
                widest = w;
            }
        }
        width = sx * widest;
        height = unkB8 * (n - 1) + height;
    }
    Struct_801F_Size size;
    size.unk0 = width;
    size.unk4 = height;
    fn_vt24(&size);
}

// 0x801F4F88
// The text widget's type
int Struct_801F377C::fn_vt2C() {
    return 0;
}

// 0x801F4F90
// The text widget's string name
const Struct_8009A2A8* Struct_801F377C::fn_vt58() {
    return &unk78;
}
