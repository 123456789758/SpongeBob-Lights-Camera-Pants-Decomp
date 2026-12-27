#ifndef GAME_UNK_801D1E48_H
#define GAME_UNK_801D1E48_H

#include "engine/objects/unk_80021BB0.h"
#include "game/system/unk_800DA790.h"
#include "gmVector3Lib.h"

class gmMachine;

// Pedal of Honor: The part that keeps the ramps registered by scripts (unk_801D1E48.cpp). The names
// are made up.

// A ramp type's sizes
struct Struct_801D2C24_Type {
    /* 0x00 */ float unk0;  // its length
    /* 0x04 */ float unk4;  // and width
    /* 0x08 */ float unk8;
    /* 0x0C */ float unkC;
    /* 0x10 */ float unk10;
    /* 0x14 */ int unk14;
};

// A registered ramp
struct Struct_801D2C24 {
    Struct_801D2C24(Struct_8009A2A8 name);

    /* 0x00 */ Struct_800059D4 unk0;  // where it is
    /* 0x0C */ int unkC;              // its type
    /* 0x10 */ Struct_8009A2A8 unk10;
};

// 0x801D2C24
inline Struct_801D2C24::Struct_801D2C24(Struct_8009A2A8 name) {
    unk0.x = unk0.y = unk0.z = 0.0f;
    unkC = 0;
    unk10 = name;
}

// What a ramp search finds
struct Struct_801D20F8_Hit {
    /* 0x00 */ int unk0;  // the ramp's type
    /* 0x04 */ float unk4;
    /* 0x08 */ float unk8;
    /* 0x0C */ float unkC;
    /* 0x10 */ float unk10;  // its x
    /* 0x14 */ int unk14;
};

// What the object with ramps is made from
struct Struct_801D1ECC_Data : public Struct_80022270 {
    /* 0x60 */ Struct_80024768* unk60;
    /* 0x64 */ Struct_801D2C24_Type unk64[3];
};

// The part with the ramps, in four lanes, each in order of where the ramps end
class Struct_801D1ECC : public Struct_8002CE84 {
public:
    // (inlined in its maker: it has no address of its own)
    Struct_801D1ECC() : Struct_8002CE84(0, 4, 0) {
    }
    virtual ~Struct_801D1ECC();
    virtual void fn_vt0C();
    virtual bool fn_vt14();
    virtual void fn_vt2C(float dt);

    // The ramp a jump from pos in lane lands on
    bool fn_801D20F8(Struct_800059D4* pos, int lane, Struct_801D20F8_Hit* out);
    // The first ramp in lane that pos is at
    bool fn_801D21E8(Struct_800059D4* pos, int lane, Struct_800059D4* out);
    // Registers the ramp at the object with the given name
    bool fn_801D22D8(const Struct_8009A2A8& name, int lane, int type);

    /* 0x28 */ Struct_801D2C24_Type unk28[3];
    /* 0x70 */ Struct_80009A94<Struct_801D2C24*> unk70[4];
};

// 0x801D2874
// Calls o's script function name about a ramp
inline void fn_801D2874(const Struct_80021F3C* o, const char* name, const Struct_800059D4& pos,
                        const float& len, const float& width, const Struct_8009A2A8& room,
                        const int& type) {
    if (fn_beginScript(o, name)) {
        gmCallScript::AddParamUser(
            gmVector3_Create(gmCallScript::Thread()->GetMachine(), &pos.x));
        gmCallScript::AddParamFloat(len);
        gmCallScript::AddParamFloat(width);
        gmCallScript::AddParamString(room.fn_80069074());
        gmCallScript::AddParamInt(type);
        gmCallScript::End();
    }
}

// Makes the part
Struct_801D1ECC* fn_801D1ECC(Struct_80021F3C* o, Struct_80022270* data);
// Registers its scripts' function
void fn_801D26E4(gmMachine* a_machine);

#endif
