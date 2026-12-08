#ifndef ENGINE_UNK_80054C8C_H
#define ENGINE_UNK_80054C8C_H

#include "engine/unk_80021BB0.h"
#include "engine/unk_80098F50.h"
#include "engine/unk_8009A140.h"
#include "engine/unk_8001BDBC.h"
#include "engine/unk_8009597C.h"
#include "engine/unk_80039F30.h"
#include "engine/unk_8005CC4C.h"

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
    float unk0;
    Struct_80007C74 unk4;
    Struct_80007C74 unk10;
};

// An actor's animation for a shot
struct Struct_800588BC_Anim {
    // Whether the shot moves the actor, and whether it has a skeletal animation
    bool unk0;
    bool unk1;
    // The skeletal animation (its key frames are in the shot's data)
    RtAnimAnimation unk4;
    // The UV animations
    void* unk1C;
    // The path
    int unk20;
    Struct_8005566C_Key* unk24;

    // The key at index i
    Struct_8005566C_Key* fn_key(int i) { return &unk24[i]; }
};

// A link from an actor's bone to an object
struct Struct_80059E14_Link {
    Struct_80026CAC unk0;
    int unk4;
    Struct_8009A2A8 unk8;
    Struct_80059E14_Link* unkC;
    Struct_80059E14_Link* unk10;
};

// The links of an actor, first to last (freed with it)
struct Struct_80054F74_Links {
    ~Struct_80054F74_Links() {
        Struct_80059E14_Link* link = unk0;
        while (link != 0) {
            Struct_80059E14_Link* next = link->unk10;
            link->~Struct_80059E14_Link();
            fn_80095A24(link);
            link = next;
        }
        unk4 = 0;
        unk0 = 0;
    }
    Struct_80059E14_Link* unk0;
    Struct_80059E14_Link* unk4;
};

// A bounding sphere
struct RwSphere {
    RwV3d center;
    float radius;
};

// An actor in the cut scene
struct Struct_80054F74 {
    Struct_80054F74(Struct_8005583C* player);

    // Steps it on by dt with the shot's flags; sets it to time t
    bool fn_80054F74(float dt, unsigned int flags);
    bool fn_80055588(float t, bool step, unsigned int flags);
    // Where it is on its path at t (false if it has none)
    bool fn_8005566C(float t, Struct_80007C74* pos, Struct_80007C74* at);
    // Takes link out of its list and frees it
    void fn_unlink(Struct_80059E14_Link* link) {
        if (link != 0) {
            if (link->unkC != 0) {
                link->unkC->unk10 = link->unk10;
            }
            if (link->unk10 != 0) {
                link->unk10->unkC = link->unkC;
            }
            if (unk28.unk0 == link) {
                unk28.unk0 = link->unk10;
            }
            if (unk28.unk4 == link) {
                unk28.unk4 = link->unkC;
            }
            link->~Struct_80059E14_Link();
            fn_80095A24(link);
        }
    }
    // Adds a link at the end
    Struct_80059E14_Link* fn_addLink() {
        Struct_80059E14_Link* link = (Struct_80059E14_Link*)fn_800959F4(sizeof(Struct_80059E14_Link), 0);
        if (link != 0) {
            link->unk0.unk0 = 0;
            new (&link->unk8) Struct_8009A2A8;
        }
        if (unk28.unk4 == 0) {
            unk28.unk4 = link;
            unk28.unk0 = link;
            link->unk10 = 0;
            link->unkC = 0;
        } else {
            unk28.unk4->unk10 = link;
            link->unkC = unk28.unk4;
            link->unk10 = 0;
            unk28.unk4 = link;
        }
        return link;
    }

    // Its time in the shot, its model and the model's hierarchy
    float unk0;
    RpClump* unk4;
    void* unk8;
    RpHAnimHierarchy* unkC;
    // Its animation in the shot
    Struct_800588BC_Anim* unk10;
    // Its resources' name, its name, and which of it
    Struct_8009A2A8 unk14;
    Struct_8009A2A8 unk18;
    Struct_8009A2A8 unk1C;
    Struct_8006440C* unk20;
    Struct_8005583C* unk24;
    // The objects linked to its bones
    Struct_80054F74_Links unk28;
    // Where it is and where it faces on its path, and its bounding sphere
    Struct_80007C74 unk30;
    Struct_80007C74 unk3C;
    RwSphere unk48;
    bool unk58;
    // Whether it's hidden, and whether its UV animations and hierarchy are being played
    bool unk59;
    bool unk5A;
    bool unk5B;
    float unk5C;
    Struct_8006E550* unk60;
    // Told when it's stepped and when it goes
    void (*unk64)(Struct_80054F74* actor, int x);
    int unk68;
};

// An actor in a shot: its index in the shot's data, the actor, and whether it's in the shot
struct Struct_800582B4_Track {
    int unk0;
    unsigned int unk4;
    bool unk8;
};

// An event in a shot: when, and what
struct Struct_800582B4_Event {
    float unk0;
    Struct_8009A2A8 unk4;
};

// A shot (they're kept in a ring)
struct Struct_800582B4_Shot {
    Struct_800582B4_Shot* unk0;
    Struct_800582B4_Shot* unk4;
    // The camera and how many there are, the sound and how many there are
    unsigned int unk8;
    unsigned int unkC;
    unsigned int unk10;
    unsigned int unk14;
    // How long it is
    float unk18;
    unsigned int unk1C;
    Struct_80009A94<Struct_800582B4_Track> unk20;
    Struct_8005CC4C<Struct_800582B4_Event> unk30;
};

// A chunk of the file: where it is, how much of it is loaded, where it's loaded to
struct Struct_80057C98_Chunk {
    int unk0;
    unsigned int unk4;
    unsigned char* unk8;
    unsigned int unkC;
    unsigned int unk10;
};

// A loaded chunk (they're kept in a list)
struct Struct_80057C98_Loaded {
    unsigned int unk0;
    Struct_80057C98_Loaded* unk4;
    Struct_80057C98_Loaded* unk8;
};

// The loaded chunks, first to last (freed with the player)
struct Struct_80057C98_LoadedList {
    ~Struct_80057C98_LoadedList() { fn_clear(); }
    void fn_clear() {
        for (Struct_80057C98_Loaded* l = unk0; l != 0;) {
            Struct_80057C98_Loaded* next = l->unk8;
            fn_80095A24(l);
            l = next;
        }
        unk4 = 0;
        unk0 = 0;
    }
    Struct_80057C98_Loaded* unk0;
    Struct_80057C98_Loaded* unk4;
};

// A name the scene's names are swapped for
struct Struct_80056414_Pair {
    Struct_8009A2A8 unk0;
    Struct_8009A2A8 unk4;
};

// A camera key: its flags, roll, time, position and rotation
struct Struct_80058ED4_Key {
    unsigned short unk0;
    short unk2;
    float unk4;
    Struct_80007C74 unk8;
    RtQuat unk14;
};

// The cut scene player: the cut scene object's camera part
class Struct_8005583C : public Struct_8002CE84 {
public:
    Struct_8005583C(Struct_80026928* o);
    virtual ~Struct_8005583C();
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
    void fn_80057948();
    // Starts the playback
    void fn_80057980();
    // The camera's matrix
    void fn_80057B60(RwMatrix* m);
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

    // The chunk at index i
    Struct_80057C98_Chunk* fn_chunk(unsigned int i) { return &unkD0.unk0[i]; }
    // How many shots there are, and how many chunks are loaded
    int fn_shotCount() {
        int n = 0;
        for (Struct_800582B4_Shot* s = unk120; s != (Struct_800582B4_Shot*)&unk120; s = s->unk0) {
            n++;
        }
        return n;
    }
    unsigned int fn_loadedCount() {
        unsigned int n = 0;
        for (Struct_80057C98_Loaded* l = unk128.unk0; l != 0; l = l->unk8) {
            n++;
        }
        return n;
    }

    Struct_80099910 unk28;
    unsigned int unk44;
    unsigned int* unk48;
    unsigned char* unk4C;
    void* unk50;
    int unk54;
    int unk58;
    // What it's doing
    int unk5C;
    bool unk60;
    int unk64;
    // The shot's start, the time, the shot's start in the scene, the shot's end, the time a shot
    // takes at most, and the scene's end
    float unk68;
    float unk6C;
    float unk70;
    float unk74;
    float unk78;
    float unk7C;
    int unk80;
    unsigned int unk84;
    unsigned int unk88;
    unsigned int unk8C;
    unsigned int unk90;
    unsigned char* unk94;
    bool unk98;
    bool unk99;
    unsigned int unk9C;
    int unkA0;
    // The camera: where it was and where it is, its rotation and its field of view
    Struct_80007C74 unkA4;
    Struct_80007C74 unkB0;
    RtQuat unkBC;
    float unkCC;
    Struct_80009A94<Struct_80057C98_Chunk> unkD0;
    // The cameras' ids
    Struct_80009A94<unsigned long> unkE0;
    Struct_80009A94<Struct_80054F74*> unkF0;
    RpClump* unk100;
    Struct_8009A2A8 unk104;
    float* unk108;
    Struct_80058ED4_Key* unk10C;
    Struct_80009A94<Struct_800588BC_Anim> unk110;
    Struct_800582B4_Shot* unk120;
    Struct_800582B4_Shot* unk124;
    Struct_80057C98_LoadedList unk128;
    Struct_8005CC4C<Struct_80056414_Pair> unk130;
    Struct_8009A2A8 unk140;
    Struct_800477D4* unk144;
    bool unk148;
    Struct_80026CAC unk14C;
    Struct_80009A94<Struct_80026CAC> unk150;
    Struct_80009A94<Struct_80026CAC> unk160;
    Struct_80009A94<Struct_8006477C*> unk170;
    Struct_80009A94<Struct_8006440C*> unk180;
    // How it ended
    int unk190;
    // The fog: whether it's on, how far, and its colour (alpha, red, green and blue, which the world
    // takes as one word)
    bool unk194;
    float unk198;
    union {
        unsigned int unk19C;
        unsigned char unk19C_argb[4];
    };
};

#endif
