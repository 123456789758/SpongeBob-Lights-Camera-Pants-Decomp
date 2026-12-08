// The file name is made up (the original's isn't known).
// The text drawing: the fonts in use (each holds its font file and finds its pages' textures), and
// the text queued on each page as glyph quads, on the screen or in the world (flat, or with the
// letters wobbling), drawn all at once at the end of a frame. Also measures and word wraps text. The
// names are made up.
// NON-MATCHING: the world text (fn_800A25A0, fn_800A2E78) differs in register allocation and operand order; the
// word wrap, the first-line width, the screen text, the batch mode and the page draw are close; the page
// array's fn_add and its placement-construct helper (fn_800A61E8) aren't matched.
#include "engine/unk_800A14C0.h"
#include "engine/unk_8009597C.h"
#include "engine/unk_8009A140.h"

// RenderWare's raster and texture (only the parts used)
struct RwRaster {
    RwRaster* unk0;
    unsigned char* unk4;
    unsigned char* unk8;
    int unkC;
    int unk10;
};
struct RwTexture {
    RwRaster* unk0;
};

// RenderWare's matrix, and its camera (only the parts used): its projection (1: perspective), view
// matrix, raster, and its frustum's planes (a normal and distance each)
struct RwMatrix {
    RwV3d unk0;
    unsigned int unkC;
    RwV3d unk10;
    unsigned int unk1C;
    RwV3d unk20;
    unsigned int unk2C;
    RwV3d unk30;
    unsigned int unk3C;
};
struct Struct_800A14C0_Plane {
    RwV3d unk0;
    float unkC;
    unsigned char unk10[4];
};
struct RwCamera {
    int unk0[5];
    int unk14;
    int unk18[2];
    RwMatrix unk20;
    RwRaster* unk60;
    int unk64[(0x94 - 0x64) / 4];
    Struct_800A14C0_Plane unk94[6];
};

extern "C" {
RwCamera* RwCameraBeginUpdate(RwCamera* camera);
RwCamera* RwCameraEndUpdate(RwCamera* camera);
RwV3d* RwV3dTransformPoint(RwV3d* out, const RwV3d* p, const RwMatrix* m);
void* RwIm3DTransform(void* vertices, int count, RwMatrix* ltm, int flags);
bool RwIm3DRenderIndexedPrimitive(int type, unsigned short* indices, int count);
bool RwIm3DEnd();
struct RwTexture* RwTexDictionaryFindNamedTexture(RwTexDictionary* dict, const char* name);
// The glyph for a character in a font file (0 if it has none)
const Struct_800B0018* fn_800B0018(Struct_800AFC88* font, short c);
}

// The length of a wide string
int fn_8006DCF8(const unsigned short* s);

// RenderWare's engine: the screen's nearest z, the device's render state setter and its 2D indexed
// drawing
struct Struct_800A14C0_Engine {
    int unk0[6];
    float unk18;
    int unk1C;
    bool (*unk20)(int state, int value);
    int unk24[4];
    bool (*unk34)(int type, Struct_800A14C0_Vertex2D* vertices, int count, unsigned short* indices,
                  int indexCount);
};
extern "C" Struct_800A14C0_Engine* RwEngineInstance;

// The time the last frame took
extern float lbl_804E678C;

// The extra space between letters, how fast the letters wobble, the two wobbles' phases, the font
// file drawn with, the text colour and the camera
static int lbl_804E6928;
static float lbl_804E6924;
static float lbl_804E6920;
static float lbl_804E691C;
static Struct_800AFC88* lbl_804E6918;
static unsigned char lbl_804E6917;
static unsigned char lbl_804E6916;
static unsigned char lbl_804E6915;
static unsigned char lbl_804E6914;
static RwCamera* lbl_804E6910;
// The index of the font drawn with, and the text scale
static int lbl_804E56AC = -1;
static float lbl_804E56A8 = 1.0f;
static int lbl_804C0F8C[4];
// The fonts in use
static Struct_80009A94<Struct_800A4F6C*> lbl_804C0F7C;

// Forgets the font, camera and colour
static inline void fn_resetState() {
    lbl_804C0F8C[0] = -1;
    lbl_804E56AC = -1;
    lbl_804E6918 = 0;
    lbl_804E6910 = 0;
    lbl_804C0F8C[1] = -1;
    lbl_804C0F8C[2] = -1;
    lbl_804C0F8C[3] = -1;
    lbl_804E56A8 = 1.0f;
    lbl_804E6914 = 0xFF;
    lbl_804E6915 = 0xFF;
    lbl_804E6916 = 0xFF;
    lbl_804E6917 = 0xFF;
}

void fn_800A14C0() {
    // NON-MATCHING: register allocation
    fn_resetState();
    lbl_804E6924 = 4.0f;
    lbl_804E691C = 0.0f;
    lbl_804E6920 = 180.0f;
    lbl_804E6928 = 0;
}

void fn_800A1524() {
    for (unsigned int i = 0; i < lbl_804C0F7C.unk4; i++) {
        delete lbl_804C0F7C.unk0[i];
    }
    lbl_804C0F7C.fn_clear();
    fn_resetState();
}

void fn_800A1608(RwCamera* camera) {
    lbl_804E6910 = camera;
}

void fn_800A1610(bool update) {
    if (lbl_804E6910 != 0) {
        bool empty = true;
        for (unsigned int i = 0; i < lbl_804C0F7C.unk4; i++) {
            if (!lbl_804C0F7C.unk0[i]->fn_800A5164()) {
                empty = false;
                break;
            }
        }
        if (!empty) {
            if (update) {
                RwCameraBeginUpdate(lbl_804E6910);
            }
            RwEngineInstance->unk20(29, 8);
            RwEngineInstance->unk20(8, 0);
            RwEngineInstance->unk20(6, 0);
            RwEngineInstance->unk20(9, 1);
            RwEngineInstance->unk20(10, 5);
            RwEngineInstance->unk20(11, 6);
            RwEngineInstance->unk20(20, 1);
            for (unsigned int i = 0; i < lbl_804C0F7C.unk4; i++) {
                lbl_804C0F7C.unk0[i]->fn_800A5100();
                lbl_804C0F7C.unk0[i]->fn_800A51C8();
            }
            lbl_804E691C += (float)sin(lbl_804E678C * lbl_804E6924);
            lbl_804E6920 += (float)sin(lbl_804E678C * (2.0f * lbl_804E6924));
            if (update) {
                RwCameraEndUpdate(lbl_804E6910);
            }
            lbl_804E6910 = 0;
        }
    }
}

bool fn_800A17EC(Struct_800AFC88* info) {
    for (unsigned int i = 0; i < lbl_804C0F7C.unk4; i++) {
        if (lbl_804C0F7C.unk0[i]->unk4 == info) {
            lbl_804C0F7C.unk0[i]->unk0++;
            return true;
        }
    }
    Struct_800A4F6C* font = new Struct_800A4F6C;
    if (!font->fn_800A5000(info)) {
        delete font;
        return false;
    }
    lbl_804C0F7C.fn_80009A94(font);
    return true;
}

bool fn_800A1908(Struct_800AFC88* info) {
    // NON-MATCHING: comparisons, branch layout; register allocation (2 more instructions than the original)
    unsigned int i;
    for (i = 0; i < lbl_804C0F7C.unk4; i++) {
        if (lbl_804C0F7C.unk0[i]->unk4 == info) {
            break;
        }
    }
    if (i == lbl_804C0F7C.unk4) {
        return false;
    }
    if (--lbl_804C0F7C.unk0[i]->unk0 == 0) {
        if (lbl_804E6918 == info) {
            lbl_804E6918 = 0;
            lbl_804E56AC = -1;
        }
        delete lbl_804C0F7C.unk0[i];
        lbl_804C0F7C.fn_removeAt(i);
    }
    return true;
}

Struct_800AFC88* fn_800A1A08(const char* name) {
    for (unsigned int i = 0; i < lbl_804C0F7C.unk4; i++) {
        if (stricmp(lbl_804C0F7C.unk0[i]->unk4->unk24, name) == 0) {
            return lbl_804C0F7C.unk0[i]->unk4;
        }
    }
    return 0;
}

bool fn_800A1AB0(const char* name) {
    for (unsigned int i = 0; i < lbl_804C0F7C.unk4; i++) {
        if (stricmp(lbl_804C0F7C.unk0[i]->unk4->unk24, name) == 0) {
            lbl_804E56AC = i;
            lbl_804E6918 = lbl_804C0F7C.unk0[i]->unk4;
            return true;
        }
    }
    return false;
}

void fn_800A1B60(float scale) {
    lbl_804E56A8 = scale;
}

// Draws the quads that come next the given way (starting a new batch if the last one is drawn another
// way)
static inline void fn_setMode(Struct_80009A94<Struct_800A14C0_Batch>& batches, bool blend, bool twoPass) {
    Struct_800A14C0_Batch& last = batches.unk0[batches.unk4 - 1];
    if (last.fn_isSame(blend, twoPass)) {
        return;
    }
    if (last.unk4 == 0) {
        if (batches.unk4 - 1 != 0 && batches.unk0[batches.unk4 - 2].fn_isSame(blend, twoPass)) {
            batches.unk4--;
            return;
        }
        last.unk0 = blend;
        last.unk1 = twoPass;
    } else {
        Struct_800A14C0_Batch& b = batches.fn_add();
        b.unk0 = blend;
        b.unk1 = twoPass;
        b.unk4 = 0;
    }
}

// Empties the queue, leaving one empty batch with no blending
static inline void fn_reset(Struct_80009A94<Struct_800A14C0_Batch>& batches) {
    Struct_800A14C0_Batch& b = batches.fn_add();
    b.unk0 = false;
    b.unk1 = false;
    b.unk4 = 0;
}

void fn_800A1B68(bool blend, bool twoPass) {
    // NON-MATCHING: loads and stores, integer arithmetic, branch layout; register allocation (4 fewer instructions than the original)
    if (lbl_804E6918 == 0) {
        return;
    }
    Struct_800A4F6C* font = lbl_804C0F7C.unk0[lbl_804E56AC];
    for (unsigned int i = 0; i < font->unk8.unk4; i++) {
        Struct_800A4200& page = font->unk8.unk0[i];
        fn_setMode(page.unk34, blend, twoPass);
        fn_setMode(page.unk64, blend, twoPass);
    }
}

void fn_800A1DD4(const char* text, int align, float x, float y) {
    unsigned short* wide = (unsigned short*)__alloca((strlen(text) + 1) * sizeof(unsigned short));
    unsigned short* p = wide;
    while (*text != 0) {
        *p++ = (unsigned char)*text++;
    }
    *p = 0;
    fn_800A1E90(wide, align, x, y);
}

// Adds a quad's six indices (two triangles), for the last four vertices of the last batch
static inline void fn_addQuad(Struct_80009A94<unsigned short>& indices, Struct_80009A94<Struct_800A14C0_Batch>& batches,
                              int a, int b, int c, int d, int e, int f) {
    Struct_800A14C0_Batch& batch = batches.unk0[batches.unk4 - 1];
    indices.fn_80009A94(batch.unk4 + a);
    indices.fn_80009A94(batch.unk4 + b);
    indices.fn_80009A94(batch.unk4 + c);
    indices.fn_80009A94(batch.unk4 + d);
    indices.fn_80009A94(batch.unk4 + e);
    indices.fn_80009A94(batch.unk4 + f);
    batch.unk4 += 4;
}

static inline void fn_addVertex(Struct_80009A94<Struct_800A14C0_Vertex2D>& vertices, float x, float y, float z,
                                const RwRGBA& color, float u, float v) {
    Struct_800A14C0_Vertex2D& vertex = vertices.fn_add();
    vertex.unkC = color;
    vertex.unk10 = u;
    vertex.unk14 = v;
    vertex.unk0 = x;
    vertex.unk4 = y;
    vertex.unk8 = z;
}

static inline void fn_addVertex(Struct_80009A94<Struct_800A14C0_Vertex3D>& vertices, float x, float y, float z,
                                const RwRGBA& color, float u, float v) {
    Struct_800A14C0_Vertex3D& vertex = vertices.fn_add();
    vertex.unk18 = color;
    vertex.unk1C = u;
    vertex.unk20 = v;
    vertex.unk0.x = x;
    vertex.unk0.y = y;
    vertex.unk0.z = z;
}

void fn_800A1E90(const unsigned short* text, int align, float x, float y) {
    // NON-MATCHING: float loads and stores, register moves, integer arithmetic; register allocation (integer and float), stack layout (9 more instructions than the original)
    if (lbl_804E6918 == 0 || lbl_804E6910 == 0) {
        return;
    }
    Struct_800A4F6C* font = lbl_804C0F7C.unk0[lbl_804E56AC];
    int length = fn_8006DCF8(text);
    int ascent = lbl_804E6918->unk14;
    float lineHeight = ascent + labs(lbl_804E6918->unk18);
    float z = RwEngineInstance->unk18;
    float width = 0.0f;
    if (align > 0) {
        width = fn_800A3ED0(text);
        if (align == 1) {
            width *= 0.5f;
        }
    }
    float pen = x - width;
    for (int i = 0; i < length; i++) {
        short c = text[i];
        const Struct_800B0018* glyph = fn_800B0018(lbl_804E6918, c);
        if (glyph == 0) {
            continue;
        }
        if (c == '\v' || c == '\n' || c == '\r') {
            width = 0.0f;
            if (align > 0) {
                width = fn_800A3ED0(&text[i + 1]);
                if (align == 1) {
                    width *= 0.5f;
                }
            }
            pen = x - width;
            y += lineHeight;
            continue;
        }
        if (glyph->unk2 != 0 && glyph->unk4 != 0) {
            Struct_800A4200& page = font->unk8.unk0[glyph->unkC];
            RwRGBA color;
            if (glyph->unk14 & 1) {
                color.red = 0xFF;
                color.green = 0xFF;
                color.blue = 0xFF;
                color.alpha = lbl_804E6917;
            } else {
                color.red = lbl_804E6914;
                color.green = lbl_804E6915;
                color.blue = lbl_804E6916;
                color.alpha = lbl_804E6917;
            }
            float su = 1.0f / page.unk0->unkC;
            float sv = 1.0f / page.unk0->unk10;
            float left = pen + glyph->unk6;
            float top = y - glyph->unk8;
            float u = glyph->unkE * su + 0.5f * su;
            float v = glyph->unk10 * sv + 0.5f * sv;
            float du = glyph->unk2 * su - 0.5f * su;
            float dv = glyph->unk4 * sv - 0.5f * sv;
            float w = glyph->unk2;
            float h = glyph->unk4;
            fn_addVertex(page.unk14, left, top, z, color, u, v);
            fn_addVertex(page.unk14, left, top + h, z, color, u, v + dv);
            fn_addVertex(page.unk14, left + w, top, z, color, u + du, v);
            fn_addVertex(page.unk14, left + w, top + h, z, color, u + du, v + dv);
            fn_addQuad(page.unk24, page.unk34, 0, 1, 2, 2, 1, 3);
        }
        pen += glyph->unkA;
    }
}

void fn_800A25A0(float sx, float sy, const unsigned short* text, const Struct_80007C74* origin,
                 const Struct_80007C74* right, const Struct_80007C74* up, int align) {
    // NON-MATCHING: multiply-adds fused differently, float loads and stores, register moves, float arithmetic, integer arithmetic; register allocation (integer and float), stack layout (10 more instructions than the original)
    if (lbl_804E6918 == 0 || lbl_804E6910 == 0) {
        return;
    }
    Struct_800A4F6C* font = lbl_804C0F7C.unk0[lbl_804E56AC];
    int length = fn_8006DCF8(text);
    Struct_80007C74 pos(*origin);
    Struct_80007C74 r(*right);
    int ascent = lbl_804E6918->unk14;
    float lineHeight = sy * (ascent + labs(lbl_804E6918->unk18));
    Struct_80007C74 u(*up);
    float width = 0.0f;
    if (align > 0) {
        width = sx * fn_800A3ED0(text);
        if (align == 1) {
            width *= 0.5f;
        }
    }
    float pen = 0.0f;
    Struct_80007C74 start(r.x * -width + pos.x, r.y * -width + pos.y, r.z * -width + pos.z);
    Struct_80007C74 down = u * -lineHeight;
    for (int i = 0; i < length; i++) {
        unsigned short c = text[i];
        if (c == '\v' || c == '\n' || c == '\r') {
            width = 0.0f;
            if (align > 0) {
                width = sx * fn_800A3ED0(&text[i + 1]);
                if (align == 1) {
                    width *= 0.5f;
                }
            }
            pen = 0.0f;
            pos += down;
            start = Struct_80007C74(r.x * -width + pos.x, r.y * -width + pos.y, r.z * -width + pos.z);
            continue;
        }
        const Struct_800B0018* glyph = fn_800B0018(lbl_804E6918, c);
        if (glyph == 0) {
            continue;
        }
        if (glyph->unk2 != 0 && glyph->unk4 != 0) {
            Struct_800A4200& page = font->unk8.unk0[glyph->unkC];
            RwRGBA color;
            if (glyph->unk14 & 1) {
                color.red = 0xFF;
                color.green = 0xFF;
                color.blue = 0xFF;
                color.alpha = lbl_804E6917;
            } else {
                color.red = lbl_804E6914;
                color.green = lbl_804E6915;
                color.blue = lbl_804E6916;
                color.alpha = lbl_804E6917;
            }
            float su = 1.0f / page.unk0->unkC;
            float sv = 1.0f / page.unk0->unk10;
            float left = glyph->unk6 * sx + pen;
            float rise = -glyph->unk4 * sy;
            float top = glyph->unk8 * sy;
            Struct_80007C74 p0(u.x * top + (r.x * left + start.x), u.y * top + (r.y * left + start.y),
                               u.z * top + (r.z * left + start.z));
            Struct_80007C74 p1(u.x * rise + p0.x, u.y * rise + p0.y, u.z * rise + p0.z);
            float height = glyph->unk4 * sy;
            float w = glyph->unk2 * sx;
            Struct_80007C74 p2(r.x * w + p1.x, r.y * w + p1.y, r.z * w + p1.z);
            float u0 = glyph->unkE * su + 0.5f * su;
            float v0 = glyph->unk10 * sv + 0.5f * sv;
            float u1 = su * (glyph->unkE + glyph->unk2) - 0.5f * su;
            float v1 = sv * (glyph->unk10 + glyph->unk4) - 0.5f * sv;
            Struct_80007C74 p3 = u * height + p2;
            fn_addVertex(page.unk44, p0.x, p0.y, p0.z, color, u0, v0);
            fn_addVertex(page.unk44, p1.x, p1.y, p1.z, color, u0, v1);
            fn_addVertex(page.unk44, p2.x, p2.y, p2.z, color, u1, v1);
            fn_addVertex(page.unk44, p3.x, p3.y, p3.z, color, u1, v0);
            fn_addQuad(page.unk54, page.unk64, 0, 1, 2, 2, 3, 0);
        }
        pen = sx * (glyph->unkA + lbl_804E6928) + pen;
    }
}

// v scaled to length 1 (0 if it has no length)
static inline Struct_80007C74 fn_normalize(const Struct_80007C74& v) {
    float length = sqrtf(v.fn_lengthSq());
    if (length == 0.0f) {
        return Struct_80007C74(0.0f, 0.0f, 0.0f);
    }
    float s = 1.0f / length;
    return Struct_80007C74(v.x * s, v.y * s, v.z * s);
}

void fn_800A2E78(float sx, float sy, float wobble, float tilt, const unsigned short* text,
                 const Struct_80007C74* origin, const Struct_80007C74* right, const Struct_80007C74* up,
                 int align) {
    // NON-MATCHING: float loads and stores, register moves, float arithmetic, integer arithmetic; register allocation (integer and float), stack layout (1 fewer instruction than the original)
    if (lbl_804E6918 == 0 || lbl_804E6910 == 0) {
        return;
    }
    Struct_800A4F6C* font = lbl_804C0F7C.unk0[lbl_804E56AC];
    int length = fn_8006DCF8(text);
    Struct_80007C74 pos(*origin);
    Struct_80007C74 r(*right);
    Struct_80007C74 u(*up);
    // The way the text faces
    Struct_80007C74 normal = fn_normalize(fn_cross(r, u));
    int ascent = lbl_804E6918->unk14;
    float lineHeight = sy * (ascent + labs(lbl_804E6918->unk18));
    float width = 0.0f;
    if (align > 0) {
        width = sx * fn_800A3ED0(text);
        if (align == 1) {
            width *= 0.5f;
        }
    }
    float pen = 0.0f;
    Struct_80007C74 start(r.x * -width + pos.x, r.y * -width + pos.y, r.z * -width + pos.z);
    for (int i = 0; i < length; i++) {
        unsigned short c = text[i];
        if (c == '\v' || c == '\n' || c == '\r') {
            width = 0.0f;
            if (align > 0) {
                width = sx * fn_800A3ED0(&text[i + 1]);
                if (align == 1) {
                    width *= 0.5f;
                }
            }
            pen = 0.0f;
            pos.x += u.x * -lineHeight;
            pos.y += u.y * -lineHeight;
            pos.z += u.z * -lineHeight;
            start = Struct_80007C74(r.x * -width + pos.x, r.y * -width + pos.y, r.z * -width + pos.z);
            continue;
        }
        const Struct_800B0018* glyph = fn_800B0018(lbl_804E6918, c);
        if (glyph == 0) {
            continue;
        }
        if (glyph->unk2 != 0 && glyph->unk4 != 0) {
            Struct_800A4200& page = font->unk8.unk0[glyph->unkC];
            RwRGBA color;
            if (glyph->unk14 & 1) {
                color.red = 0xFF;
                color.green = 0xFF;
                color.blue = 0xFF;
                color.alpha = lbl_804E6917;
            } else {
                color.red = lbl_804E6914;
                color.green = lbl_804E6915;
                color.blue = lbl_804E6916;
                color.alpha = lbl_804E6917;
            }
            float su = 1.0f / page.unk0->unkC;
            float sv = 1.0f / page.unk0->unk10;
            // Each letter bobs up and down and tilts, out of step with the last
            float phase = 180.0f * i;
            float bob = (float)sin(lbl_804E691C + phase) * wobble;
            float angle = (float)sin(lbl_804E6920 + phase) * tilt;
            Struct_80007C74 dir = fn_normalize(r);
            Struct_80007C74 tilted(dir.x * (float)cos(angle) - r.y * (float)sin(angle),
                                   dir.y * (float)cos(angle) + dir.x * (float)sin(angle), dir.z);
            Struct_80007C74 across = fn_normalize(tilted);
            Struct_80007C74 rise = fn_cross(normal, across);
            float left = glyph->unk6 * sx + pen;
            float top = glyph->unk8 * sy;
            float drop = -glyph->unk4 * sy;
            Struct_80007C74 p0(rise.x * top + (r.x * left + start.x), rise.y * top + (r.y * left + start.y),
                               rise.z * top + (r.z * left + start.z));
            Struct_80007C74 p1(rise.x * drop + p0.x, rise.y * drop + p0.y, rise.z * drop + p0.z);
            float w = glyph->unk2 * sx;
            Struct_80007C74 p2(across.x * w + p1.x, across.y * w + p1.y, across.z * w + p1.z);
            float height = glyph->unk4 * sy;
            Struct_80007C74 p3(rise.x * height + p2.x, rise.y * height + p2.y, rise.z * height + p2.z);
            float u0 = glyph->unkE * su + 0.5f * su;
            float v0 = glyph->unk10 * sv + 0.5f * sv;
            float u1 = su * (glyph->unkE + glyph->unk2) - 0.5f * su;
            float v1 = sv * (glyph->unk10 + glyph->unk4) - 0.5f * sv;
            fn_addVertex(page.unk44, p0.x, p0.y + bob, p0.z, color, u0, v0);
            fn_addVertex(page.unk44, p1.x, p1.y + bob, p1.z, color, u0, v1);
            fn_addVertex(page.unk44, p2.x, p2.y + bob, p2.z, color, u1, v1);
            fn_addVertex(page.unk44, p3.x, p3.y + bob, p3.z, color, u1, v0);
            fn_addQuad(page.unk54, page.unk64, 0, 1, 2, 2, 3, 0);
        }
        pen = sx * (glyph->unkA + lbl_804E6928) + pen;
    }
}

extern "C" void fn_800A3BB8(const unsigned short* text, const Struct_80007C74* pos, int align) {
    // NON-MATCHING: loads and stores, float arithmetic; register allocation (8 fewer instructions than the original)
    RwCamera* camera = lbl_804E6910;
    for (int i = 0; i < 6; i++) {
        const Struct_800A14C0_Plane& plane = camera->unk94[i];
        if (plane.unkC - (plane.unk0.x * pos->x + plane.unk0.y * pos->y + plane.unk0.z * pos->z) < 0.0f) {
            return;
        }
    }
    RwV3d p;
    p.x = pos->x;
    p.y = pos->y;
    p.z = pos->z;
    RwRaster* raster = camera->unk60;
    RwV3dTransformPoint(&p, &p, &camera->unk20);
    float x;
    float y;
    if (camera->unk14 == 1) {
        x = raster->unkC * (p.x / p.z);
        y = raster->unk10 * (p.y / p.z);
    } else {
        x = p.x * raster->unkC;
        y = p.y * raster->unk10;
    }
    fn_800A1E90(text, align, x, y);
}

void fn_800A3DA8(unsigned int rgba) {
    lbl_804E6914 = rgba >> 24;
    lbl_804E6915 = rgba >> 16;
    lbl_804E6916 = rgba >> 8;
    lbl_804E6917 = rgba;
}

void fn_800A3DC8(int red, int green, int blue, int alpha) {
    lbl_804E6914 = red;
    lbl_804E6915 = green;
    lbl_804E6916 = blue;
    lbl_804E6917 = alpha;
}

bool fn_800A3DDC(const unsigned short* text, int* width, int* top, int* bottom) {
    *width = 0;
    *top = 0;
    *bottom = 0;
    if (lbl_804E6918 == 0) {
        return false;
    }
    for (; *text != 0; text++) {
        const Struct_800B0018* glyph = fn_800B0018(lbl_804E6918, *text);
        if (glyph != 0) {
            *width += glyph->unkA + lbl_804E6928;
            if (glyph->unk8 > *top) {
                *top = glyph->unk8;
            }
            int low = glyph->unk8 - glyph->unk4;
            if (low < *bottom) {
                *bottom = low;
            }
        }
    }
    *width -= lbl_804E6928;
    return true;
}

int fn_800A3ED0(const unsigned short* text) {
    // NON-MATCHING: register moves; register allocation (1 fewer instruction than the original)
    if (lbl_804E6918 == 0) {
        return 0;
    }
    int width = 0;
    for (; *text != 0 && *text != '\r' && *text != '\n' && *text != '\v'; text++) {
        const Struct_800B0018* glyph = fn_800B0018(lbl_804E6918, *text);
        if (glyph != 0) {
            width += glyph->unkA + lbl_804E6928;
        }
    }
    return width - lbl_804E6928;
}

int fn_800A3F74(const unsigned short* text, int width, Struct_800A3F74_Callback callback, void* user) {
    // NON-MATCHING: register moves, comparisons, integer arithmetic, branch layout; register allocation (2 fewer instructions than the original)
    unsigned short* line = (unsigned short*)fn_800959F4((fn_8006DCF8(text) + 1) * sizeof(unsigned short), 0);
    int lines = 0;
    while (*text != 0) {
        line[0] = 0;
        bool noFont = false;
        bool end = false;
        unsigned short* cursor = line;
        while (*text != 0 && !noFont) {
            // A word, with the spaces around it
            const unsigned short* p = text;
            while (*p != 0 && (*p == ' ' || *p == '\t')) {
                p++;
            }
            while (*p != 0 && *p != ' ' && *p != '\r' && *p != '\t' && *p != '\n') {
                p++;
            }
            end = false;
            if (*p == '\r' || *p == '\n') {
                end = true;
            }
            while (*p != 0 && (*p == ' ' || *p == '\t')) {
                p++;
            }
            int n = p - text;
            memcpy(cursor, text, n * sizeof(unsigned short));
            cursor[n] = 0;
            int w;
            int top;
            int bottom;
            if (!fn_800A3DDC(line, &w, &top, &bottom)) {
                noFont = true;
                text = p;
                continue;
            }
            // A word that doesn't fit starts the next line (unless it's the line's only word)
            if (w > width && cursor != line) {
                *cursor = 0;
                break;
            }
            cursor += n;
            text = p;
            if (*p == '\n') {
                text = p + 1;
                break;
            }
            if (*p == '\r' && p[1] == '\n') {
                text = p + 2;
                break;
            }
        }
        if (!noFont) {
            fn_8006DCF8(line);
            callback(user, line, 0, 0, 0, end);
            lines++;
        }
    }
    fn_80095A24(line);
    return lines;
}

Struct_800A4200::Struct_800A4200() {
    unk0 = 0;
    fn_800A4DDC();
}

void Struct_800A4200::fn_800A42A8() {
    // NON-MATCHING: register moves, integer arithmetic; register allocation (6 fewer instructions than the original)
    bool rasterSet = false;
    if (unk34.unk0[0].unk4 != 0 && unk0 != 0) {
        rasterSet = true;
        RwEngineInstance->unk20(9, 1);
        RwEngineInstance->unk20(1, (int)unk0);
        int first = 0;
        for (int i = 0; i < (int)unk34.unk4; i++) {
            int n = unk34.unk0[i].unk4;
            if (n != 0) {
                if (unk34.unk0[i].unk0) {
                    RwEngineInstance->unk20(8, 0);
                    RwEngineInstance->unk20(6, 1);
                } else {
                    RwEngineInstance->unk20(8, 0);
                    RwEngineInstance->unk20(6, 0);
                }
                if (unk34.unk0[i].unk1) {
                    // First the shapes, darkened by their alpha, then their colour added on with its
                    // alpha multiplied in
                    unk4.fn_resize(n);
                    for (int j = 0; j < n; j++) {
                        RwRGBA& saved = unk4.unk0[j];
                        saved.red = unk14.unk0[first + j].unkC.red;
                        saved.green = unk14.unk0[first + j].unkC.green;
                        saved.blue = unk14.unk0[first + j].unkC.blue;
                        saved.alpha = unk14.unk0[first + j].unkC.alpha;
                        unk14.unk0[first + j].unkC.red = 0;
                        unk14.unk0[first + j].unkC.green = 0;
                        unk14.unk0[first + j].unkC.blue = 0;
                        unk14.unk0[first + j].unkC.alpha = saved.alpha;
                    }
                    RwEngineInstance->unk20(10, 5);
                    RwEngineInstance->unk20(11, 6);
                    RwEngineInstance->unk34(3, &unk14.unk0[first], n, &unk24.unk0[(first >> 2) * 6],
                                            (n >> 2) * 6);
                    for (int j = 0; j < n; j++) {
                        RwRGBA& saved = unk4.unk0[j];
                        saved.red = saved.red * (saved.alpha / 255.0f);
                        saved.green = saved.green * (saved.alpha / 255.0f);
                        saved.blue = saved.blue * (saved.alpha / 255.0f);
                        saved.alpha = 0xFF;
                        unk14.unk0[first + j].unkC.red = saved.red;
                        unk14.unk0[first + j].unkC.green = saved.green;
                        unk14.unk0[first + j].unkC.blue = saved.blue;
                        unk14.unk0[first + j].unkC.alpha = saved.alpha;
                    }
                    RwEngineInstance->unk20(10, 2);
                    RwEngineInstance->unk20(11, 4);
                    RwEngineInstance->unk34(3, &unk14.unk0[first], n, &unk24.unk0[(first >> 2) * 6],
                                            (n >> 2) * 6);
                    RwEngineInstance->unk20(10, 5);
                    RwEngineInstance->unk20(11, 6);
                } else {
                    RwEngineInstance->unk34(3, &unk14.unk0[first], n, &unk24.unk0[(first >> 2) * 6],
                                            (n >> 2) * 6);
                }
            }
            first += n;
        }
    }
    if (unk64.unk0[0].unk4 != 0 && unk0 != 0) {
        RwEngineInstance->unk20(9, 2);
        if (!rasterSet) {
            RwEngineInstance->unk20(1, (int)unk0);
        }
        int first = 0;
        for (int i = 0; i < (int)unk64.unk4; i++) {
            int n = unk64.unk0[i].unk4;
            if (n != 0) {
                if (unk64.unk0[i].unk0) {
                    RwEngineInstance->unk20(8, 0);
                    RwEngineInstance->unk20(6, 1);
                } else {
                    RwEngineInstance->unk20(8, 0);
                    RwEngineInstance->unk20(6, 0);
                }
                if (unk64.unk0[i].unk1) {
                    unk4.fn_resize(n);
                    for (int j = 0; j < n; j++) {
                        RwRGBA& saved = unk4.unk0[j];
                        saved.red = unk44.unk0[first + j].unk18.red;
                        saved.green = unk44.unk0[first + j].unk18.green;
                        saved.blue = unk44.unk0[first + j].unk18.blue;
                        saved.alpha = unk44.unk0[first + j].unk18.alpha;
                        unk44.unk0[first + j].unk18.red = 0;
                        unk44.unk0[first + j].unk18.green = 0;
                        unk44.unk0[first + j].unk18.blue = 0;
                        unk44.unk0[first + j].unk18.alpha = saved.alpha;
                    }
                    RwEngineInstance->unk20(10, 5);
                    RwEngineInstance->unk20(11, 6);
                    if (RwIm3DTransform(&unk44.unk0[first], n, 0, 3) != 0) {
                        RwIm3DRenderIndexedPrimitive(3, &unk54.unk0[(first >> 2) * 6], (n >> 2) * 6);
                        RwIm3DEnd();
                    }
                    for (int j = 0; j < n; j++) {
                        RwRGBA& saved = unk4.unk0[j];
                        saved.red = saved.red * (saved.alpha / 255.0f);
                        saved.green = saved.green * (saved.alpha / 255.0f);
                        saved.blue = saved.blue * (saved.alpha / 255.0f);
                        saved.alpha = 0xFF;
                        unk44.unk0[first + j].unk18.red = saved.red;
                        unk44.unk0[first + j].unk18.green = saved.green;
                        unk44.unk0[first + j].unk18.blue = saved.blue;
                        unk44.unk0[first + j].unk18.alpha = saved.alpha;
                    }
                    RwEngineInstance->unk20(10, 2);
                    RwEngineInstance->unk20(11, 4);
                    if (RwIm3DTransform(&unk44.unk0[first], n, 0, 3) != 0) {
                        RwIm3DRenderIndexedPrimitive(3, &unk54.unk0[(first >> 2) * 6], (n >> 2) * 6);
                        RwIm3DEnd();
                    }
                    RwEngineInstance->unk20(10, 5);
                    RwEngineInstance->unk20(11, 6);
                } else {
                    if (RwIm3DTransform(&unk44.unk0[first], n, 0, 3) != 0) {
                        RwIm3DRenderIndexedPrimitive(3, &unk54.unk0[(first >> 2) * 6], (n >> 2) * 6);
                        RwIm3DEnd();
                    }
                }
            }
            first += n;
        }
    }
}

void Struct_800A4200::fn_800A4DDC() {
    unk14.fn_resize(0);
    unk24.fn_resize(0);
    unk34.fn_resize(0);
    fn_reset(unk34);
    unk44.fn_resize(0);
    unk54.fn_resize(0);
    unk64.fn_resize(0);
    fn_reset(unk64);
}

Struct_800A4F6C::Struct_800A4F6C() {
    unk0 = 0;
    unk4 = 0;
}

Struct_800A4F6C::~Struct_800A4F6C() {
    unk8.fn_clear();
    if (unk4 != 0) {
        unk4->fn_800AFD50();
    }
}

bool Struct_800A4F6C::fn_800A5000(Struct_800AFC88* info) {
    unk0 = 1;
    unk4 = info;
    unk4->unk34++;
    Struct_8009A2A8 name;
    for (int i = 0; i < unk4->unk8; i++) {
        name.fn_8009B4D8("%s%d", unk4->unk24, i + 1);
        RwTexture* texture = RwTexDictionaryFindNamedTexture(unk4->unk30, name.fn_80069074());
        if (texture == 0) {
            unk4->fn_800AFD50();
            return false;
        }
        Struct_800A4200* page = unk8.fn_add();
        page->unk0 = texture->unk0;
    }
    return true;
}

void Struct_800A4F6C::fn_800A5100() {
    for (unsigned int i = 0; i < unk8.unk4; i++) {
        unk8.unk0[i].fn_800A42A8();
    }
}

bool Struct_800A4F6C::fn_800A5164() {
    for (unsigned int i = 0; i < unk8.unk4; i++) {
        if (!unk8.unk0[i].fn_isEmpty()) {
            return false;
        }
    }
    return true;
}

void Struct_800A4F6C::fn_800A51C8() {
    for (unsigned int i = 0; i < unk8.unk4; i++) {
        unk8.unk0[i].fn_800A4DDC();
    }
}

void fn_800A5398(int spacing) {
    lbl_804E6928 = spacing;
}
