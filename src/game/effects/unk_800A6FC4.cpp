// The file name is made up (the original's isn't known).
// The lightning effect: several lines of points between a start and an end, joined with the
// first and last points fixed and the rest jittered each frame along the effect's axes, drawn as
// ribbons that face the camera (or hang across it) with the colours faded along them and the
// texture scrolled. The names are made up.
// NON-MATCHING: 10 functions
#include "game/effects/unk_800A6FC4.h"
#include "engine/rendering/unk_80062F18.h"
#include "game/rendering/unk_80175B84.h"
#include "game/rendering/unk_801786C8.h"
#include "game/rendering/unk_800AD704.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

// RenderWare (only the parts used)
struct RwTexture {
    /* 0x00 */ struct RwRaster* unk0;
    /* 0x04 */ int unk4[20];
    /* 0x54 */ int unk54;
};

extern "C" {
RwMatrix* RwFrameGetLTM(RwFrame* frame);
bool RwTextureDestroy(RwTexture* texture);
RwV3d* RwV3dNormalize(RwV3d* out, const RwV3d* in);
RwStream* RwStreamReadInt32(RwStream* stream, int* ints, unsigned int size);
RwStream* RwStreamReadReal(RwStream* stream, float* reals, unsigned int size);
RwStream* fn_80307F24(RwStream* stream, void* bytes, unsigned int size);
}

// Vector maths on RenderWare's vectors
inline Struct_80007C74 operator+(const RwV3d& a, const Struct_80007C74& b) {
    return Struct_80007C74(a.x + b.x, a.y + b.y, a.z + b.z);
}
inline Struct_80007C74 operator-(const RwV3d& a, const Struct_80007C74& b) {
    return Struct_80007C74(a.x - b.x, a.y - b.y, a.z - b.z);
}
inline Struct_80007C74 operator-(const RwV3d& a, const RwV3d& b) {
    return Struct_80007C74(a.x - b.x, a.y - b.y, a.z - b.z);
}
inline Struct_80007C74 operator*(const RwV3d& a, float s) {
    return Struct_80007C74(a.x * s, a.y * s, a.z * s);
}

// Whether the render state for the effect is set up (0 never, -1 wants setting again)
signed char lbl_804E6938;

// 0x800A8A54
// Copies an array: the entries it had are destroyed, and the new ones constructed from from's
template <class T>
Struct_8005CC4C<T>& fn_copyArray(Struct_8005CC4C<T>& to, const Struct_8005CC4C<T>& from) {
    // NON-MATCHING: first draft
    for (unsigned int i = 0; i < to.unk4; i++) {
        to.unk0[i].~T();
    }
    if (to.unk8 >= from.unk4) {
        to.unk4 = from.unk4;
        for (unsigned int i = 0; i < to.unk4; i++) {
            new (&to.unk0[i]) T(from.unk0[i]);
        }
        return to;
    }
    if (to.unk0 != 0) {
        operator delete[](to.unk0);
        to.unk0 = 0;
    }
    to.unk8 = to.unk4 = from.unk4;
    if (to.unk8 != 0) {
        to.unk0 = (T*)operator new[](to.unk8 * sizeof(T));
        for (unsigned int i = 0; i < to.unk4; i++) {
            new (&to.unk0[i]) T(from.unk0[i]);
        }
    }
    return to;
}

// 0x800A6FC4
Struct_800A76D8::Struct_800A76D8() {
    // NON-MATCHING: first draft
    unk64 = 1;
    unk68 = 1;
    unk6C = 0.3f;
    unk70 = 0.3f;
    unk74 = 1.0f;
    unk78 = 0.0f;
    unk7C = 0.0f;
    unkCC = 0;
    unkD0 = 2;
    unkD4 = 1;
    unk18.x = unk18.y = unk18.z = 0.0f;
    unk24.x = unk24.y = unk24.z = 0.001f;
    unk80.red = unk80.green = unk80.blue = unk80.alpha = 0xFF;
    unk84.red = unk84.green = unk84.blue = unk84.alpha = 0xFF;
    unk88.red = unk88.green = unk88.blue = unk88.alpha = 0;
    unk50.unk0 = unk50.unk4 = 0.0f;
    unk58.x = unk58.y = unk58.z = 0.0f;
    unkD8_C0 = 0;
    unkD8_20 = 1;
    unkD8_10 = 0;
    unkDC = 0.0f;
    fn_800A7460();
}

// 0x800A710C
Struct_800A62A4* Struct_800A76D8::fn_vt0C() {
    Struct_800A76D8* o = (Struct_800A76D8*)Struct_800A62A4::fn_vt0C();
    fn_copyArray(o->unk8, unk8);
    o->unk18 = unk18;
    o->unk24 = unk24;
    o->unk30.fn_resize(unk30.unk4);
    memcpy(o->unk30.unk0, unk30.unk0, o->unk30.unk4 * sizeof(Struct_800A7DC4));
    o->unk40.fn_resize(unk40.unk4);
    memcpy(o->unk40.unk0, unk40.unk0, o->unk40.unk4 * sizeof(Struct_800A7DC4));
    o->unk50 = unk50;
    o->unk58 = unk58;
    o->unk64 = unk64;
    o->unk68 = unk68;
    o->unk0 = unk0;
    o->unk6C = unk6C;
    o->unk70 = unk70;
    o->unk74 = unk74;
    o->unk78 = unk78;
    o->unk7C = unk7C;
    o->unk80 = unk80;
    o->unk84 = unk84;
    o->unk88 = unk88;
    o->unk8C = unk8C;
    o->unkCC = unkCC;
    if (o->unkCC != 0) {
        o->unkCC->unk54++;
    }
    o->unkD0 = unkD0;
    o->unkD4 = unkD4;
    o->unkD8_C0 = unkD8_C0;
    o->unkD8_20 = unkD8_20;
    o->unkD8_10 = unkD8_10;
    o->fn_800A7460();
    return o;
}

// 0x800A73AC
Struct_800A76D8::~Struct_800A76D8() {
    fn_800A7794(0);
}

// 0x800A7460
void Struct_800A76D8::fn_800A7460() {
    // NON-MATCHING: first draft
    unk8.fn_resize(unk64);
    unk30.fn_resize(unk64);
    unk40.fn_resize(unk64);
    for (int i = 0; i < unk64; i++) {
        unk8.unk0[i].fn_resize(unk68 + 1);
    }
}

// 0x800A752C
void Struct_800A76D8::fn_800A752C(unsigned int lines) {
    // NON-MATCHING: first draft
    unk64 = lines;
    unk8.fn_resize(unk64);
    fn_800A7460();
}

// 0x800A7608
void Struct_800A76D8::fn_800A7608(int points) {
    // NON-MATCHING: first draft
    unk68 = points;
    fn_800A7460();
}

// 0x800A76D8
void Struct_800A76D8::fn_800A76D8(const RwV3d* start) {
    unk18 = *start;
    unkD8_20 = 1;
}

// 0x800A7704
void Struct_800A76D8::fn_800A7704(const RwV3d* end) {
    unk24 = *end;
    unkD8_20 = 1;
}

// 0x800A7730
void Struct_800A76D8::fn_800A7730(const RwRGBA* start, const RwRGBA* end, const RwRGBA* jitter) {
    unk80 = *start;
    unk84 = *end;
    unk88 = *jitter;
}

// 0x800A7794
void Struct_800A76D8::fn_800A7794(RwTexture* texture) {
    if (texture != 0) {
        texture->unk54++;
    }
    if (unkCC != 0) {
        RwTextureDestroy(unkCC);
    }
    unkCC = texture;
}

// Works out the axes the points are jittered along, from where it starts and ends
static inline void fn_axes(Struct_800A76D8* o) {
    if (o->unkD8_20) {
        Struct_80007C74 d = o->unk18 - o->unk24;
        if (fn_dot(d, d) > 0.000001f) {
            fn_800AD910(&o->unk8C, &o->unk18, &o->unk24, 0);
        } else {
            memset(&o->unk8C, 0, sizeof(RwMatrix));
        }
        o->unkD8_20 = 0;
    }
}

// 0x800A77EC
void Struct_800A76D8::fn_800A77EC(const Struct_800A76D8_Spread* spread) {
    // NON-MATCHING: first draft
    fn_axes(this);
    unk50 = *spread;
    for (unsigned int i = 0; i < unk8.unk4; i++) {
        float x = fn_randRange(-unk50.unk0, unk50.unk0);
        float y = fn_randRange(-unk50.unk4, unk50.unk4);
        Struct_80007C74 across = unk8C.unk0 * x;
        Struct_80007C74 up = unk8C.unk10 * y;
        Struct_80007C74 start = unk18 + across;
        unk30.unk0[i] = start + up;
        Struct_80007C74 end = unk24 + across;
        unk40.unk0[i] = end + up;
    }
}

// 0x800A7A34
void Struct_800A76D8::fn_vt14(float dt) {
    // NON-MATCHING: first draft
    fn_axes(this);
    if (dt == 0.0f) {
        return;
    }
    unk0 += dt;
    if (unkD8_10) {
        return;
    }
    fn_800A77EC(&unk50);
    for (unsigned int i = 0; i < unk8.unk4; i++) {
        Struct_80009A94<Struct_800A7DC4>& line = unk8.unk0[i];
        unsigned int count = line.unk4;
        for (unsigned int j = 0; j < count; j++) {
            float t = (float)j / (float)(count - 1);
            Struct_800A7DC4& p = line[j];
            Struct_80007C74 end = unk40[i];
            end *= t;
            Struct_80007C74 start = unk30[i] * (1.0f - t);
            p = end + start;
            if (j != 0 && j != count - 1) {
                float x = fn_randRange(-unk58.x, unk58.x);
                float y = fn_randRange(-unk58.y, unk58.y);
                float z = fn_randRange(-unk58.z, unk58.z);
                Struct_80007C74 across = unk8C.unk0 * x;
                Struct_80007C74 up = unk8C.unk10 * y;
                Struct_80007C74 along = unk8C.unk20 * z;
                p += across;
                p += up;
                p += along;
            }
        }
    }
}

// 0x800A7DC4
Struct_800A7DC4* Struct_800A76D8::fn_800A7DC4(int i) {
    return unk8.unk0[i].unk0;
}

// Adds a random amount (up to half of range either way) to a colour channel, kept within 0-255
static inline void fn_jitter(unsigned char& value, unsigned char range) {
    if (range != 0) {
        int v = rand() % range - (range >> 1);
        v += value;
        value = v <= 0 ? 0 : (v < 255 ? v : 255);
    }
}

// Puts a vector in a vertex
static inline void fn_set(RwV3d& to, const Struct_80007C74& v) {
    to.x = v.x;
    to.y = v.y;
    to.z = v.z;
}

// The square of a vector's length
static inline float fn_lengthSq(const RwV3d& v) {
    return v.x * v.x + v.y * v.y + v.z * v.z;
}

// Whether any of a colour's channels isn't 0
static inline bool fn_isSet(const RwRGBA& c) {
    return c.red != 0 || c.green != 0 || c.blue != 0 || c.alpha != 0;
}

// 0x800A7DD4
void Struct_800A76D8::fn_vt18() {
    // NON-MATCHING: first draft
    bool blend = true;
    if (unkD0 == 2 && unkD4 == 1) {
        blend = false;
    }
    Struct_801788E0* r = static_cast<Struct_801788E0*>(fn_80176014()->unk0.unk0[6]);
    int flags = 0x19;
    if (unk80.alpha == 0xFF && unk84.alpha == 0xFF && unk88.alpha == 0) {
        flags |= 2;
    }
    if (lbl_804E6938 == 0 || lbl_804E6938 == -1) {
        if (lbl_804E6938 != 0) {
            lbl_804E6938 = 1;
        }
        r->fn_80178CFC(1, unkCC != 0 ? (int)unkCC->unk0 : 0);
        r->fn_80178CFC(2, 1);
        r->fn_80178CFC(0xA, unkD0);
        r->fn_80178CFC(0xB, unkD4);
        r->fn_80178CFC(0xC, blend ? 1 : 0);
        r->fn_80178CFC(8, blend ? 0 : 1);
    }
    const RwMatrix* cam = RwFrameGetLTM(fn_80176014()->unk50->unk4);
    for (unsigned int i = 0; i < unk8.unk4; i++) {
        Struct_80009A94<Struct_800A7DC4>& line = unk8.unk0[i];
        unsigned int count = line.unk4;
        Struct_800A14C0_Vertex3D* verts = r->fn_80178D84(4, count * 2, flags);
        RwRGBA colour[2];
        colour[0] = unk80;
        colour[1] = unk84;
        if (fn_isSet(unk88)) {
            for (int c = 0; c < 2; c++) {
                fn_jitter(colour[c].red, unk88.red);
                fn_jitter(colour[c].green, unk88.green);
                fn_jitter(colour[c].blue, unk88.blue);
                fn_jitter(colour[c].alpha, unk88.alpha);
            }
        }
        bool fade = memcmp(&colour[0], &colour[1], sizeof(RwRGBA)) != 0;
        float uStep = unk74 / (float)(count - 1);
        float u = unkDC;
        if (unk78 != 0.0f) {
            float speed = -unk78;
            float span = unk7C * (1.0f + fabsf(unk74));
            u = 1.0f + ((float)fmod(speed * unk0, span) - span);
            if (speed < 0.0f) {
                u += span;
            }
        }
        float tStep = 1.0f / (float)(count - 1);
        for (unsigned int j = 0; j < count; j++) {
            // Half the ribbon's width across it, at its start and its end
            RwV3d start, end;
            if (unkD8_C0 == 2) {
                // Facing the camera, segment by segment
                unsigned int k = j;
                if (j == count - 1) {
                    k = j - 1;
                }
                const RwV3d& next = line.unk0[k + 1];
                Struct_80007C74 toCam = next - cam->unk30;
                Struct_80007C74 along = next - line.unk0[k];
                fn_set(start, fn_cross(toCam, along));
                if (fn_lengthSq(start) > 0.000001f) {
                    RwV3dNormalize(&start, &start);
                }
                float endWidth = 0.5f * unk70;
                float startWidth = 0.5f * unk6C;
                fn_set(end, start * endWidth);
                fn_set(start, start * startWidth);
            } else if (unkD8_C0 == 1) {
                // Facing the camera, the whole line alike
                const RwV3d& last = unk40.unk0[i];
                Struct_80007C74 toCam = last - cam->unk30;
                Struct_80007C74 along = last - unk30.unk0[i];
                fn_set(start, fn_cross(toCam, along));
                if (fn_lengthSq(start) > 0.000001f) {
                    RwV3dNormalize(&start, &start);
                }
                float startWidth = 0.5f * unk6C;
                float endWidth = 0.5f * unk70;
                fn_set(end, start * endWidth);
                fn_set(start, start * startWidth);
            } else {
                // Upright
                start.x = 0.0f;
                start.y = 0.5f * unk6C;
                start.z = 0.0f;
                end.x = 0.0f;
                end.y = 0.5f * unk70;
                end.z = 0.0f;
            }
            float t = (float)j * tStep;
            unsigned int red, green, blue, alpha;
            if (fade) {
                unsigned int rest = count - j - 1;
                green = (j * colour[1].green) / count + (rest * colour[0].green) / count;
                red = (j * colour[1].red) / count + (rest * colour[0].red) / count;
                blue = (j * colour[1].blue) / count + (rest * colour[0].blue) / count;
                alpha = (j * colour[1].alpha) / count + (rest * colour[0].alpha) / count;
            } else {
                red = colour[0].red;
                green = colour[0].green;
                blue = colour[0].blue;
                alpha = colour[0].alpha;
            }
            Struct_80007C74 fromEnd = end * t;
            Struct_80007C74 fromStart = start * (1.0f - t);
            Struct_80007C74 off = fromStart + fromEnd;
            const RwV3d& point = line.unk0[j];
            fn_set(verts[j * 2].unk0, point - off);
            verts[j * 2].unk18.red = red;
            verts[j * 2].unk18.green = green;
            verts[j * 2].unk18.blue = blue;
            verts[j * 2].unk18.alpha = alpha;
            verts[j * 2].unk1C = u;
            verts[j * 2].unk20 = 0.0f;
            fn_set(verts[j * 2 + 1].unk0, point + off);
            verts[j * 2 + 1].unk18.red = red;
            verts[j * 2 + 1].unk18.green = green;
            verts[j * 2 + 1].unk18.blue = blue;
            verts[j * 2 + 1].unk18.alpha = alpha;
            verts[j * 2 + 1].unk1C = u;
            verts[j * 2 + 1].unk20 = 1.0f;
            u += uStep;
        }
    }
}

// 0x800A8608
bool Struct_800A76D8::fn_vt1C(RwStream* stream, bool b) {
    // NON-MATCHING: first draft
    bool ok = Struct_800A62A4::fn_vt1C(stream, b);
    if (ok) {
        int version;
        RwStreamReadInt32(stream, &version, sizeof(int));
        RwStreamReadInt32(stream, &unk64, sizeof(int));
        RwStreamReadInt32(stream, &unk68, sizeof(int));
        RwStreamReadReal(stream, &unk6C, sizeof(float));
        RwStreamReadReal(stream, &unk70, sizeof(float));
        RwStreamReadReal(stream, &unk74, sizeof(float));
        RwStreamReadReal(stream, &unk78, sizeof(float));
        RwStreamReadReal(stream, &unk7C, sizeof(float));
        RwStreamReadReal(stream, &unk58.x, sizeof(RwV3d));
        RwStreamReadReal(stream, &unk50.unk0, sizeof(Struct_800A76D8_Spread));
        fn_80307F24(stream, &unk80, sizeof(RwRGBA));
        fn_80307F24(stream, &unk84, sizeof(RwRGBA));
        fn_80307F24(stream, &unk88, sizeof(RwRGBA));
        int length;
        RwStreamReadInt32(stream, &length, sizeof(int));
        if (length != 0) {
            char* name = new char[length + 1];
            fn_80307F24(stream, name, length);
            name[length] = 0;
            if (unkCC != 0) {
                RwTextureDestroy(unkCC);
            }
            Struct_8006784C* r = fn_8006784C(name);
            if (r != 0) {
                unkCC = static_cast<RwTexture*>(r->fn_80067BF0());
                if (unkCC != 0) {
                    unkCC->unk54++;
                }
            } else {
                ok = false;
            }
            delete[] name;
        }
        unsigned char mode;
        fn_80307F24(stream, &mode, 1);
        unkD8_C0 = mode;
        if (version >= 3) {
            RwStreamReadInt32(stream, &unkD0, sizeof(int));
            RwStreamReadInt32(stream, &unkD4, sizeof(int));
        } else {
            unsigned char additive;
            fn_80307F24(stream, &additive, 1);
            if (additive != 0) {
                unkD0 = 5;
                unkD4 = 2;
            } else {
                unkD0 = 2;
                unkD4 = 1;
            }
        }
        fn_800A7460();
    }
    return ok;
}

// 0x800A9004
int Struct_800A76D8::fn_vt10() {
    return 1;
}
