#ifndef GAME_UNK_800A6FC4_H
#define GAME_UNK_800A6FC4_H

#include "engine/unk_types.h"
#include "engine/util/unk_8005CC4C.h"
#include "engine/text/unk_800A14C0.h"
#include "engine/objects/unk_80021BB0.h"
#include "game/effects/unk_800A6218.h"

// The lightning effect (unk_800A6FC4.cpp and unk_800A900C.cpp): several lines of points between a
// start and an end, jittered each frame, drawn as ribbons facing the camera. Placeholder names
// throughout.

struct RwTexture;
// How far the lines' ends are spread
struct Struct_800A76D8_Spread {
    /* 0x00 */ float unk0;
    /* 0x04 */ float unk4;
};

// A point on a line: RenderWare's vector, set from the engine's
struct Struct_800A7DC4 : public RwV3d {
    Struct_800A7DC4& operator=(const Struct_80007C74& v) {
        x = v.x;
        y = v.y;
        z = v.z;
        return *this;
    }
    Struct_800A7DC4& operator+=(const Struct_80007C74& v) {
        x += v.x;
        y += v.y;
        z += v.z;
        return *this;
    }
};

// The lightning effect
class Struct_800A76D8 : public Struct_800A62A4 {
public:
    Struct_800A76D8();
    virtual ~Struct_800A76D8();
    virtual Struct_800A62A4* fn_vt0C();
    virtual int fn_vt10();
    virtual void fn_vt14(float dt);
    virtual void fn_vt18();
    virtual bool fn_vt1C(RwStream* stream, bool b);

    // Makes room for the lines and their points
    void fn_800A7460();
    // Sets how many lines there are, and how many points they have
    void fn_800A752C(unsigned int lines);
    void fn_800A7608(int points);
    // Sets where it starts and ends
    void fn_800A76D8(const RwV3d* start);
    void fn_800A7704(const RwV3d* end);
    // Sets its colours: at the start, at the end, and how much each varies
    void fn_800A7730(const RwRGBA* start, const RwRGBA* end, const RwRGBA* jitter);
    // Sets its texture
    void fn_800A7794(RwTexture* texture);
    // Works out where each line starts and ends, spread by spread
    void fn_800A77EC(const Struct_800A76D8_Spread* spread);
    // The points of line i
    Struct_800A7DC4* fn_800A7DC4(int i);

    // The lines: their points (one more than the segments)
    /* 0x08 */ Struct_8005CC4C<Struct_80009A94<Struct_800A7DC4> > unk8;
    // Where it starts and ends, and where each line does
    /* 0x18 */ RwV3d unk18;
    /* 0x24 */ RwV3d unk24;
    /* 0x30 */ Struct_80009A94<Struct_800A7DC4> unk30;
    /* 0x40 */ Struct_80009A94<Struct_800A7DC4> unk40;
    /* 0x50 */ Struct_800A76D8_Spread unk50;
    // How far the points are jittered along its axes
    /* 0x58 */ RwV3d unk58;
    // How many lines, and how many segments
    /* 0x64 */ int unk64;
    /* 0x68 */ int unk68;
    // The ribbon's widths at its start and end, how the texture is stretched and scrolled along it
    /* 0x6C */ float unk6C;
    /* 0x70 */ float unk70;
    /* 0x74 */ float unk74;
    /* 0x78 */ float unk78;
    /* 0x7C */ float unk7C;
    // The colours at its start and end, and how much they vary
    /* 0x80 */ RwRGBA unk80;
    /* 0x84 */ RwRGBA unk84;
    /* 0x88 */ RwRGBA unk88;
    // The axes the points are jittered along
    /* 0x8C */ RwMatrix unk8C;
    /* 0xCC */ RwTexture* unkCC;
    // How it's blended
    /* 0xD0 */ int unkD0;
    /* 0xD4 */ int unkD4;
    // How the ribbon faces the camera, whether its axes need working out again, whether it's frozen
    /* 0xD8:0 */ unsigned char unkD8_C0 : 2;
    /* 0xD8:2 */ unsigned char unkD8_20 : 1;
    /* 0xD8:3 */ unsigned char unkD8_10 : 1;
    /* 0xDC */ float unkDC;
};

#endif
