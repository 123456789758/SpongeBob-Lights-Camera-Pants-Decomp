// The file name is made up (the original's isn't known).
// The lightning effect: several lines of points between a start and an end, joined with the
// first and last points fixed and the rest jittered each frame along the effect's axes, drawn as
// ribbons that face the camera (or hang across it) with the colours faded along them and the
// texture scrolled. The names are made up.
#include "game/effects/unk_800A6FC4.h"
#include "engine/rendering/unk_80062F18.h"
#include "game/rendering/unk_80175B84.h"
#include "game/rendering/unk_801786C8.h"
#include "game/rendering/unk_800AD704.h"
#include "engine/rendering/unk_803128D8.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

extern "C" {
RwMatrixTag* RwFrameGetLTM(RwFrame* frame);
bool RwTextureDestroy(RwTexture* texture);
RwV3d* RwV3dNormalize(RwV3d* out, const RwV3d* in);
RwStream* RwStreamReadInt32(RwStream* stream, int* ints, unsigned int size);
RwStream* RwStreamReadReal(RwStream* stream, float* reals, unsigned int size);
RwStream* RwStreamRead(RwStream* stream, void* bytes, unsigned int size);
}

// Vector maths on RenderWare's vectors (only what's used)
// (RwV3dAssign takes the destination's address once)
#define RwV3dAssign(o, a) { \
    RwV3d* to = (o);        \
    to->x = (a)->x;         \
    to->y = (a)->y;         \
    to->z = (a)->z;         \
}
#define RwV3dAdd(o, a, b) {   \
    (o)->x = (a)->x + (b)->x; \
    (o)->y = (a)->y + (b)->y; \
    (o)->z = (a)->z + (b)->z; \
}
#define RwV3dSub(o, a, b) {   \
    (o)->x = (a)->x - (b)->x; \
    (o)->y = (a)->y - (b)->y; \
    (o)->z = (a)->z - (b)->z; \
}
#define RwV3dScale(o, a, s) { \
    (o)->x = (a)->x * (s);    \
    (o)->y = (a)->y * (s);    \
    (o)->z = (a)->z * (s);    \
}
#define RwV3dCrossProduct(o, a, b) {            \
    (o)->x = (a)->y * (b)->z - (a)->z * (b)->y; \
    (o)->y = (a)->z * (b)->x - (a)->x * (b)->z; \
    (o)->z = (a)->x * (b)->y - (a)->y * (b)->x; \
}
#define RwV3dDotProduct(a, b) ((a)->x * (b)->x + (a)->y * (b)->y + (a)->z * (b)->z)

// The difference of two of RenderWare's vectors, as one of the engine's
inline Struct_80007C74 operator-(const RwV3d& a, const RwV3d& b) {
    return Struct_80007C74(a.x - b.x, a.y - b.y, a.z - b.z);
}

// Puts a vector in a vertex
inline void fn_set(RwV3d& to, const RwV3d& v) {
    to.x = v.x;
    to.y = v.y;
    to.z = v.z;
}

// Whether the render state for the effect is set up (0 never, -1 wants setting again)
signed char lbl_804E6938;

// 0x800A6FC4
Struct_800A76D8::Struct_800A76D8() {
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
    unk80.red = 0xFF;
    unk80.green = 0xFF;
    unk80.blue = 0xFF;
    unk80.alpha = 0xFF;
    unk84.red = 0xFF;
    unk84.green = 0xFF;
    unk84.blue = 0xFF;
    unk84.alpha = 0xFF;
    unk88.red = 0;
    unk88.green = 0;
    unk88.blue = 0;
    unk88.alpha = 0;
    unk58.x = 0.0f;
    unk58.y = 0.0f;
    unk58.z = 0.0f;
    unk50.unk0 = unk50.unk4 = 0.0f;
    unkD8_C0 = 0;
    unkD8_20 = 1;
    unkD8_10 = 0;
    unkDC = 0.0f;
    fn_800A7460();
}

// 0x800A710C
Struct_800A62A4* Struct_800A76D8::fn_vt0C() {
    Struct_800A76D8* o = (Struct_800A76D8*)Struct_800A62A4::fn_vt0C();
    o->unk8 = unk8;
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
        o->unkCC->refCount++;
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
    unk8.fn_resize(unk64);
    unk30.fn_resize(unk64);
    unk40.fn_resize(unk64);
    for (int i = 0; i < unk64; i++) {
        unk8[i].fn_resize(unk68 + 1);
    }
}

// 0x800A752C
void Struct_800A76D8::fn_800A752C(unsigned int lines) {
    unk64 = lines;
    unk8.fn_resize(unk64);
    fn_800A7460();
}

// 0x800A7608
void Struct_800A76D8::fn_800A7608(int points) {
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
        texture->refCount++;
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
            memset(&o->unk8C, 0, sizeof(RwMatrixTag));
        }
        o->unkD8_20 = 0;
    }
}

// 0x800A77EC
void Struct_800A76D8::fn_800A77EC(const Struct_800A76D8_Spread* spread) {
    fn_axes(this);
    unk50 = *spread;
    for (unsigned int i = 0; i < unk8.unk4; i++) {
        float x = fn_randRange(-unk50.unk0, unk50.unk0);
        float y = fn_randRange(-unk50.unk4, unk50.unk4);
        RwV3d across, up;
        RwV3dScale(&across, &unk8C.right, x);
        RwV3dScale(&up, &unk8C.up, y);
        RwV3d start, end;
        RwV3dAdd(&start, &unk18, &across);
        RwV3dAdd(&start, &start, &up);
        RwV3dAssign(&unk30[i], &start);
        RwV3dAdd(&end, &unk24, &across);
        RwV3dAdd(&end, &end, &up);
        RwV3dAssign(&unk40[i], &end);
    }
}

// 0x800A7A34
void Struct_800A76D8::fn_vt14(float dt) {
    fn_axes(this);
    if (!dt) {
        return;
    }
    unk0 += dt;
    if (unkD8_10) {
        return;
    }
    fn_800A77EC(&unk50);
    for (unsigned int i = 0; i < unk8.unk4; i++) {
        Struct_80009A94<Struct_800A7DC4>& line = unk8[i];
        unsigned int count = line.fn_count();
        for (unsigned int j = 0; j < count; j++) {
            float t = (float)j / (float)(count - 1);
            Struct_800A7DC4& p = line[j];
            RwV3d end, start;
            RwV3dScale(&end, &unk40[i], t);
            RwV3dScale(&start, &unk30[i], 1.0f - t);
            RwV3dAdd(&p, &end, &start);
            if (j != 0 && j != count - 1) {
                float x = fn_randRange(-unk58.x, unk58.x);
                float y = fn_randRange(-unk58.y, unk58.y);
                float z = fn_randRange(-unk58.z, unk58.z);
                RwV3d across, up, along;
                RwV3dScale(&across, &unk8C.right, x);
                RwV3dScale(&up, &unk8C.up, y);
                RwV3dScale(&along, &unk8C.at, z);
                RwV3dAdd(&p, &p, &across);
                RwV3dAdd(&p, &p, &up);
                RwV3dAdd(&p, &p, &along);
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

// Whether any of a colour's channels isn't 0
static inline bool fn_isSet(const RwRGBA& c) {
    return c.red != 0 || c.green != 0 || c.blue != 0 || c.alpha != 0;
}

// 0x800A7DD4
void Struct_800A76D8::fn_vt18() {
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
        r->fn_80178CFC(1, unkCC != 0 ? (int)unkCC->raster : 0);
        r->fn_80178CFC(2, 1);
        r->fn_80178CFC(0xA, unkD0);
        r->fn_80178CFC(0xB, unkD4);
        r->fn_80178CFC(0xC, blend ? 1 : 0);
        r->fn_80178CFC(8, blend ? 0 : 1);
    }
    const RwMatrixTag* cam = RwFrameGetLTM(static_cast<RwFrame*>(fn_80176014()->unk50->object.object.parent));
    for (unsigned int i = 0; i < unk8.unk4; i++) {
        Struct_80009A94<Struct_800A7DC4>& line = unk8[i];
        unsigned int count = line.fn_count();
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
        if (unk78) {
            float speed = -unk78;
            float span = unk7C * (1.0f + fabsf(unk74));
            u = 1.0f + ((float)fmod(speed * unk0, span) - span);
            if (speed < 0.0f) {
                u += span;
            }
        }
        float tStep = 1.0f / (float)(count - 1);
        for (unsigned int j = 0; j < count; j++) {
            // Half the ribbon's width across it, at its start and its end (end holds the direction to
            // the camera first, and along the start's share later)
            RwV3d start, end, along;
            if (unkD8_C0 == 2) {
                // Facing the camera, segment by segment
                unsigned int k = j == count - 1 ? j - 1 : j;
                const RwV3d* next = &line[k + 1];
                RwV3dSub(&along, next, &line[k]);
                RwV3dSub(&end, next, &cam->pos);
                RwV3d* across = &start;
                RwV3dCrossProduct(across, &end, &along);
                if (RwV3dDotProduct(across, across) > 0.000001f) {
                    RwV3dNormalize(across, across);
                }
                RwV3dScale(&end, &start, 0.5f * unk70);
                RwV3dScale(&start, &start, 0.5f * unk6C);
            } else if (unkD8_C0 == 1) {
                // Facing the camera, the whole line alike
                RwV3dSub(&along, &unk40[i], &unk30[i]);
                RwV3dSub(&end, &unk40[i], &cam->pos);
                RwV3d* across = &start;
                RwV3dCrossProduct(across, &end, &along);
                if (RwV3dDotProduct(across, across) > 0.000001f) {
                    RwV3dNormalize(across, across);
                }
                RwV3dScale(&end, &start, 0.5f * unk70);
                RwV3dScale(&start, &start, 0.5f * unk6C);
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
                red = (j * colour[1].red) / count + (rest * colour[0].red) / count;
                green = (j * colour[1].green) / count + (rest * colour[0].green) / count;
                blue = (j * colour[1].blue) / count + (rest * colour[0].blue) / count;
                alpha = (j * colour[1].alpha) / count + (rest * colour[0].alpha) / count;
            } else {
                red = colour[0].red;
                green = colour[0].green;
                blue = colour[0].blue;
                alpha = colour[0].alpha;
            }
            RwV3d off, side;
            RwV3dScale(&off, &end, t);
            RwV3dScale(&along, &start, 1.0f - t);
            RwV3dAdd(&off, &off, &along);
            unsigned int n = j * 2;
            const RwV3d& point = line[j];
            RwV3dSub(&side, &point, &off);
            fn_set(verts[n].unk0, side);
            verts[n].unk18.red = red;
            verts[n].unk18.green = green;
            verts[n].unk18.blue = blue;
            verts[n].unk18.alpha = alpha;
            verts[n].unk1C = u;
            verts[n].unk20 = 0.0f;
            RwV3dAdd(&side, &point, &off);
            fn_set(verts[n + 1].unk0, side);
            verts[n + 1].unk18.red = red;
            verts[n + 1].unk18.green = green;
            verts[n + 1].unk18.blue = blue;
            verts[n + 1].unk18.alpha = alpha;
            verts[n + 1].unk1C = u;
            verts[n + 1].unk20 = 1.0f;
            u += uStep;
        }
    }
}

// 0x800A8608
bool Struct_800A76D8::fn_vt1C(RwStream* stream, bool b) {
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
        RwStreamRead(stream, &unk80, sizeof(RwRGBA));
        RwStreamRead(stream, &unk84, sizeof(RwRGBA));
        RwStreamRead(stream, &unk88, sizeof(RwRGBA));
        int length;
        RwStreamReadInt32(stream, &length, sizeof(int));
        if (length != 0) {
            char* name = new char[length + 1];
            RwStreamRead(stream, name, length);
            name[length] = 0;
            if (unkCC != 0) {
                RwTextureDestroy(unkCC);
            }
            Struct_8006784C* r = fn_8006784C(name);
            if (r != 0) {
                unkCC = static_cast<RwTexture*>(r->fn_80067BF0());
                if (unkCC != 0) {
                    unkCC->refCount++;
                }
            } else {
                ok = false;
            }
            delete[] name;
        }
        unsigned char additive;
        unsigned char mode;
        RwStreamRead(stream, &mode, 1);
        unkD8_C0 = mode;
        if (version >= 3) {
            RwStreamReadInt32(stream, &unkD0, sizeof(int));
            RwStreamReadInt32(stream, &unkD4, sizeof(int));
        } else {
            RwStreamRead(stream, &additive, 1);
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
