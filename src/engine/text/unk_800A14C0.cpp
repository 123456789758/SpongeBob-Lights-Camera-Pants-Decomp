// The file name is made up (the original's isn't known).
// The text drawing: the fonts in use (each holds its font file and finds its pages' textures), and
// the text queued on each page as glyph quads, on the screen or in the world (flat, or with the
// letters wobbling), drawn all at once at the end of a frame. Also measures and word wraps text. The
// names are made up.
#include "engine/text/unk_800A14C0.h"
#include "game/rendering/unk_800AEF4C.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/util/unk_8009A140.h"
#include "engine/math/unk_80007C74.h"
#include "engine/math/unk_8030503C.h"
#include "engine/rendering/unk_80310BE0.h"
#include "engine/rendering/unk_803128D8.h"
#include "engine/camera/unk_8030B280.h"

inline Struct_80007C74::Struct_80007C74() {}

extern "C" {
RwCamera* RwCameraBeginUpdate(RwCamera* camera);
RwCamera* RwCameraEndUpdate(RwCamera* camera);
RwV3d* RwV3dTransformPoint(RwV3d* out, const RwV3d* p, const RwMatrixTag* m);
void* RwIm3DTransform(void* vertices, unsigned int count, RwMatrixTag* ltm, int flags);
bool RwIm3DRenderIndexedPrimitive(int type, unsigned short* indices, int count);
bool RwIm3DEnd();
struct RwTexture* RwTexDictionaryFindNamedTexture(RwTexDictionary* dict, const char* name);
}

// The length of a wide string
int fn_8006DCF8(const unsigned short* s);

// RenderWare's engine: the screen's nearest z, the device's render state setter and its 2D indexed
// drawing
struct Struct_800A14C0_Engine {
    /* 0x00 */ int unk0[6];
    /* 0x18 */ float unk18;
    /* 0x1C */ int unk1C;
    /* 0x20 */ bool (*unk20)(int state, int value);
    /* 0x24 */ int unk24[4];
    /* 0x34 */ bool (*unk34)(int type, Struct_800A14C0_Vertex2D* vertices, int count, unsigned short* indices,
                             int indexCount);
};
extern "C" Struct_800A14C0_Engine* RwEngineInstance;

// The time the last frame took
extern float lbl_804E678C;

// The camera, the text colour, the font file drawn with, the two wobbles' phases, how fast the
// letters wobble and the extra space between letters
static RwCamera* lbl_804E6910;
unsigned char lbl_804E6914;
unsigned char lbl_804E6915;
unsigned char lbl_804E6916;
unsigned char lbl_804E6917;
static Struct_800AFC88* lbl_804E6918;
static float lbl_804E691C;
static float lbl_804E6920;
static float lbl_804E6924;
static int lbl_804E6928;
// The text scale, and the index of the font drawn with
static float lbl_804E56A8 = 1.0f;
static int lbl_804E56AC = -1;
// The fonts in use
static Struct_80009A94<Struct_800A4F6C*> lbl_804C0F7C;
static int lbl_804C0F8C[4];

// Forgets the font, camera and colour
static inline void fn_resetState() {
    lbl_804E56AC = -1;
    lbl_804E6918 = 0;
    lbl_804E6910 = 0;
    lbl_804C0F8C[0] = -1;
    lbl_804C0F8C[1] = -1;
    lbl_804C0F8C[2] = -1;
    lbl_804C0F8C[3] = -1;
    lbl_804E56A8 = 1.0f;
    lbl_804E6914 = 0xFF;
    lbl_804E6915 = 0xFF;
    lbl_804E6916 = 0xFF;
    lbl_804E6917 = 0xFF;
}

// 0x800A14C0
void fn_800A14C0() {
    fn_resetState();
    lbl_804E6924 = 4.0f;
    lbl_804E691C = 0.0f;
    lbl_804E6920 = 180.0f;
    lbl_804E6928 = 0;
}

// 0x800A1524
void fn_800A1524() {
    for (unsigned int i = 0; i < lbl_804C0F7C.unk4; i++) {
        delete lbl_804C0F7C.unk0[i];
    }
    lbl_804C0F7C.fn_clear();
    fn_resetState();
}

// 0x800A1608
void fn_800A1608(RwCamera* camera) {
    lbl_804E6910 = camera;
}

// 0x800A1610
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

// 0x800A17EC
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

// 0x800A1908
bool fn_800A1908(Struct_800AFC88* info) {
    for (unsigned int i = 0; i < lbl_804C0F7C.unk4; i++) {
        if (lbl_804C0F7C.unk0[i]->unk4 == info) {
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
    }
    return false;
}

// 0x800A1A08
Struct_800AFC88* fn_800A1A08(const char* name) {
    for (unsigned int i = 0; i < lbl_804C0F7C.unk4; i++) {
        if (stricmp(lbl_804C0F7C.unk0[i]->unk4->unk24, name) == 0) {
            return lbl_804C0F7C.unk0[i]->unk4;
        }
    }
    return 0;
}

// 0x800A1AB0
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

// 0x800A1B60
void fn_800A1B60(float scale) {
    lbl_804E56A8 = scale;
}

// Empties the queue, leaving one empty batch with no blending
static inline void fn_reset(Struct_80009A94<Struct_800A14C0_Batch>& batches) {
    Struct_800A14C0_Batch& b = batches.fn_add();
    b.unk0 = false;
    b.unk1 = false;
    b.unk4 = 0;
}

// 0x800A1B68
void fn_800A1B68(bool blend, bool twoPass) {
    if (lbl_804E6918 == 0) {
        return;
    }
    Struct_800A4F6C* font = lbl_804C0F7C.unk0[lbl_804E56AC];
    for (unsigned int i = 0; i < font->unk8.unk4; i++) {
        Struct_800A4200& page = font->fn_page(i);
        unsigned int last = page.unk34.unk4 - 1;
        if (page.unk34.unk0[last].fn_isOther(blend, twoPass)) {
            if (page.unk34.unk0[last].unk4 == 0) {
                if (last != 0 && page.unk34.unk0[last - 1].fn_isSame(blend, twoPass)) {
                    page.unk34.unk4--;
                } else {
                    page.unk34.unk0[last].unk0 = blend;
                    page.unk34.unk0[last].unk1 = twoPass;
                }
            } else {
                Struct_800A14C0_Batch& b = page.unk34.fn_add();
                b.unk0 = blend;
                b.unk1 = twoPass;
                b.unk4 = 0;
            }
        }
        last = page.unk64.unk4 - 1;
        if (page.unk64.unk0[last].fn_isOther(blend, twoPass)) {
            if (page.unk64.unk0[last].unk4 == 0) {
                if (last != 0 && page.unk64.unk0[last - 1].fn_isSame(blend, twoPass)) {
                    page.unk64.unk4--;
                } else {
                    page.unk64.unk0[last].unk0 = blend;
                    page.unk64.unk0[last].unk1 = twoPass;
                }
            } else {
                Struct_800A14C0_Batch& b = page.unk64.fn_add();
                b.unk0 = blend;
                b.unk1 = twoPass;
                b.unk4 = 0;
            }
        }
    }
}

// 0x800A1DD4
void fn_800A1DD4(const char* text, int align, float x, float y) {
    unsigned short* wide = (unsigned short*)__alloca((strlen(text) + 1) * sizeof(unsigned short));
    unsigned short* p = wide;
    while (*text != 0) {
        *p++ = *text++;
    }
    *p = 0;
    fn_800A1E90(wide, align, x, y);
}

// Adds an index (fn_80009A94, but index isn't cut to 16 bits first)
static inline void fn_addIndex(Struct_80009A94<unsigned short>& indices, const int& index) {
    if (indices.unk4 >= indices.unk8) {
        indices.fn_80009B00(indices.unk4 + 1, false);
    }
    indices.unk0[indices.unk4++] = index;
}

// Adds a quad's six indices (two triangles: 0 a b, c d e), for the last four vertices of the last
// batch
static inline void fn_addQuad(Struct_80009A94<unsigned short>& indices, Struct_80009A94<Struct_800A14C0_Batch>& batches,
                              int a, int b, int c, int d, int e) {
    Struct_800A14C0_Batch& batch = batches[batches.unk4 - 1];
    fn_addIndex(indices, batch.unk4);
    fn_addIndex(indices, batch.unk4 + a);
    fn_addIndex(indices, batch.unk4 + b);
    fn_addIndex(indices, batch.unk4 + c);
    fn_addIndex(indices, batch.unk4 + d);
    fn_addIndex(indices, batch.unk4 + e);
    batch.unk4 += 4;
}

static inline void fn_addVertex(Struct_80009A94<Struct_800A14C0_Vertex2D>& vertices, float x, float y, float z,
                                unsigned char red, unsigned char green, unsigned char blue, unsigned char alpha,
                                float u, float v) {
    Struct_800A14C0_Vertex2D& vertex = vertices.fn_add();
    vertex.unkC.red = red;
    vertex.unkC.green = green;
    vertex.unkC.blue = blue;
    vertex.unkC.alpha = alpha;
    vertex.unk10 = u;
    vertex.unk14 = v;
    vertex.unk0 = x;
    vertex.unk4 = y;
    vertex.unk8 = z;
}

static inline void fn_addVertex(Struct_80009A94<Struct_800A14C0_Vertex3D>& vertices, float x, float y, float z,
                                unsigned char red, unsigned char green, unsigned char blue, unsigned char alpha,
                                float u, float v) {
    Struct_800A14C0_Vertex3D& vertex = vertices.fn_add();
    vertex.unk18.red = red;
    vertex.unk18.green = green;
    vertex.unk18.blue = blue;
    vertex.unk18.alpha = alpha;
    vertex.unk1C = u;
    vertex.unk20 = v;
    vertex.unk0.x = x;
    vertex.unk0.y = y;
    vertex.unk0.z = z;
}

// The height of a line of text (the name is ours: it was inlined everywhere)
static float fn_lineHeight() {
    int descent = lbl_804E6918->unk18;
    int ascent = lbl_804E6918->unk14;
    descent = labs(descent);
    return ascent + descent;
}

// 0x800A1E90
void fn_800A1E90(const unsigned short* text, int align, float x, float y) {
    if (lbl_804E6918 == 0 || lbl_804E6910 == 0) {
        return;
    }
    Struct_800A4F6C* font = lbl_804C0F7C.unk0[lbl_804E56AC];
    int length = fn_8006DCF8(text);
    float lineHeight = fn_lineHeight();
    float pen;
    float line = y;
    float z = RwEngineInstance->unk18;
    float width = 0.0f;
    if (align > 0) {
        width = fn_800A3ED0(text);
        if (align == 1) {
            width *= 0.5f;
        }
    }
    pen = x - width;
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
            line += lineHeight;
            continue;
        }
        if (glyph->unk2 != 0 && glyph->unk4 != 0) {
            Struct_800A4200& page = font->fn_page(glyph->unkC);
            RwRaster* raster = page.unk0;
            unsigned char red, green, blue, alpha;
            if (glyph->unk14 & 1) {
                red = green = blue = 0xFF;
                alpha = lbl_804E6917;
            } else {
                red = lbl_804E6914;
                green = lbl_804E6915;
                blue = lbl_804E6916;
                alpha = lbl_804E6917;
            }
            float su = 1.0f / raster->width;
            float sv = 1.0f / raster->height;
            float left = pen + glyph->unk6;
            float top = line - glyph->unk8;
            float w = glyph->unk2;
            float h = glyph->unk4;
            float u = glyph->unkE * su + 0.5f * su;
            float v = glyph->unk10 * sv + 0.5f * sv;
            float du = glyph->unk2 * su - 0.5f * su;
            float dv = glyph->unk4 * sv - 0.5f * sv;
            fn_addVertex(page.unk14, left, top, z, red, green, blue, alpha, u, v);
            fn_addVertex(page.unk14, left, top + h, z, red, green, blue, alpha, u, v + dv);
            fn_addVertex(page.unk14, left + w, top, z, red, green, blue, alpha, u + du, v);
            fn_addVertex(page.unk14, left + w, top + h, z, red, green, blue, alpha, u + du, v + dv);
            fn_addQuad(page.unk24, page.unk34, 1, 2, 2, 1, 3);
        }
        pen += glyph->unkA;
    }
}

// The same for a quad in the world (triangles 0 1 2, 2 3 0)
static inline void fn_addWorldQuad(Struct_80009A94<unsigned short>& indices,
                                   Struct_80009A94<Struct_800A14C0_Batch>& batches) {
    Struct_800A14C0_Batch& batch = batches[batches.unk4 - 1];
    fn_addIndex(indices, batch.unk4);
    fn_addIndex(indices, batch.unk4 + 1);
    fn_addIndex(indices, batch.unk4 + 2);
    fn_addIndex(indices, batch.unk4 + 2);
    fn_addIndex(indices, batch.unk4 + 3);
    fn_addIndex(indices, batch.unk4);
    batch.unk4 += 4;
}

// Moves v s along dir
static inline void fn_addScaled(Struct_80007C74& v, const Struct_80007C74& dir, float s) {
    v.x += dir.x * s;
    v.y += dir.y * s;
    v.z += dir.z * s;
}

// v moved s along dir
static inline Struct_80007C74 fn_scaled(const Struct_80007C74& v, const Struct_80007C74& dir, float s) {
    return Struct_80007C74(dir.x * s + v.x, dir.y * s + v.y, dir.z * s + v.z);
}

// 0x800A25A0
void fn_800A25A0(float sx, float sy, const unsigned short* text, const Struct_80007C74* origin,
                 const Struct_80007C74* right, const Struct_80007C74* up, int align) {
    if (lbl_804E6918 == 0 || lbl_804E6910 == 0) {
        return;
    }
    Struct_800A4F6C* font = lbl_804C0F7C.unk0[lbl_804E56AC];
    int length = fn_8006DCF8(text);
    float lineHeight = sy * fn_lineHeight();
    float x = origin->x;
    float y = origin->y;
    float z = origin->z;
    Struct_80007C74 r(*right);
    Struct_80007C74 u(*up);
    float width = 0.0f;
    if (align > 0) {
        width = sx * fn_800A3ED0(text);
        if (align == 1) {
            width *= 0.5f;
        }
    }
    float pen = 0.0f;
    Struct_80007C74 start(r.x * -width + x, r.y * -width + y, r.z * -width + z);
    float downX = u.x * -lineHeight;
    float downY = u.y * -lineHeight;
    float downZ = u.z * -lineHeight;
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
            x += downX;
            y += downY;
            z += downZ;
            start.x = r.x * -width + x;
            start.y = r.y * -width + y;
            start.z = r.z * -width + z;
            continue;
        }
        const Struct_800B0018* glyph = fn_800B0018(lbl_804E6918, c);
        if (glyph == 0) {
            continue;
        }
        if (glyph->unk2 != 0 && glyph->unk4 != 0) {
            Struct_800A4200& page = font->fn_page(glyph->unkC);
            Struct_80009A94<Struct_800A14C0_Vertex3D>& vertices = page.unk44;
            Struct_80009A94<unsigned short>& indices = page.unk54;
            RwRaster* raster = page.unk0;
            unsigned char red, green, blue, alpha;
            if (glyph->unk14 & 1) {
                red = green = blue = 0xFF;
                alpha = lbl_804E6917;
            } else {
                red = lbl_804E6914;
                green = lbl_804E6915;
                blue = lbl_804E6916;
                alpha = lbl_804E6917;
            }
            float su = 1.0f / raster->width;
            float sv = 1.0f / raster->height;
            Struct_80007C74 p0 = start;
            fn_addScaled(p0, r, glyph->unk6 * sx + pen);
            fn_addScaled(p0, u, glyph->unk8 * sy);
            Struct_80007C74 p1 = fn_scaled(p0, u, -glyph->unk4 * sy);
            Struct_80007C74 p2 = fn_scaled(p1, r, glyph->unk2 * sx);
            Struct_80007C74 p3 = fn_scaled(p2, u, glyph->unk4 * sy);
            float u0 = glyph->unkE * su + 0.5f * su;
            float v0 = glyph->unk10 * sv + 0.5f * sv;
            float u1 = su * (glyph->unkE + glyph->unk2) - 0.5f * su;
            float v1 = sv * (glyph->unk10 + glyph->unk4) - 0.5f * sv;
            fn_addVertex(vertices, p0.x, p0.y, p0.z, red, green, blue, alpha, u0, v0);
            fn_addVertex(vertices, p1.x, p1.y, p1.z, red, green, blue, alpha, u0, v1);
            fn_addVertex(vertices, p2.x, p2.y, p2.z, red, green, blue, alpha, u1, v1);
            fn_addVertex(vertices, p3.x, p3.y, p3.z, red, green, blue, alpha, u1, v0);
            fn_addWorldQuad(indices, page.unk64);
        }
        pen = sx * (glyph->unkA + lbl_804E6928) + pen;
    }
}

// v scaled to length 1 (0 if it has no length)
static inline void fn_unit(Struct_80007C74& out, const Struct_80007C74& v) {
    out = v;
    float length = sqrtf(v.fn_lengthSq());
    if (length == 0.0f) {
        out.x = out.y = out.z = 0.0f;
    } else {
        float s = 1.0f / length;
        out.x *= s;
        out.y *= s;
        out.z *= s;
    }
}

// Sets a coordinate of (x, y) turned by the angle
static inline void fn_rotateX(float& out, float x, float y, float angle) {
    float s = sin(angle);
    float c = cos(angle);
    out = x * c - y * s;
}

static inline void fn_rotateY(float& out, float x, float y, float angle) {
    float s = sin(angle);
    float c = cos(angle);
    out = y * c + x * s;
}

// Sets v's components
static inline void fn_set(Struct_80007C74& v, float x, float y, float z) {
    v.x = x;
    v.y = y;
    v.z = z;
}

// Sets v to the cross product of a and b
static inline void fn_setCross(Struct_80007C74& v, const Struct_80007C74& a, const Struct_80007C74& b) {
    fn_set(v, a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
}

// 0x800A2E78
void fn_800A2E78(float sx, float sy, const unsigned short* text, const Struct_80007C74* origin,
                 const Struct_80007C74* right, const Struct_80007C74* up, int align, float wobble,
                 float tilt) {
    if (lbl_804E6918 == 0 || lbl_804E6910 == 0) {
        return;
    }
    Struct_800A4F6C* font = lbl_804C0F7C.unk0[lbl_804E56AC];
    int length = fn_8006DCF8(text);
    float lineHeight = sy * fn_lineHeight();
    Struct_80007C74 pos(*origin);
    Struct_80007C74 start(pos);
    Struct_80007C74 r(*right);
    Struct_80007C74 u(*up);
    Struct_80007C74 normal;
    normal.x = right->y * up->z - right->z * up->y;
    normal.y = right->z * up->x - right->x * up->z;
    normal.z = right->x * up->y - right->y * up->x;
    fn_normalize(normal);
    float width = 0.0f;
    if (align > 0) {
        width = sx * fn_800A3ED0(text);
        if (align == 1) {
            width *= 0.5f;
        }
    }
    float pen = 0.0f;
    fn_addScaled(start, r, -width);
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
            fn_addScaled(pos, u, -lineHeight);
            start = pos;
            fn_addScaled(start, r, -width);
            continue;
        }
        const Struct_800B0018* glyph = fn_800B0018(lbl_804E6918, c);
        if (glyph == 0) {
            continue;
        }
        if (glyph->unk2 != 0 && glyph->unk4 != 0) {
            Struct_800A4200& page = font->fn_page(glyph->unkC);
            Struct_80009A94<Struct_800A14C0_Vertex3D>& vertices = page.unk44;
            Struct_80009A94<unsigned short>& indices = page.unk54;
            RwRaster* raster = page.unk0;
            unsigned char red, green, blue, alpha;
            if (glyph->unk14 & 1) {
                red = green = blue = 0xFF;
                alpha = lbl_804E6917;
            } else {
                red = lbl_804E6914;
                green = lbl_804E6915;
                blue = lbl_804E6916;
                alpha = lbl_804E6917;
            }
            float su = 1.0f / raster->width;
            float sv = 1.0f / raster->height;
            Struct_80007C74 p0 = start;
            // Each letter bobs up and down and tilts, out of step with the last
            float s = sinf(lbl_804E691C + 180.0f * i);
            float t = sinf(lbl_804E6920 + 180.0f * i);
            float bob = s * wobble;
            float angle = t * tilt;
            Struct_80007C74 dir;
            fn_unit(dir, r);
            Struct_80007C74 tilted;
            //! @bug: takes right's own y, not that of its unit vector
            fn_rotateX(tilted.x, dir.x, r.y, angle);
            fn_rotateY(tilted.y, dir.x, dir.y, angle);
            dir.x = tilted.x;
            dir.y = tilted.y;
            fn_normalize(dir);
            Struct_80007C74 rise;
            fn_setCross(rise, normal, dir);
            fn_addScaled(p0, r, glyph->unk6 * sx + pen);
            fn_addScaled(p0, rise, glyph->unk8 * sy);
            Struct_80007C74 p1 = p0;
            fn_addScaled(p1, rise, -glyph->unk4 * sy);
            Struct_80007C74 p2 = p1;
            fn_addScaled(p2, dir, glyph->unk2 * sx);
            Struct_80007C74 p3 = p2;
            fn_addScaled(p3, rise, glyph->unk4 * sy);
            p0.y += bob;
            p1.y += bob;
            p2.y += bob;
            p3.y += bob;
            float u0 = glyph->unkE * su + 0.5f * su;
            float v0 = glyph->unk10 * sv + 0.5f * sv;
            float u1 = su * (glyph->unkE + glyph->unk2) - 0.5f * su;
            float v1 = sv * (glyph->unk10 + glyph->unk4) - 0.5f * sv;
            fn_addVertex(vertices, p0.x, p0.y, p0.z, red, green, blue, alpha, u0, v0);
            fn_addVertex(vertices, p1.x, p1.y, p1.z, red, green, blue, alpha, u0, v1);
            fn_addVertex(vertices, p2.x, p2.y, p2.z, red, green, blue, alpha, u1, v1);
            fn_addVertex(vertices, p3.x, p3.y, p3.z, red, green, blue, alpha, u1, v0);
            fn_addWorldQuad(indices, page.unk64);
        }
        pen = sx * (glyph->unkA + lbl_804E6928) + pen;
    }
}

// 0x800A3BB8
extern "C" void fn_800A3BB8(const unsigned short* text, const Struct_80007C74* pos, int align) {
    for (int i = 0; i < 6; i++) {
        const RwPlane& plane = lbl_804E6910->frustumPlanes[i].plane;
        const Struct_80007C74 n(-plane.normal.x, -plane.normal.y, -plane.normal.z);
        if (plane.distance + fn_dot(n, *pos) < 0.0f) {
            return;
        }
    }
    RwV3d p;
    p.x = pos->x;
    p.y = pos->y;
    p.z = pos->z;
    RwRaster* raster = lbl_804E6910->frameBuffer;
    RwV3dTransformPoint(&p, &p, &lbl_804E6910->viewMatrix);
    float x;
    float y;
    if (lbl_804E6910->projectionType == 1) {
        x = raster->width * (p.x / p.z);
        y = raster->height * (p.y / p.z);
    } else {
        x = p.x * raster->width;
        y = p.y * raster->height;
    }
    fn_800A1E90(text, align, x, y);
}

// 0x800A3DA8
void fn_800A3DA8(unsigned int rgba) {
    lbl_804E6914 = rgba >> 24;
    lbl_804E6915 = rgba >> 16;
    lbl_804E6916 = rgba >> 8;
    lbl_804E6917 = rgba;
}

// 0x800A3DC8
void fn_800A3DC8(int red, int green, int blue, int alpha) {
    lbl_804E6914 = red;
    lbl_804E6915 = green;
    lbl_804E6916 = blue;
    lbl_804E6917 = alpha;
}

// 0x800A3DDC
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

// 0x800A3ED0
int fn_800A3ED0(const unsigned short* text) {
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
    width -= lbl_804E6928;
    return width;
}

// 0x800A3F74
int fn_800A3F74(const unsigned short* text, int width, Struct_800A3F74_Callback callback, void* user) {
    unsigned short* line = (unsigned short*)fn_800959F4((fn_8006DCF8(text) + 1) * sizeof(unsigned short), 0);
    unsigned short* cursor;
    int lines = 0;
    while (*text != 0) {
        line[0] = 0;
        bool noFont = false;
        bool end = false;
        cursor = line;
        while (*text != 0 && !noFont) {
            // A word, with the spaces around it
            const unsigned short* p = text;
            while (*p != 0) {
                if (*p != ' ' && *p != '\t') {
                    break;
                }
                p++;
            }
            while (*p != 0) {
                if (*p == ' ' || *p == '\r' || *p == '\t' || *p == '\n') {
                    break;
                }
                p++;
            }
            end = *p == '\r' || *p == '\n';
            while (*p != 0) {
                if (*p != ' ' && *p != '\t') {
                    break;
                }
                p++;
            }
            int n = p - text;
            memcpy(cursor, text, n * 2);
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
            if (*text == 0) {
                continue;
            }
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

// 0x800A4200
Struct_800A4200::Struct_800A4200() {
    unk0 = 0;
    fn_800A4DDC();
}

// 0x800A42A8
void Struct_800A4200::fn_800A42A8() {
    bool rasterSet = false;
    if (unk34[0].unk4 != 0 && unk0 != 0) {
        rasterSet = true;
        RwEngineInstance->unk20(9, 1);
        RwEngineInstance->unk20(1, (int)unk0);
        int first = 0;
        for (int i = 0; i < (int)unk34.unk4; i++) {
            int n = unk34[i].unk4;
            if (n != 0) {
                if (unk34[i].unk0) {
                    RwEngineInstance->unk20(8, 0);
                    RwEngineInstance->unk20(6, 1);
                } else {
                    RwEngineInstance->unk20(8, 0);
                    RwEngineInstance->unk20(6, 0);
                }
                if (unk34[i].unk1) {
                    // First the shapes, darkened by their alpha, then their colour added on with its
                    // alpha multiplied in
                    unk4.fn_resize(n);
                    for (int j = 0; j < n; j++) {
                        RwRGBA& saved = unk4[j];
                        saved.red = unk14[first + j].unkC.red;
                        saved.green = unk14[first + j].unkC.green;
                        saved.blue = unk14[first + j].unkC.blue;
                        saved.alpha = unk14[first + j].unkC.alpha;
                        unk14[first + j].unkC.red = 0;
                        unk14[first + j].unkC.green = 0;
                        unk14[first + j].unkC.blue = 0;
                        unk14[first + j].unkC.alpha = saved.alpha;
                    }
                    RwEngineInstance->unk20(10, 5);
                    RwEngineInstance->unk20(11, 6);
                    RwEngineInstance->unk34(3, &unk14[first], n, &unk24[(first >> 2) * 6],
                                            (n >> 2) * 6);
                    for (int j = 0; j < n; j++) {
                        RwRGBA& saved = unk4[j];
                        saved.red = saved.red * (saved.alpha / 255.0f);
                        saved.green = saved.green * (saved.alpha / 255.0f);
                        saved.blue = saved.blue * (saved.alpha / 255.0f);
                        saved.alpha = 0xFF;
                        unk14[first + j].unkC.red = saved.red;
                        unk14[first + j].unkC.green = saved.green;
                        unk14[first + j].unkC.blue = saved.blue;
                        unk14[first + j].unkC.alpha = saved.alpha;
                    }
                    RwEngineInstance->unk20(10, 2);
                    RwEngineInstance->unk20(11, 4);
                    RwEngineInstance->unk34(3, &unk14[first], n, &unk24[(first >> 2) * 6],
                                            (n >> 2) * 6);
                    RwEngineInstance->unk20(10, 5);
                    RwEngineInstance->unk20(11, 6);
                } else {
                    RwEngineInstance->unk34(3, &unk14[first], n, &unk24[(first >> 2) * 6],
                                            (n >> 2) * 6);
                }
            }
            first += n;
        }
    }
    if (unk64[0].unk4 != 0 && unk0 != 0) {
        RwEngineInstance->unk20(9, 2);
        if (!rasterSet) {
            RwEngineInstance->unk20(1, (int)unk0);
        }
        int first = 0;
        for (int i = 0; i < (int)unk64.unk4; i++) {
            int n = unk64[i].unk4;
            if (n != 0) {
                if (unk64[i].unk0) {
                    RwEngineInstance->unk20(8, 0);
                    RwEngineInstance->unk20(6, 1);
                } else {
                    RwEngineInstance->unk20(8, 0);
                    RwEngineInstance->unk20(6, 0);
                }
                if (unk64[i].unk1) {
                    unk4.fn_resize(n);
                    for (int j = 0; j < n; j++) {
                        RwRGBA& saved = unk4[j];
                        saved.red = unk44[first + j].unk18.red;
                        saved.green = unk44[first + j].unk18.green;
                        saved.blue = unk44[first + j].unk18.blue;
                        saved.alpha = unk44[first + j].unk18.alpha;
                        unsigned char alpha = saved.alpha;
                        unk44[first + j].unk18.red = 0;
                        unk44[first + j].unk18.green = 0;
                        unk44[first + j].unk18.blue = 0;
                        unk44[first + j].unk18.alpha = alpha;
                    }
                    RwEngineInstance->unk20(10, 5);
                    RwEngineInstance->unk20(11, 6);
                    if (RwIm3DTransform(&unk44[first], n, 0, 3) != 0) {
                        RwIm3DRenderIndexedPrimitive(3, &unk54[(first >> 2) * 6], (n >> 2) * 6);
                        RwIm3DEnd();
                    }
                    for (int j = 0; j < n; j++) {
                        RwRGBA& saved = unk4[j];
                        saved.red = saved.red * (saved.alpha / 255.0f);
                        saved.green = saved.green * (saved.alpha / 255.0f);
                        saved.blue = saved.blue * (saved.alpha / 255.0f);
                        saved.alpha = 0xFF;
                        unsigned char red = saved.red;
                        unsigned char green = saved.green;
                        unsigned char blue = saved.blue;
                        unsigned char alpha = saved.alpha;
                        unk44[first + j].unk18.red = red;
                        unk44[first + j].unk18.green = green;
                        unk44[first + j].unk18.blue = blue;
                        unk44[first + j].unk18.alpha = alpha;
                    }
                    RwEngineInstance->unk20(10, 2);
                    RwEngineInstance->unk20(11, 4);
                    if (RwIm3DTransform(&unk44[first], n, 0, 3) != 0) {
                        RwIm3DRenderIndexedPrimitive(3, &unk54[(first >> 2) * 6], (n >> 2) * 6);
                        RwIm3DEnd();
                    }
                    RwEngineInstance->unk20(10, 5);
                    RwEngineInstance->unk20(11, 6);
                } else {
                    if (RwIm3DTransform(&unk44[first], n, 0, 3) != 0) {
                        RwIm3DRenderIndexedPrimitive(3, &unk54[(first >> 2) * 6], (n >> 2) * 6);
                        RwIm3DEnd();
                    }
                }
            }
            first += n;
        }
    }
}

// 0x800A4DDC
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

// 0x800A4F6C
Struct_800A4F6C::Struct_800A4F6C() {
    unk0 = 0;
    unk4 = 0;
}

// 0x800A4F8C
Struct_800A4F6C::~Struct_800A4F6C() {
    unk8.fn_clear();
    if (unk4 != 0) {
        unk4->fn_800AFD50();
    }
}

// 0x800A5000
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
        page->unk0 = texture->raster;
    }
    return true;
}

// 0x800A5100
void Struct_800A4F6C::fn_800A5100() {
    for (unsigned int i = 0; i < unk8.unk4; i++) {
        unk8.unk0[i].fn_800A42A8();
    }
}

// 0x800A5164
bool Struct_800A4F6C::fn_800A5164() {
    for (unsigned int i = 0; i < unk8.unk4; i++) {
        if (!unk8.unk0[i].fn_isEmpty()) {
            return false;
        }
    }
    return true;
}

// 0x800A51C8
void Struct_800A4F6C::fn_800A51C8() {
    for (unsigned int i = 0; i < unk8.unk4; i++) {
        unk8.unk0[i].fn_800A4DDC();
    }
}

// 0x800A5398
void fn_800A5398(int spacing) {
    lbl_804E6928 = spacing;
}
