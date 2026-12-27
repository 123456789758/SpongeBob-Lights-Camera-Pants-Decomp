#ifndef GAME_UNK_801AB774_H
#define GAME_UNK_801AB774_H

#include "engine/objects/parts/unk_80032EE0.h"
#include "engine/unk_types.h"
#include "engine/objects/unk_80021BB0.h"
#include "engine/objects/parts/unk_80031DC8.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/world/unk_800604C0.h"

// Jellyfish Jamboree: The computer player that works a net catcher (unk_801AB774.cpp). Placeholder
// names throughout.

class Struct_80187194;

// Something that's switched on and off with a square wave, and stays off for a while
struct Struct_801AB774 {
    Struct_801AB774();

    // When it was last on
    /* 0x00 */ float unk0;
    // Which half of the wave it's in
    /* 0x04 */ int unk4;
    // Whether it's on
    /* 0x08 */ bool unk8;
};

// The computer player that works a catcher's net: it finds jellyfish to catch, gets out of the way
// of the ones that would zap it, takes its catch to the extractor and slings jellyfish at others
class Struct_801AB790 {
public:
    Struct_801AB790();
    // 0x8018B830
    virtual ~Struct_801AB790() {}

    // Gives it its catcher's object
    void fn_801ABA14(const Struct_80026CAC* owner);
    // Steps it on by dt
    void fn_801ABA3C(float dt, bool active);
    // Takes its catch to where it can sling it at the extractor
    void fn_801ABDD8(float dt);
    // Looks out for jellyfish and whirlpools to get away from
    void fn_801AC350(float dt);
    // Where to aim for dir, and whether it can be done in time
    bool fn_801ACE58(Struct_80007C74* dir, Struct_80007C74* aim, float time);
    // The point dist in front of the extractor
    Struct_80007C74 fn_801AD0EC(float dist);
    // Takes its catch to the extractor
    void fn_801AD280(float dt);
    // Stops moving
    void fn_801AD3FC();
    // Whether it can go straight to p
    bool fn_801AD464(const Struct_80007C74* p, bool checkZones, float radius);
    // Goes towards p, stopping stop short of it
    void fn_801AD5B0(const Struct_80007C74* p, int mode, bool always, float dt, float stop);
    // Goes after the jellyfish it has picked
    void fn_801ADF8C(float dt);
    // Whether nothing is in the way of slinging
    bool fn_801AE67C();
    // Reads its values from the catcher's script
    void fn_801AF080();
    // Whether going to p in the given way would change where it's going
    bool fn_801AF154(const Struct_80007C74* p, int mode);
    // Starts going to p, along a path if findPath
    void fn_801AF300(const Struct_80007C74* p, int mode, bool findPath);
    // Whether it should take its catch to the extractor rather than catch o
    bool fn_801AF6C4(Struct_80021F3C* o);
    // Looks for something to do
    void fn_801AF880(float dt);
    // The catcher worth slinging at (0 if none)
    Struct_80021F3C* fn_801AFD18();
    // Where to sling from to hit o
    Struct_80007C74 fn_801AFDD4(Struct_80021F3C* o);
    // The nearest jellyfish worth catching (0 if none)
    Struct_80021F3C* fn_801B035C();
    // Starts going after o
    void fn_801B041C(Struct_80021F3C* o);
    // The catcher's object and its part
    Struct_80021F3C* fn_801B0988() const;
    Struct_80187194* fn_801B09DC() const;
    // Changes what it's doing
    void fn_801B0A34(int state);
    // How far off its aim can be
    float fn_801B0BC4();
    // Switches it on
    void fn_801B0C04();
    // Whether p is in reach of the pole
    bool fn_801B0C3C(Struct_80007C74 p, float range, float width);
    // Where its catcher is, without the height
    Struct_80007C74 fn_801B1038() const;
    // Random choices by how clever it is
    bool fn_801B10F8();
    bool fn_801B1120();
    // How clever it is, from 0 to 1
    float fn_801B1148();
    // Whether the i'th switch is on, moving it on
    bool fn_801B11DC(int i, float dt, float period, float delay, float chance);
    // Asks for a path to goal
    void fn_801B1354(const Struct_80007C74* goal);
    // Whether it's following a path or waiting for one
    bool fn_801B1464();
    // Follows its path
    void fn_801B148C(Struct_800331EC* mover);
    // Gets away from a catcher it keeps bumping into
    bool fn_801B1AC0(float dt);
    // Forgets its path
    void fn_801B1F1C();

    // Gives up moving if it's stuck or has a path
    void fn_stopIfStuck() {
        Struct_800331EC* mover = static_cast<Struct_800331EC*>(fn_801B0988()->unk28);
        bool stuck = false;
        if (mover != 0 && mover->fn_vt5C(1)) {
            stuck = true;
        }
        if (stuck || fn_801B1464()) {
            fn_801AD3FC();
        }
    }

    // What it's doing: waiting, chasing a jellyfish, slinging, going to the extractor
    /* 0x04 */ int unk4;
    // Whether to swipe, whether to let go of the sling
    /* 0x08 */ bool unk8;
    /* 0x09 */ bool unk9;
    /* 0x0A */ bool unkA;
    // How long it's been doing it, and how long it's been on
    /* 0x0C */ float unkC;
    /* 0x10 */ float unk10;
    // Whether to run
    /* 0x14 */ bool unk14;
    // How long it's been stuck
    /* 0x18 */ float unk18;
    // How far it's moved over the last 60 frames, the frames since the last full turn of the
    // history, and each frame's movement
    /* 0x1C */ Struct_80007C74 unk1C;
    /* 0x28 */ Struct_80007C74 unk28;
    /* 0x34 */ Struct_80007C74 unk34[60];
    /* 0x304 */ int unk304;
    // Whether the history has to be skipped
    /* 0x308 */ bool unk308;
    // Where it's going, and in what way
    /* 0x30C */ Struct_80007C74 unk30C;
    /* 0x318 */ int unk318;
    // The path there (from the end), and the point it's at
    /* 0x31C */ Struct_80009A94<Struct_80007C74> unk31C;
    /* 0x32C */ int unk32C;
    // The path asked for, and whether it's been asked for
    /* 0x330 */ Struct_80062440_node unk330;
    /* 0x344 */ bool unk344;
    // The catcher it's bumping into, for how long, and how long to ignore it
    /* 0x348 */ Struct_80026CAC unk348;
    /* 0x34C */ float unk34C;
    /* 0x350 */ float unk350;
    // How far off it's aiming
    /* 0x354 */ float unk354;
    /* 0x358 */ float unk358;
    // When it last dodged, and which way
    /* 0x35C */ float unk35C;
    /* 0x360 */ Struct_80007C74 unk360;
    // The jellyfish it's after, how long since it last looked, and until it next moves
    /* 0x36C */ Struct_80026CAC unk36C;
    /* 0x370 */ float unk370;
    /* 0x374 */ float unk374;
    // Which way it last aimed
    /* 0x378 */ Struct_80007C74 unk378;
    /* 0x384 */ Struct_801AB774 unk384[1];
    // The catcher's object
    /* 0x390 */ Struct_80026CAC unk390;
    // How long a jellyfish has to be out of sight to be left alone
    /* 0x394 */ float unk394;
    // Values from the script
    /* 0x398 */ float unk398;
    /* 0x39C */ float unk39C;
    /* 0x3A0 */ float unk3A0;
    /* 0x3A4 */ float unk3A4;
    /* 0x3A8 */ float unk3A8;
};

// Where to sling from to hit other
Struct_80007C74 fn_801AFE20(Struct_80021F3C* me, Struct_80021F3C* other);
// How far o is from where it would sling from to hit h's object
float fn_801B04B0(const Struct_80026CAC* h, Struct_80021F3C* o);
// Whether h's object is another catcher worth slinging at, and a jellyfish worth catching
bool fn_801B0648(const Struct_80026CAC* h, void* arg);
bool fn_801B0840(const Struct_80026CAC* h, void* arg);
// p, or a point beside it at random
Struct_80007C74 fn_801B1FE4(const Struct_80007C74* p, const Struct_80007C74* from, float spread,
                            float unused);
// Whether a is the smaller
bool fn_801B2214(const float* a, const float* b);
// The object nearest pos that passes the filter
Struct_80026CAC fn_801B222C(const Struct_80009A94<Struct_80026CAC>& list,
                            const Struct_80007C74* pos,
                            bool (*filter)(const Struct_80026CAC*, void*), void* arg);
// The object with the best score that passes the filter (and the score)
template <class K>
Struct_80026CAC fn_findBest(const Struct_80009A94<Struct_80026CAC>& list, K key,
                            float (*score)(const Struct_80026CAC*, K),
                            bool (*better)(const float*, const float*),
                            bool (*filter)(const Struct_80026CAC*, void*), void* arg,
                            float* best);

#endif
