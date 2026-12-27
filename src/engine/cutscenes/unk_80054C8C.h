#ifndef ENGINE_UNK_80054C8C_H
#define ENGINE_UNK_80054C8C_H

#include "engine/util/unk_8005CC4C.h"
#include "engine/objects/unk_80021BB0.h"
#include "engine/files/unk_80098F50.h"
#include "engine/util/unk_8009A140.h"
#include "engine/animation/unk_8001BDBC.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/objects/parts/unk_80039F30.h"
#include "engine/util/unk_80207C28_List.h"

// The cut scenes (unk_80054EDC.cpp): a cut scene object's player, streaming the scene's file in
// shot by shot, and the actors it moves. Placeholder names throughout.

struct RpClump;
struct RpAtomic;
class Struct_8006477C;
class Struct_800477D4;
class Struct_8005583C;
class Struct_80026928;

// A key on an actor's path: when, where it is and where it faces
struct Struct_8005566C_Key {
    /* 0x00 */ float unk0;
    /* 0x04 */ Struct_80007C74 unk4;
    /* 0x10 */ Struct_80007C74 unk10;
};

// An actor's animation for a shot
struct Struct_800588BC_Anim {
    // Whether the shot moves the actor, and whether it has a skeletal animation
    /* 0x00 */ bool unk0;
    /* 0x01 */ bool unk1;
    // The skeletal animation (its key frames are in the shot's data)
    /* 0x04 */ RtAnimAnimation unk4;
    // The UV animations
    /* 0x1C */ void* unk1C;
    // The path
    /* 0x20 */ int unk20;
    /* 0x24 */ Struct_8005566C_Key* unk24;

    // The key at index i
    Struct_8005566C_Key* fn_key(int i) { return &unk24[i]; }
};

// A link from an actor's bone to an object
struct Struct_80059E14_Link {
    /* 0x00 */ Struct_80026CAC unk0;
    /* 0x04 */ int unk4;
    /* 0x08 */ Struct_8009A2A8 unk8;
};

// The links of an actor, first to last (freed with it)
typedef Struct_80207C28_List<Struct_80059E14_Link> Struct_80054F74_Links;

// An actor in the cut scene
struct Struct_80054F74 {
    Struct_80054F74(Struct_8005583C* player);
    ~Struct_80054F74();

    // Steps it on by dt with the shot's flags; sets it to time t
    bool fn_80054F74(float dt, unsigned int flags);
    bool fn_80055588(float t, bool step, unsigned int flags);
    // Where it is on its path at t (false if it has none)
    bool fn_8005566C(float t, Struct_80007C74* pos, Struct_80007C74* at) const;
    // Takes link out of its list and frees it, if there is a link
    void fn_unlink(Struct_80054F74_Links::Node* link) {
        if (link != 0) {
            unk28.fn_remove(link);
        }
    }

    // Its time in the shot, its model and the model's hierarchy
    /* 0x00 */ float unk0;
    /* 0x04 */ RpClump* unk4;
    /* 0x08 */ void* unk8;
    /* 0x0C */ RpHAnimHierarchy* unkC;
    // Its animation in the shot
    /* 0x10 */ Struct_800588BC_Anim* unk10;
    // Its resources' name, its name, and which of it
    /* 0x14 */ Struct_8009A2A8 unk14;
    /* 0x18 */ Struct_8009A2A8 unk18;
    /* 0x1C */ Struct_8009A2A8 unk1C;
    /* 0x20 */ Struct_8006440C* unk20;
    /* 0x24 */ Struct_8005583C* unk24;
    // The objects linked to its bones
    /* 0x28 */ Struct_80054F74_Links unk28;
    // Where it is and where it faces on its path, and its bounding sphere
    /* 0x30 */ Struct_80007C74 unk30;
    /* 0x3C */ Struct_80007C74 unk3C;
    /* 0x48 */ RwSphere unk48;
    /* 0x58 */ bool unk58;
    // Whether it's hidden, and whether its UV animations and hierarchy are being played
    /* 0x59 */ bool unk59;
    /* 0x5A */ bool unk5A;
    /* 0x5B */ bool unk5B;
    /* 0x5C */ float unk5C;
    /* 0x60 */ Struct_8006E550* unk60;
    // Told when it's stepped and when it goes
    /* 0x64 */ void (*unk64)(Struct_80054F74* actor, int x);
    /* 0x68 */ int unk68;
};

// An actor in a shot: its index in the shot's data, the actor, and whether it's in the shot
struct Struct_800582B4_Track {
    /* 0x00 */ int unk0;
    /* 0x04 */ unsigned int unk4;
    /* 0x08 */ bool unk8;
};

// An event in a shot: when, and what
struct Struct_800582B4_Event {
    /* 0x00 */ float unk0;
    /* 0x04 */ Struct_8009A2A8 unk4;
};

// A shot (they're kept in a ring)
struct Struct_800582B4_Shot {
    /* 0x00 */ Struct_800582B4_Shot* unk0;
    /* 0x04 */ Struct_800582B4_Shot* unk4;
    // The camera and how many there are, the sound and how many there are
    /* 0x08 */ unsigned int unk8;
    /* 0x0C */ unsigned int unkC;
    /* 0x10 */ unsigned int unk10;
    /* 0x14 */ unsigned int unk14;
    // How long it is
    /* 0x18 */ float unk18;
    /* 0x1C */ unsigned int unk1C;
    /* 0x20 */ Struct_80009A94<Struct_800582B4_Track> unk20;
    /* 0x30 */ Struct_8005CC4C<Struct_800582B4_Event> unk30;
};

// The shots read in: a ring through them, closed by the list itself
struct Struct_800582B4_ShotList {
    Struct_800582B4_ShotList() {
        unk0 = fn_end();
        unk4 = fn_end();
    }
    Struct_800582B4_Shot* fn_first() const { return unk0; }
    // Stands for the shot past the last (and before the first)
    Struct_800582B4_Shot* fn_end() { return (Struct_800582B4_Shot*)this; }
    // Frees the shots
    void fn_clear() {
        Struct_800582B4_Shot* dead;
        Struct_800582B4_Shot* s = unk0;
        while (s != fn_end()) {
            dead = s;
            s = s->unk0;
            delete dead;
        }
        unk0 = fn_end();
        unk4 = fn_end();
    }
    // The first and last
    /* 0x00 */ Struct_800582B4_Shot* unk0;
    /* 0x04 */ Struct_800582B4_Shot* unk4;
};

// A chunk of the file: where it is, how much of it is loaded, where it's loaded to
struct Struct_80057C98_Chunk {
    /* 0x00 */ int unk0;
    /* 0x04 */ unsigned int unk4;
    /* 0x08 */ unsigned char* unk8;
    /* 0x0C */ unsigned int unkC;
    /* 0x10 */ unsigned int unk10;
};

// A name the scene's names are swapped for
struct Struct_80056414_Pair {
    /* 0x00 */ Struct_8009A2A8 unk0;
    /* 0x04 */ Struct_8009A2A8 unk4;
};

// A camera key: its flags, roll, time, position and rotation
struct Struct_80058ED4_Key {
    /* 0x00 */ unsigned short unk0;
    /* 0x02 */ short unk2;
    /* 0x04 */ float unk4;
    /* 0x08 */ Struct_80007C74 unk8;
    /* 0x14 */ RtQuat unk14;
};

// The cut scene player: the cut scene object's camera part
class Struct_8005583C : public Struct_8002CE84 {
public:
    Struct_8005583C(Struct_80026928* o);
    virtual ~Struct_8005583C();
    // 0x8005D0E4
    // Releases it
    virtual void fn_vt0C() { delete this; }
    // Steps it on by dt
    virtual void fn_vt2C(float dt);

    // Stops it and lets go of everything
    bool fn_80055B5C();
    // Starts playing the named scene with the given flags and name swaps
    bool fn_80056414(unsigned int flags, const char* names);
    // Draws the actors
    bool fn_8005775C();
    // Pauses it or carries on
    void fn_80057884(bool pause);
    // Brings the effects up to date with their new places
    void fn_updateEffects();
    void fn_80057948();
    // Starts the playback
    void fn_80057980();
    // The camera's matrix
    void fn_80057B60(RwMatrixTag* m);
    // Makes the scene's set
    bool fn_80057C00();
    // Streams the file in (false when it's failed)
    bool fn_80057C98();
    // The name name is swapped for
    const Struct_8009A2A8& fn_800581F8(const char* name);
    // Reads the shot at chunk i, and starts the next one
    float fn_800582B4(int i);
    bool fn_800588BC(float t);
    // Moves the camera on (returning the key's flags)
    bool fn_80058ED4(unsigned int* flags);
    // Fades the screen
    bool fn_800592A8(int fade);
    // Makes the camera, and lets go of it
    bool fn_80059500();
    bool fn_80059764();
    // Runs the events from t0 to t1
    bool fn_80059868(float t0, float t1);
    // The events, and the name an effect made by one gets
    Struct_8009A2A8 fn_80059810(const Struct_8009A2A8& name);
    void fn_80059940(const char* args);
    void fn_80059E14(const char* args);
    void fn_8005A09C(const char* args);
    void fn_8005A30C(const char* args);
    void fn_8005A540(const char* args);
    void fn_8005A820(const char* args);
    bool fn_setLightColor(const char* args);
    bool fn_setLightRadius(const char* args);
    void fn_setDrawDistance(const char* args);
    void fn_enableFog(const char* args);
    bool fn_8005ACB0(const char* event);
    // The actor with the given name (0 if none)
    Struct_80054F74* fn_8005C2D4(const char* name);
    void fn_8005C630();

    // The actors
    const Struct_80009A94<Struct_80054F74*>& fn_actors() const { return unkF0; }
    // The chunk at index i
    Struct_80057C98_Chunk* fn_chunk(unsigned int i) { return &unkD0.unk0[i]; }
    // How many shots there are
    int fn_shotCount() {
        int n = 0;
        for (Struct_800582B4_Shot* s = unk120.unk0; s != unk120.fn_end(); s = s->unk0) {
            n++;
        }
        return n;
    }

    /* 0x28 */ Struct_80099910 unk28;
    /* 0x44 */ unsigned int unk44;
    /* 0x48 */ unsigned int* unk48;
    /* 0x4C */ unsigned char* unk4C;
    /* 0x50 */ void* unk50;
    /* 0x54 */ int unk54;
    /* 0x58 */ int unk58;
    // What it's doing
    /* 0x5C */ int unk5C;
    /* 0x60 */ bool unk60;
    /* 0x64 */ int unk64;
    // The shot's start, the time, the shot's start in the scene, the shot's end, the time a shot
    // takes at most, and the scene's end
    /* 0x68 */ float unk68;
    /* 0x6C */ float unk6C;
    /* 0x70 */ float unk70;
    /* 0x74 */ float unk74;
    /* 0x78 */ float unk78;
    /* 0x7C */ float unk7C;
    /* 0x80 */ int unk80;
    /* 0x84 */ unsigned int unk84;
    /* 0x88 */ unsigned int unk88;
    /* 0x8C */ unsigned int unk8C;
    /* 0x90 */ unsigned int unk90;
    /* 0x94 */ unsigned char* unk94;
    /* 0x98 */ bool unk98;
    /* 0x99 */ bool unk99;
    /* 0x9C */ unsigned int unk9C;
    /* 0xA0 */ int unkA0;
    // The camera: where it was and where it is, its rotation and its field of view
    /* 0xA4 */ Struct_80007C74 unkA4;
    /* 0xB0 */ Struct_80007C74 unkB0;
    /* 0xBC */ RtQuat unkBC;
    /* 0xCC */ float unkCC;
    /* 0xD0 */ Struct_80009A94<Struct_80057C98_Chunk> unkD0;
    // The cameras' ids
    /* 0xE0 */ Struct_80009A94<unsigned long> unkE0;
    /* 0xF0 */ Struct_80009A94<Struct_80054F74*> unkF0;
    /* 0x100 */ RpClump* unk100;
    /* 0x104 */ Struct_8009A2A8 unk104;
    /* 0x108 */ float* unk108;
    /* 0x10C */ Struct_80058ED4_Key* unk10C;
    /* 0x110 */ Struct_80009A94<Struct_800588BC_Anim> unk110;
    // The shots read in, first to last
    /* 0x120 */ Struct_800582B4_ShotList unk120;
    // The loaded chunks' indices, first to last
    /* 0x128 */ Struct_80207C28_List<unsigned int> unk128;
    /* 0x130 */ Struct_8005CC4C<Struct_80056414_Pair> unk130;
    /* 0x140 */ Struct_8009A2A8 unk140;
    /* 0x144 */ Struct_800477D4* unk144;
    /* 0x148 */ bool unk148;
    /* 0x14C */ Struct_80026CAC unk14C;
    /* 0x150 */ Struct_80009A94<Struct_80026CAC> unk150;
    /* 0x160 */ Struct_80009A94<Struct_80026CAC> unk160;
    /* 0x170 */ Struct_80009A94<Struct_8006477C*> unk170;
    /* 0x180 */ Struct_80009A94<Struct_8006440C*> unk180;
    // How it ended
    /* 0x190 */ int unk190;
    // The fog: whether it's on, how far, and its colour (alpha, red, green and blue, which the world
    // takes as one word)
    /* 0x194 */ bool unk194;
    /* 0x198 */ float unk198;
    union {
        /* 0x19C */ unsigned int unk19C;
        /* 0x19C */ unsigned char unk19C_argb[4];
    };
};

#endif
