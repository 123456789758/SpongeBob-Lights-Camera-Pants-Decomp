#ifndef ENGINE_UNK_80023FF8_H
#define ENGINE_UNK_80023FF8_H

#include "engine/objects/unk_80021BB0.h"

// What a camera is made from
struct Struct_8002421C : public Struct_80022270 {
    // Its mode
    /* 0x60 */ Struct_80024768* unk60;
    // Its field of view (in degrees)
    /* 0x64 */ float unk64;
    // Its view offset, and its near and far planes
    /* 0x68 */ float unk68;
    /* 0x6C */ float unk6C;
    /* 0x70 */ float unk70;
    /* 0x74 */ float unk74;
    // The objects it tracks
    /* 0x78 */ const char* unk78;
    // Whether they're weighted
    /* 0x7C */ unsigned char unk7C;
};

// A shake of the camera
struct Struct_80024CAC {
    // Moves it on dt
    void fn_80024CAC(float dt);

    // The time, the times it takes to start and to stop, and when it ends
    /* 0x00 */ float unk0;
    /* 0x04 */ float unk4;
    /* 0x08 */ float unk8;
    /* 0x0C */ float unkC;
    // The time since the last offset and the time between them (below 0 once it's over)
    /* 0x10 */ float unk10;
    /* 0x14 */ float unk14;
    // How smoothly it moves between them
    /* 0x18 */ float unk18;
    // How far it shakes, its offset and the last one
    /* 0x1C */ Struct_80007C74 unk1C;
    /* 0x28 */ Struct_80007C74 unk28;
    /* 0x34 */ Struct_80007C74 unk34;
};

// An object the camera tracks, and how much it counts
struct Struct_8002563C {
    /* 0x00 */ Struct_80026CAC unk0;
    /* 0x04 */ float unk4;
};

// A plane: its normal, and how far along it the origin is
struct Struct_80025034 {
    /* 0x00 */ Struct_80007C74 unk0;
    /* 0x0C */ float unkC;
};

struct RwCamera;
class Struct_8010BFDC;
class gmMachine;

// The camera
class Struct_80023FF8 : public Struct_80021F3C {
public:
    Struct_80023FF8(const Struct_80026CAC& h, int type);
    virtual ~Struct_80023FF8();
    virtual void fn_vt20();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    // 0x80026920
    virtual unsigned int fn_vt44() { return 3; }
    // Puts it in RenderWare's camera
    virtual bool fn_vt4C(RwCamera* camera);

    // Sets its mode, blending from the last one over t
    void fn_80024768(int mode, Struct_80024768* data, float t);
    // Sets its field of view
    void fn_80024A28(float fov);
    // Sets a matrix to move it by after the rest
    void fn_80024A4C(const RwMatrixTag* m, bool pre);
    // Shakes it
    void fn_80024B30(float in, float hold, float out, float period, float smooth,
                     const Struct_80007C74* amount);
    // Puts it back where it started
    void fn_80024E94();
    // Lets its mode move it (and finds the room it's then in)
    bool fn_80024F5C(bool room);
    // One of its view's planes (in the world), and the one through three of its view's corners
    void fn_80025034(int side, Struct_80025034* plane);
    void fn_80025110(unsigned char a, unsigned char b, unsigned char c, Struct_80025034* plane);
    Struct_80007C74 fn_corner(unsigned char i);
    // Tracks only o, and adds o to the objects tracked (keeping the heaviest first)
    void fn_8002563C(Struct_80021F3C* o, float weight);
    void fn_800256D0(Struct_80021F3C* o, float weight);
    // Tracks nothing
    void fn_80025868();
    // Looks up the objects it was given to track (false if one isn't there)
    bool fn_800258BC();
    // Stops tracking o
    void fn_removeTrack(Struct_80021F3C* o);
    // Where the objects it tracks are, on average (and how many there are; -1 if not all are
    // there)
    int fn_80025AB4(Struct_80007C74* out, float dy);

    // Its mode (unk_8004CF80.h)
    class Struct_8004CF80* fn_mode();
    // Whether it's shaking
    bool fn_shaking() { return unk94 != 0 && unk94->unk14 >= 0.0f; }
    void fn_addTrack(Struct_80021F3C* o, float weight) {
        Struct_8002563C& t = unkAC.fn_add();
        t.unk0 = o;
        t.unk4 = weight;
    }

    // Its field of view, across and up
    /* 0x70 */ float unk70;
    /* 0x74 */ float unk74;
    // Its view offset
    /* 0x78 */ float unk78;
    /* 0x7C */ float unk7C;
    // Its near and far planes
    /* 0x80 */ float unk80;
    /* 0x84 */ float unk84;
    // Its mode
    /* 0x88 */ signed char unk88;
    // Whether the objects it tracks are weighted
    /* 0x89 */ bool unk89;
    // The objects it tracks, as given, and those still to look up
    /* 0x8C */ Struct_8009A2A8 unk8C;
    /* 0x90 */ Struct_8009A2A8 unk90;
    /* 0x94 */ Struct_80024CAC* unk94;
    /* 0x98 */ RwMatrixTag* unk98;
    /* 0x9C */ bool unk9C;
    // What draws it
    /* 0xA0 */ Struct_8010BFDC* unkA0;
    // Where it started, and the room it started in
    /* 0xA4 */ Struct_80007C74* unkA4;
    /* 0xA8 */ Struct_8006E550* unkA8;
    /* 0xAC */ Struct_80009A94<Struct_8002563C> unkAC;
};

// Adds the camera's script functions to a_type
void fn_80026814(gmMachine* a_machine, int a_type);

#endif
