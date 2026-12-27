// The file name is made up (the original's isn't known).
// The level the game is played in: the world with the players' objects, the music, the texture
// aliases (which texture a player's character uses), the movies played, and the scripts' functions
// for them (MusicManager and SBLevel). The names are made up.
#include "game/system/unk_800CB2A0.h"
#include "game/system/unk_800D4714.h"
#include "game/system/unk_800C5BDC.h"
#include "game/system/unk_800DA9D0.h"
#include "game/system/unk_800DAB78.h"
#include "game/rendering/unk_801786C8.h"
#include "game/ui/unk_801F65A4.h"
#include "game/ui/unk_80260A60.h"
#include "engine/system/unk_8002096C.h"
#include "engine/input/unk_80029550.h"
#include "engine/objects/parts/unk_80030B20.h"
#include "engine/physics/unk_8000BE94.h"
#include "game/rendering/unk_8010BC20.h"
#include "engine/world/unk_8006E550.h"
#include "engine/files/unk_8009EB0C.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/cutscenes/unk_80054C8C.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/util/unk_8009C08C.h"
#include "engine/files/unk_80063AFC.h"
#include "engine/files/unk_80064270.h"
#include "game/players/unk_800BE874.h"
#include "game/system/unk_800FD4DC.h"
#include "game/unk_ids.h"
#include "gmArrayLib.h"
#include "gmCallScript.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Destroys n (if there is one) and frees it
static inline void fn_destroy(Struct_800C0E28_Pair* n) {
    if (n != 0) {
        n->~Struct_800C0E28_Pair();
    }
    fn_80095A24(n);
}

// The aliases a player's own textures make (the list frees them)
struct Struct_800CF10C_List : public Struct_800C0E28_List {
    Struct_800CF10C_List() {
        unk4 = 0;
        unk0 = 0;
    }
    ~Struct_800CF10C_List() {
        Struct_800C0E28_Pair* n = unk0;
        while (n != 0) {
            Struct_800C0E28_Pair* next = n->unkC;
            fn_destroy(n);
            n = next;
        }
        unk4 = 0;
        unk0 = 0;
    }
};

// Goes along the line
struct Struct_800C0E28_Iter {
    Struct_800C0E28_Iter(const Struct_800C0E28_List& list) { unk0 = list.unk0; }
    bool fn_valid() const { return unk0 != 0; }
    void operator++() {
        if (unk0 != 0) {
            unk0 = unk0->unkC;
        }
    }
    Struct_800C0E28_Pair* operator->() const { return unk0; }

    /* 0x00 */ Struct_800C0E28_Pair* unk0;
};

// What the scripts' loops step the world on with (unk_80065254.cpp)
bool fn_80067D4C();
int fn_800653E4();
// Whether ignoring the pad errors
bool lbl_804E69C8;
// The scripts' type for the objects, and for vectors
extern gmType GM_VECTOR3;
// The level being played in
extern Struct_80021F3C* lbl_804E6798;
// The scripts' arrays (gm)
extern "C" {
int stricmp(const char* a, const char* b);
}

// Loads the level (and has the engine ask for the texture aliases through fn_800CC1D8)
static Struct_8009A2A8 fn_800CC1D8(const char* name);

// The music's ends: the sound that played over it ends (so it plays on), and it ends
static void fn_800CBC0C(Struct_800477D4* s, void* data, int x);
static void fn_800CBCCC(Struct_800477D4* s, void* data, int x);

// Loads a texture
static void fn_loadTexture(const char* name) {
    fn_80067744(name, fn_800674C8("texture"), 0);
}

// The level being played in (the game keeps it in the world's place)
static inline Struct_800CB2A0* fn_level() {
    return static_cast<Struct_800CB2A0*>(lbl_804E67C8);
}

// Whether a pad has a button held (the button map, if it has one, says which bit that is)
static inline bool fn_held(Struct_80029550* pad, unsigned char button) {
    int bit = pad->unkC != 0 ? (int)pad->unkC[button] : button;
    return (pad->unk18 & (1 << bit)) != 0;
}

static inline bool fn_held(int pad, unsigned char button) {
    if (pad >= 0) {
        Struct_80029550* p = lbl_804E675C->fn_vt0C(pad, -1);
        if (p != 0 && fn_held(p, button)) {
            return true;
        }
    }
    return false;
}

// Whether it was pressed this frame
static inline bool fn_pressed(Struct_80029550* pad, unsigned int mask) {
    return (pad->unk18 & mask) != 0 && (pad->unk14 & mask) == 0;
}

static inline bool fn_pressed(int pad, unsigned int mask) {
    if (pad >= 0) {
        Struct_80029550* p = lbl_804E675C->fn_vt0C(pad, -1);
        if (p != 0 && fn_pressed(p, mask)) {
            return true;
        }
    }
    return false;
}

// The names of the i'th role of a movie's segment, and of the character it is, and who plays it
static inline const char* fn_role(Struct_801027E4_Segment* seg, int i) {
    return seg->unkD4->fn_8010229C(seg->unk6A[i]);
}

static inline const char* fn_character(Struct_801027E4_Segment* seg, int i) {
    return seg->unkD4->fn_8010229C(seg->unk9E[i]);
}

static inline const char* fn_player(Struct_801027E4_Segment* seg, int i) {
    return seg->unk0[i].unk0;
}

static inline void fn_setPlayer(Struct_801027E4_Segment* seg, int i, const char* name) {
    seg->unk0[i] = name;
}

// Whether the movie's segment can be played, and whether all of it can (there has to be an object
// to play it on)
inline bool Struct_800CB2A0::fn_segmentPlayable(const char* segment) {
    if (unk228 == 0) {
        return false;
    }
    if (fn_getObject(unk224) == 0) {
        return false;
    }
    if (unk228 != 0) {
        Struct_801027E4_Segment* seg = unk228->fn_8010296C(segment);
        if (seg != 0) {
            return seg->unkD9;
        }
    }
    return false;
}

inline bool Struct_800CB2A0::fn_moviePlayable() {
    if (unk228 == 0) {
        return false;
    }
    if (fn_getObject(unk224) == 0) {
        return false;
    }
    if (unk228 != 0) {
        return unk228->fn_80102A40();
    }
    return false;
}

// 0x800CB2A0
// The level's own data: its objects, the music, the players and the texture aliases
Struct_800CB2A0::Struct_800CB2A0() : unk1AC(0x40), unk21C(false), unk220(2) {
    unk1C0 = true;
    unk1C1 = false;
    unk174 = 0;
    unk178 = 0;
    unk1BC = -1;
}

// 0x800CB384
Struct_800CB2A0::~Struct_800CB2A0() {
    lbl_804E67E4 = 0;
}

// 0x800CB468
bool Struct_800CB2A0::fn_vt10(const char* name) {
    if (Struct_8005DF84::fn_vt10(name)) {
        lbl_804E67E4 = fn_800CC1D8;
        return true;
    }
    return false;
}

// 0x800CB4A8
// Unloads the level: the music stops and the players' objects are forgotten
bool Struct_800CB2A0::fn_vt14() {
    if (unk4) {
        if (unk178 != 0) {
            unk178->fn_whenDone(0, 0);
            unk178->fn_80047AB4(0.0f, false);
            unk178 = 0;
        }
        if (unk174 != 0) {
            unk174->fn_whenDone(0, 0);
            unk174->fn_80047AB4(0.0f, false);
            unk174 = 0;
        }
        unk170.fn_8009A2FC();
        bool r = Struct_8005DF84::fn_vt14();
        unk18C.fn_clear();
        unk1C1 = false;
        return r;
    }
    return true;
}

// 0x800CB590
void Struct_800CB2A0::fn_vt64(float dt) {
    Struct_8005DF84::fn_vt64(dt);
    switch (unk220) {
    case 0:
        unk220 = 1;
        break;
    case 1:
        unk220 = 2;
        break;
    }
}

// 0x800CB5EC
void Struct_800CB2A0::fn_vt68() {
    Struct_8005DF84::fn_vt68();
    unk1C4.fn_801CFEFC();
}

// 0x800CB620
Struct_8006E550* Struct_800CB2A0::fn_vt3C(Struct_80022270_Chunk* data) {
    if (data->unk0 == 0xA0002) {
        return new Struct_800DA9D0(this, static_cast<Struct_8006E550_Data*>(data));
    }
    return 0;
}

// 0x800CB690
Struct_8001ED98* Struct_800CB2A0::fn_vt6C() {
    return Struct_8005DF84::fn_vt6C();
}

// 0x800CB6B0
// How many objects in the room or object with the given name have any of the flags
int Struct_800CB2A0::fn_vt80(const char* name, unsigned int mask) {
    if (name == 0 || *name == '\0') {
        unk17C.fn_resize(0);
        fn_8005E50C(&unk17C, mask);
        return unk17C.unk4;
    }
    Struct_8006E550* room = fn_8005DF84(name);
    if (room != 0) {
        int n = 0;
        for (unsigned int i = 0; i < room->unk34.unk4; i++) {
            Struct_80021F3C* p = room->unk34[i];
            if ((p->unk54 & mask) != 0) {
                n++;
            }
        }
        return n;
    }
    Struct_80021F3C* o = fn_8005E4E0(name);
    if (o != 0) {
        int n = 0;
        if (o->unk2C != 0) {
            Struct_80009DAC* t = o->unk2C->unk14;
            if (t != 0 && t->unk48 == 4) {
                Struct_8000BE94* trigger = static_cast<Struct_8000BE94*>(t);
                for (int i = 0; i < (int)trigger->unkA4.unk4; i++) {
                    Struct_80030D80* p = trigger->unkA4[i]->unkC;
                    if (p != 0 && (p->unk4->unk54 & mask) != 0) {
                        n++;
                    }
                }
            }
        }
        return n;
    }
    return 0;
}

// 0x800CB810
// Whether the screen the level is played on is waiting on a button, and if so ... the pads
bool Struct_800CB2A0::fn_vt54() {
    Struct_8017990C* screen = static_cast<Struct_8017990C*>(fn_800213F0(1));
    if (screen == 0) {
        screen = static_cast<Struct_8017990C*>(fn_800213F0(2));
        if (screen == 0) {
            return false;
        }
        if (screen->fn_vt2C(9)) {
            lbl_804E675C->fn_80041FE8(8);
            return true;
        }
    } else if (screen->fn_vt2C(5)) {
        lbl_804E675C->fn_80041FE8(8);
        return true;
    }
    return false;
}

// 0x800CB8B8
bool Struct_800CB2A0::fn_vt58(unsigned int mask) {
    Struct_8017990C* screen = static_cast<Struct_8017990C*>(fn_800213F0(1));
    if (screen == 0) {
        screen = static_cast<Struct_8017990C*>(fn_800213F0(2));
    }
    if (screen == 0 || screen->unk20 != 5) {
        return false;
    }
    unk1C4.fn_801D1710();
    if (lbl_804E6798 != 0) {
        Struct_8005583C* part = static_cast<Struct_8005583C*>(lbl_804E6798->unk34);
        // a debug check over the player's ... was compiled out
        for (unsigned int i = 0; i < part->unkF0.unk4; i++) {
        }
    }
    return Struct_8005DF84::fn_vt58(0xFFFFBF78);
}

// 0x800CB984
bool Struct_800CB2A0::fn_vt5C() {
    Struct_8017990C* screen = static_cast<Struct_8017990C*>(fn_800213F0(1));
    if (screen == 0) {
        screen = static_cast<Struct_8017990C*>(fn_800213F0(2));
        if (screen == 0 || screen->unk20 != 9) {
            return false;
        }
        lbl_804E675C->fn_80042004(8);
        screen->fn_vt2C(3);
    } else {
        if (screen == 0 || screen->unk20 != 5) {
            return false;
        }
        lbl_804E675C->fn_80042004(8);
        screen->fn_vt2C(3);
    }
    return Struct_8005DF84::fn_vt5C();
}

// 0x800CBA54
// Plays the music with the given name (a second one, if x, is played on top of the first and the
// first paused)
Struct_800477D4* Struct_800CB2A0::fn_800CBA54(float time, const char* name, bool restore, bool x) {
    bool stopped = false;
    bool paused = false;
    if (unk174 != 0 && !x) {
        unk174->fn_whenDone(0, 0);
        unk174->fn_80047AB4(time, false);
        unk174 = 0;
        stopped = true;
    } else if (unk174 != 0 && x) {
        unk174->fn_80047BA4();
        paused = true;
    }
    unk178 = unk64->fn_80048FD4(Struct_8009A2A8(name), false, time);
    if (unk178 != 0 && restore) {
        unk178->fn_whenDone(fn_800CBC0C, this);
        return unk178;
    }
    if (restore) {
        // It can't be played: the music plays on
        if (stopped) {
            unk174 = unk64->fn_80048FD4(unk170, false, 0.0f);
            if (unk174 != 0) {
                unk174->fn_whenDone(fn_800CBCCC, this);
            }
        } else if (paused && unk174 != 0) {
            unk174->fn_80047BE8();
        }
    } else {
        if (unk178 != 0) {
            unk178->fn_whenDone(fn_80047788, &unk178);
        }
        unk170.fn_8009A2FC();
    }
    return unk178;
}

// 0x800CBBDC
// Stops the sound
void Struct_800CB2A0::fn_800CBBDC(float fade) {
    if (unk178 != 0) {
        unk178->fn_80047AB4(fade, false);
    }
}

// 0x800CBC0C
static void fn_800CBC0C(Struct_800477D4* s, void* data, int x) {
    Struct_800CB2A0* level = static_cast<Struct_800CB2A0*>(data);
    if (x != 0) {
        return;
    }
    level->unk178 = 0;
    if (level->unk174 == 0 && level->unk170.fn_length() != 0) {
        level->unk174 = level->unk64->fn_80048FD4(level->unk170, false, 0.0f);
        if (level->unk174 != 0) {
            level->unk174->fn_whenDone(fn_800CBCCC, level);
        }
    } else if (level->unk174 != 0) {
        if (level->unk174->fn_isPlaying()) {
            level->unk174->fn_80047BE8();
        }
    }
}

// 0x800CBCCC
static void fn_800CBCCC(Struct_800477D4* s, void* data, int x) {
    Struct_800CB2A0* level = static_cast<Struct_800CB2A0*>(data);
    if (x != 0) {
        return;
    }
    if (level->unk174 != s) {
        return;
    }
    level->unk174 = 0;
}

// Adds o's handle at the end of the list
static inline void fn_addHandle(Struct_80009A94<Struct_80026CAC>& list, Struct_80021F3C* o) {
    if (list.unk4 >= list.unk8) {
        list.fn_80009B00(list.unk4 + 1, false);
    }
    list.unk0[list.unk4++] = o;
}

// 0x800CBCEC
// Adds a player's object (the first four are kept)
bool Struct_800CB2A0::fn_800CBCEC(Struct_80021F3C* o) {
    if (o != 0) {
        fn_800CBD7C(o);
    }
    if (unk18C.unk4 >= 4) {
        return false;
    }
    fn_addHandle(unk18C, o);
    return true;
}

// 0x800CBD7C
// Takes a player's object out
void Struct_800CB2A0::fn_800CBD7C(Struct_80021F3C* o) {
    for (unsigned int i = 0; i < unk18C.unk4; i++) {
        if (fn_getObject(unk18C.unk0[i]) == o) {
            unk18C.fn_removeAt(i);
            return;
        }
    }
}

// 0x800CBE1C
// The pad the i'th player's object uses (-1 if it has none)
int Struct_800CB2A0::fn_800CBE1C(int i) {
    if (unk18C.unk4 != 0) {
        Struct_80021F3C* o = fn_getObject(unk18C.unk0[i]);
        if (o != 0 && o->unk34 != 0) {
            return static_cast<Struct_800BE874*>(o->unk34)->unk148;
        }
    }
    return -1;
}

// 0x800CBE88
bool Struct_800CB2A0::fn_800CBE88(Struct_80021F3C* o) {
    fn_800CBF04(o);
    fn_addHandle(unk19C, o);
    return true;
}

// 0x800CBF04
void Struct_800CB2A0::fn_800CBF04(Struct_80021F3C* o) {
    for (unsigned int i = 0; i < unk19C.unk4; i++) {
        if (unk19C.unk0[i] == o) {
            unk19C.fn_removeAt(i);
            return;
        }
    }
}

// 0x800CBFB8
// Loads the texture aliases from a file: which textures stand for other textures, and what a
// player's own are prefixed with
bool Struct_800CB2A0::fn_800CBFB8(const char* path) {
    Struct_80099910 file;
    if (!file.fn_800999C8(path, 1)) {
        return false;
    }
    Struct_8009F1C0 doc;
    if (doc.fn_8009F884(&file)) {
        Struct_8009F0C0* root = doc.unk0;
        if (strcmp(root->unk14.unk0, "TextureAliases") == 0) {
            for (Struct_8009F0C0* e = root->fn_800A0220(); e != 0; e = e->fn_8009F0C0()) {
                if (strcmp(e->unk14.unk0, "AliasToAlias") == 0) {
                    const char* name = e->unk8.fn_8009EB0C("name");
                    const char* target = e->unk8.fn_8009EB0C("targetAlias");
                    Struct_8009A2A8 key(name);
                    key.fn_8009AE88();
                    Struct_800D1738_Value value;
                    value.unk0 = target;
                    value.unk0.fn_8009AE88();
                    value.unk4 = true;
                    unk1AC.fn_insert(key, value);
                } else if (strcmp(e->unk14.unk0, "PlayerTextureAliasPrefix") == 0) {
                    unk1B8 = e->unk8.fn_8009EB0C("name");
                }
            }
        } else {
            return false;
        }
    }
    return true;
}

// 0x800CC1D8
// What the engine asks for the texture a name is aliased to: the level's
static Struct_8009A2A8 fn_800CC1D8(const char* name) {
    if (lbl_804E67C8 != 0 && name != 0) {
        return fn_level()->fn_800CC238(name);
    }
    return Struct_8009A2A8("");
}

// 0x800CC238
// What a name is aliased to (an alias to an alias is followed once)
Struct_8009A2A8 Struct_800CB2A0::fn_800CC238(const char* name) {
    Struct_8009A2A8 key(name);
    Struct_800D1738_Value* v = unk1AC.fn_find(key);
    if (v != 0) {
        if (v->unk4) {
            Struct_800D1738_Value* v2 = unk1AC.fn_find(v->unk0);
            if (v2 != 0) {
                return Struct_8009A2A8(v2->unk0);
            }
        }
        return Struct_8009A2A8(v->unk0);
    }
    return Struct_8009A2A8("");
}

// 0x800CC308
// Whether the level's objects are ... (those that are loaded are told when it turns on)
void Struct_800CB2A0::fn_800CC308(bool b) {
    if (unk1C0 != b) {
        unk1C0 = b;
        if (b) {
            for (unsigned int i = 0; i < unk1C; i++) {
                if (unk20[i] != 0) {
                    static_cast<Struct_800DA9D0*>(unk20[i])->fn_800DAB38();
                }
            }
        }
    }
}

// 0x800CC390
// Whether the pad of one of the players' objects has button held (any of them, if there's no
// player with a pad and anyIfNone)
bool Struct_800CB2A0::fn_800CC390(unsigned char button, bool anyIfNone) {
    unsigned int pads = 0;
    unsigned int objects = 0;
    Struct_800CB2A0* const level = fn_level();
    for (int i = 0; i < level->unk18C.unk4; i++) {
        Struct_80026CAC ref = level->unk18C[i];
        Struct_80021F3C* o = fn_getObject(ref);
        if (o != 0) {
            objects++;
            int pad = static_cast<Struct_800BE874*>(o->unk34)->unk148;
            if (pad >= 0) {
                pads++;
                if (fn_held(pad, button)) {
                    return true;
                }
            }
        }
    }
    if (anyIfNone && pads == 0) {
        return true;
    }
    if (objects == 0) {
        Struct_800FFF6C* profile = lbl_804E69C0->fn_profile();
        if (profile->unk2B0.unk4 != 0) {
            pads = 0;
            for (int i = 0; i < (int)profile->unk2B0.unk4; i++) {
                int pad = lbl_804E69C0->fn_profile()->fn_player(profile->unk2B0[i])->unkA8;
                if (pad >= 0) {
                    pads++;
                    if (fn_held(pad, button)) {
                        return true;
                    }
                }
            }
            if (anyIfNone && pads == 0) {
                return true;
            }
        } else {
            return true;
        }
    }
    return false;
}

// 0x800CC604
// Whether a button has been pressed (this frame) on a pad of the players
bool Struct_800CB2A0::fn_vt70(int button, bool x) {
    if (!x && lbl_804E69C0->unkB10 != -1 && lbl_804E69C0->fn_profile()->fn_80100E3C()) {
        for (unsigned int i = 0; i < 4; i++) {
            int pad = lbl_804E69C0->fn_profile()->fn_player(i)->unkA8;
            if (pad >= 0 && fn_pressed(pad, 1 << button)) {
                return true;
            }
        }
    } else {
        for (unsigned int i = 0; i < 4; i++) {
            if (fn_pressed(i, 1 << button)) {
                return true;
            }
        }
    }
    return false;
}

// 0x800CC7D0
int Struct_800CB2A0::fn_vt74() {
    if (lbl_804E69C8) {
        fn_800CC810();
        return 0;
    }
    return unk1BC >= 0 ? 1 : 0;
}

// 0x800CC810
// Stops the pad error handling ...
void Struct_800CB2A0::fn_800CC810() {
    unk1BC = -1;
    Struct_80260A60* p = fn_801F66E8()->unkE0;
    p->fn_80261D30(0);
    p->fn_802623AC(false, 0.0f);
    p->unk68 = false;
    p->fn_80262194(false, 0);
}

// 0x800CC878
void Struct_800CB2A0::fn_vt84(bool b) {
    if (!b) {
        Struct_80049D3C_Iter<Struct_8002CE84> it;
        for (it.fn_begin(&unk110); it.fn_valid(); ++it) {
            if (*it != 0) {
                (*it)->fn_vt34();
            }
        }
    }
}

// 0x800CC930
// Sets which character the profile has picked in the movies of the current difficulty
void Struct_800CB2A0::fn_800CC930(const char* character) {
    int i = lbl_804E69C0->fn_profile()->unk2D4;
    if (i >= 0 && i < fn_800C5D10()) {
        if (lbl_804E69C0->unk8CC.unk80 == 0) {
            fn_800CCA24("bronze", fn_800C5CFC(i)->unk0, character);
        } else if (lbl_804E69C0->unk8CC.unk80 == 1) {
            fn_800CCA24("silver", fn_800C5CFC(i)->unk0, character);
        } else {
            fn_800CCA24("gold", fn_800C5CFC(i)->unk0, character);
        }
    }
}

// 0x800CCA24
// Has the character play role in the movie's segments (and every role played by the same character
// as it), working out which segments are then playable
void Struct_800CB2A0::fn_800CCA24(const char* movieName, const char* role, const char* character) {
    Struct_8009A2A8 who(character);
    if (who.fn_length() != 0) {
        // (as the movies spell it)
        who.fn_8009AE88();
        if (strcmp(who.unk0, "spongebob") == 0) {
            who = "bob";
        } else if (strcmp(who.unk0, "squidward") == 0) {
            who = "squid";
        } else if (strcmp(who.unk0, "plankton") == 0) {
            who = "plank";
        } else if (strcmp(who.unk0, "patrick") == 0) {
            who = "pat";
        }
    }
    unsigned int count;
    Struct_801027E4* movie = lbl_804E69C0->fn_80103010(movieName);
    unsigned int j;
    bool missing;
    if (movie != 0) {
        count = movie->unk4.unk4;
        for (unsigned int s = 0; s < count; s++) {
            Struct_801027E4_Segment* seg = movie->fn_80102A1C(s);
            if (seg != 0) {
                missing = false;
                for (j = 0; j < 0x1A; j++) {
                    if (strcmp(fn_role(seg, j), role) == 0) {
                        fn_setPlayer(seg, j, who.unk0);
                        for (unsigned int k = 0; k < 0x1A; k++) {
                            if (j != k) {
                                const char* other = fn_character(seg, k);
                                if (strcmp(fn_character(seg, j), other) == 0) {
                                    fn_setPlayer(seg, k, who.unk0);
                                }
                            }
                        }
                    }
                }
                for (j = 0; j < 0x1A; j++) {
                    if (*fn_role(seg, j) != '\0' && *fn_player(seg, j) == '\0') {
                        missing = true;
                        break;
                    }
                }
                seg->unkD9 = !missing;
            }
        }
    }
}

// The character playing role in the movie ("" if none)
static inline const char* fn_roleCharacter(const char* movieName, const char* role) {
    Struct_801027E4* movie = lbl_804E69C0->fn_80103010(movieName);
    if (movie != 0) {
        unsigned int count = movie->unk4.fn_count();
        for (unsigned int s = 0; s < count; s++) {
            Struct_801027E4_Segment* seg = movie->fn_80102A1C(s);
            if (seg != 0) {
                for (unsigned int j = 0; j < 0x1A; j++) {
                    if (strcmp(fn_role(seg, j), role) == 0) {
                        return fn_player(seg, j);
                    }
                }
            }
        }
    }
    return "";
}

// The group the profile being used has picked
static inline int fn_pickedGroup() {
    return lbl_804E69C0->fn_profile()->unk2D4;
}

// 0x800CCCA4
// The index of the character playing role (the profile's picked one if role is 0) in the movies
// of the current difficulty (-1 if none)
int Struct_800CB2A0::fn_800CCCA4(const char* role) {
    int pick = fn_pickedGroup();
    if (pick >= 0 && pick < fn_800C5D10()) {
        const char* name = role == 0 ? fn_800C5CFC(pick)->unk0 : role;
        int difficulty = lbl_804E69C0->unk8CC.fn_difficulty();
        Struct_8009A2A8 who("");
        if (difficulty == 0) {
            who = fn_roleCharacter("bronze", name);
        } else if (difficulty == 1) {
            who = fn_roleCharacter("silver", name);
        } else {
            who = fn_roleCharacter("gold", name);
        }
        if (who.fn_length() != 0) {
            who.fn_8009AE88();
            if (strcmp(who.unk0, "bob") == 0) {
                who = "SpongeBob";
            } else if (strcmp(who.unk0, "squid") == 0) {
                who = "Squidward";
            } else if (strcmp(who.unk0, "plank") == 0) {
                who = "Plankton";
            } else if (strcmp(who.unk0, "pat") == 0) {
                who = "Patrick";
            } else if (strcmp(who.unk0, "sandy") == 0) {
                who = "Sandy";
            } else if (strcmp(who.unk0, "krabs") == 0) {
                who = "Krabs";
            }
            return fn_800C5C88(who.unk0);
        }
    }
    return -1;
}

// The script of an object
static inline Struct_8004729C* fn_script(Struct_80021F3C* o) {
    return o->unk24;
}

// 0x800CD0A4
// Tells the script of the object the movie is played on to play a segment on its own
void Struct_800CB2A0::fn_800CD0A4(const char* segment) {
    if (unk228 == 0) {
        return;
    }
    Struct_80021F3C* hud = fn_findObject(unk224);
    if (hud == 0) {
        return;
    }
    // What the roles are played by, as "role=character,role=character"
    Struct_8009A2A8 roles("");
    if (unk228 != 0) {
        Struct_801027E4_Segment* seg = unk228->fn_8010296C(segment);
        if (seg != 0) {
            if (!seg->unkD9) {
                return;
            }
            for (unsigned int j = 0; j < 0x1A; j++) {
                const char* role = fn_role(seg, j);
                if (*role != '\0') {
                    if (roles.fn_length() != 0) {
                        roles += ",";
                    }
                    roles += fn_role(seg, j);
                    roles += "=";
                    roles += fn_player(seg, j);
                }
            }
        } else {
            return;
        }
    }
    Struct_8004729C* script = fn_script(hud);
    if (script != 0) {
        if (gmCallScript::BeginObject("CallbackPlaySegmentStandAlone", &script->unk18,
                                      script->fn_8004724C(), true)) {
            gmCallScript::Thread()->m_user = (int)hud;
            gmCallScript::AddParamString(segment);
            gmCallScript::AddParamString(roles.unk0);
            gmCallScript::End();
        }
    }
}

// 0x800CD4A4
// Tells it to play the whole movie
void Struct_800CB2A0::fn_800CD4A4() {
    Struct_801027E4* movie = unk228;
    if (movie == 0) {
        return;
    }
    Struct_80021F3C* hud = fn_findObject(unk224);
    if (hud != 0 && movie->fn_80102A40() && hud->unk24 != 0) {
        Struct_8004729C* script = hud->unk24;
        if (gmCallScript::BeginObject("CallbackPlayMovie", &script->unk18, script->fn_8004724C(),
                                      true)) {
            gmCallScript::Thread()->m_user = (int)hud;
            gmCallScript::AddParamInt(movie->unk4.unk4);
            gmCallScript::End();
        }
    }
}

// 0x800CD74C
// Tells it the data of the i'th segment (its name and its roles) as it plays it
void Struct_800CB2A0::fn_800CD74C(int i) {
    if (unk228 == 0) {
        return;
    }
    Struct_80021F3C* hud = fn_findObject(unk224);
    if (hud == 0) {
        return;
    }
    // What the roles are played by, as "role=character,role=character"
    Struct_8009A2A8 roles("");
    if (unk228 != 0) {
        Struct_801027E4_Segment* seg = unk228->fn_80102A1C(i);
        if (seg != 0) {
            if (!seg->unkD9) {
                return;
            }
            for (unsigned int j = 0; j < 0x1A; j++) {
                const char* role = fn_role(seg, j);
                if (*role != '\0') {
                    if (roles.fn_length() != 0) {
                        roles += ",";
                    }
                    roles += fn_role(seg, j);
                    roles += "=";
                    roles += fn_player(seg, j);
                }
            }
            Struct_8004729C* script = fn_script(hud);
            if (script != 0) {
                if (gmCallScript::BeginObject("CallbackMoviePlayDataTransfer", &script->unk18,
                                              script->fn_8004724C(), true)) {
                    gmCallScript::Thread()->m_user = (int)hud;
                    gmCallScript::AddParamString(seg->unkD4->fn_8010229C(seg->unk68));
                    gmCallScript::AddParamString(roles.unk0);
                    gmCallScript::End();
                }
            }
        } else {
            return;
        }
    }
}

// The object of the i'th handle of a (0 if it's been freed)
static inline Struct_80021F3C* fn_objectAt(const Struct_80009A94<Struct_80026CAC>& a, int i) {
    Struct_80026CAC ref = a[i];
    return fn_getObject(ref);
}

// 0x800CDB58
// Puts the players' objects in the order of the profile's players, giving each the pad and the
// ... of its player
void Struct_800CB2A0::fn_800CDB58() {
    Struct_80021F3C* found[4];
    unsigned int i;
    for (i = 0; i < 4; i++) {
        found[i] = 0;
    }
    for (i = 0; i < unk18C.unk4; i++) {
        found[i] = fn_objectAt(unk18C, i);
    }
    unk18C.fn_resize(0);
    for (i = 0; i < 4; i++) {
        for (int k = 0; k < 4; k++) {
            Struct_80021F3C* o = found[k];
            if (o != 0) {
                const char* name = o->unk48.unk0;
                if (stricmp(name, lbl_804E69C0->fn_profile()->fn_player(i)->unk0) == 0) {
                    Struct_800BE874* part = static_cast<Struct_800BE874*>(o->unk34);
                    if (part != 0) {
                        part->unk148 = lbl_804E69C0->fn_profile()->fn_player(i)->unkA8;
                        part->unk150 = lbl_804E69C0->fn_profile()->fn_player(i)->unkA0;
                    }
                    fn_800CBCEC(o);
                    break;
                }
            }
        }
    }
    while (unk18C.unk4 < 4) {
        fn_800CBCEC(0);
    }
}

// Where in the HUD's view (0 to 1 across, and down) a point is, as the camera with the given
// number sees it (false if it's behind it)
static bool fn_worldToScreen(int camera, const Struct_80007C74* pos, float* out) {
    Struct_8010BFDC* cam = fn_view(camera);
    float scale[2] = {0.0f, 0.0f};
    if (!fn_8010CE68(cam, pos, out, scale)) {
        return false;
    }
    if (out[2] < 0.0f) {
        return false;
    }
    float vx, vy, vw, vh;
    float sw, sh;
    Struct_801F65A4* view = fn_801F66E8();
    view->fn_801F74E0(&vx, &vy, &vw, &vh);
    view->fn_801F7504(&sw, &sh);
    out[0] = -out[0] / out[2] / scale[0] / 2.0f + 0.5f;
    out[1] = -out[1] / out[2] / scale[1] / 2.0f + 0.5f;
    if (cam != 0) {
        float cx, cy, cw, ch;
        fn_8010C17C(cam, &cx, &cy, &cw, &ch);
        out[0] = out[0] * cw + cx;
        out[1] = out[1] * ch + cy;
    }
    out[0] = out[0] * (sw / vw) - vx / vw;
    out[1] = out[1] * (sh / vh) - vy / vh;
    return true;
}

// 0x800CDE80
// PlayMusic(name, fade): plays the music with the given name
static int fn_800CDE80(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(name, 0);
    GM_FLOAT_PARAM(fade, 1, 0.0f);
    Struct_800CB2A0* level = fn_level();
    if (level != 0) {
        if (level->unk174 != 0) {
            level->unk174->fn_whenDone(0, 0);
            level->unk174->fn_80047AB4(fade, false);
            level->unk174 = 0;
        }
        level->unk170 = name;
        level->unk174 = level->unk64->fn_80048FD4(level->unk170, false, fade);
        if (level->unk174 != 0) {
            level->unk174->fn_whenDone(fn_800CBCCC, level);
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800CDFD8
// StopMusic(fade): stops the music
static int fn_800CDFD8(gmThread* a_thread) {
    Struct_800CB2A0* level = fn_level();
    if (level != 0) {
        GM_FLOAT_PARAM(fade, 0, 0.0f);
        if (level->unk174 != 0) {
            level->unk174->fn_whenDone(0, 0);
            level->unk174->fn_80047AB4(fade, false);
            level->unk174 = 0;
        }
        level->unk170.fn_8009A2FC();
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800CE0B0
// PlaySound(name, time, restore, x): plays a sound (over the music), and gives back the sound
static int fn_800CE0B0(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(name, 0);
    GM_FLOAT_PARAM(time, 1, 0.0f);
    GM_INT_PARAM(restore, 2, 1);
    GM_INT_PARAM(x, 2, 1);
    Struct_800CB2A0* level = fn_level();
    if (level != 0) {
        Struct_800477D4* sound = level->fn_800CBA54(time, name, restore != 0, x != 0);
        if (sound != 0) {
            a_thread->PushUser(sound->fn_80047D00());
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800CE244
// StopSound(fade): stops the sound
static int fn_800CE244(gmThread* a_thread) {
    Struct_800CB2A0* level = fn_level();
    if (level != 0) {
        GM_FLOAT_PARAM(fade, 0, 0.0f);
        if (level->unk178 != 0) {
            level->unk178->fn_80047AB4(fade, false);
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// Makes the players' objects for each of the 4 places from the level's TMP_Player data, as slots
// says (which player's is in each place), and writes which was made for each place (false if
// slots has one that isn't a player). In mode -1 they're all named after the place's player
static bool fn_spawnPlayers(Struct_800CB2A0* level, const int* slots, int mode, char* result) {
    for (unsigned int i = 0; i < 4; i++) {
        if (slots[i] < 0 || slots[i] >= 4) {
            return false;
        }
        char tmp[32];
        char name[32];
        sprintf(tmp, "TMP_Player_%s_%d", lbl_804E69C0->fn_profile()->fn_player(slots[i])->unk0, i);
        result[i] = slots[i] + '0';
        Struct_80022270* data = level->fn_8005EB00(tmp);
        if (data != 0) {
            strcpy(name, lbl_804E69C0->fn_profile()->fn_player(slots[i])->unk0);
            if (mode < 0) {
                strcpy(name, lbl_804E69C0->fn_profile()->fn_player(i)->unk0);
            }
            level->fn_vt48(tmp, name, data->unk4C, true);
        }
    }
    return true;
}

// 0x800CE2F4
// LoadAndConfigurePlayers(mode, first): makes the players' objects, and gives back which player
// is in which place (mode 1 makes none, -1 puts each player in its own place, -2 puts them where
// their pads are and the rest at random, else at random, or from first on in order if it's over 0)
static int fn_800CE2F4(gmThread* a_thread) {
    GM_CHECK_INT_PARAM(mode, 0);
    GM_INT_PARAM(first, 1, 0);
    Struct_800CB2A0* level = fn_level();
    char result[5] = {0};
    if (level != 0) {
        level->fn_800CC308(false);
        switch (mode) {
        case 1:
            break;
        case -1:
            for (int i = 0; i < 4; i++) {
                char tmp[32];
                char name[32];
                sprintf(tmp, "TMP_Player_%s", lbl_804E69C0->fn_profile()->fn_player(i)->unk0);
                result[i] = i + '0';
                Struct_80022270* data = level->fn_8005EB00(tmp);
                if (data != 0) {
                    strcpy(name, lbl_804E69C0->fn_profile()->fn_player(i)->unk0);
                    level->fn_vt48(tmp, name, data->unk4C, true);
                }
            }
            break;
        case -2: {
            int place[4] = {-1, -1, -1, -1};
            int left[4] = {1, 1, 1, 1};
            for (int i = 0; i < 4; i++) {
                int pad = lbl_804E69C0->fn_profile()->fn_player(i)->unkA8;
                if (pad > -1) {
                    place[pad] = i;
                    left[i] = 0;
                }
            }
            for (int i = 0; i < 4; i++) {
                if (place[i] == -1) {
                    place[i] = rand() % 4;
                    while (left[place[i]] == 0) {
                        place[i]++;
                        place[i] = place[i] % 4;
                    }
                    left[place[i]] = 0;
                }
            }
            fn_spawnPlayers(level, place, first, result);
            break;
        }
        default: {
            int order[4];
            int left[4] = {1, 1, 1, 1};
            for (int i = 0; i < 4; i++) {
                order[i] = rand() % 4;
                while (left[order[i]] == 0) {
                    order[i] = (order[i] + 1) % 4;
                }
                left[order[i]] = 0;
            }
            if (first > 0) {
                int place = first - 1;
                for (int i = 0; i < 4; i++) {
                    order[place] = i;
                    place++;
                    place = place % 4;
                }
            } else if (first < 0) {
                for (int i = 0; i < 4; i++) {
                    order[i] = 0;
                }
            }
            fn_spawnPlayers(level, order, first, result);
            break;
        }
        }
        level->fn_800CDB58();
        level->unk1C1 = true;
    }
    a_thread->PushNewString(result);
    return GM_OK;
}

// 0x800CEB14
// LoadAndConfigureTiedPlayers(): makes the players' objects of the profile's players, in the
// order of its ties, and gives back which is in which place
static int fn_800CEB14(gmThread* a_thread) {
    Struct_800CB2A0* level = static_cast<Struct_800CB2A0*>(lbl_804E67C8);
    char result[5] = {0};
    if (level != 0) {
        if (level->unk1C0) {
            level->unk1C0 = false;
        }
        Struct_80009A94<int> ties(lbl_804E69C0->fn_profile()->unk2B0);
        for (int i = 0; i < (int)ties.unk4; i++) {
            char tmp[32];
            char name[32];
            strcpy(name, lbl_804E69C0->fn_profile()->fn_player(ties[i])->unk0);
            sprintf(tmp, "TMP_Player_%s", lbl_804E69C0->fn_profile()->fn_800FFF6C(name));
            result[i] = i + '0';
            Struct_80022270* data = level->fn_8005EB00(tmp);
            if (data != 0) {
                level->fn_vt48(tmp, name, data->unk4C, true);
            }
        }
        level->fn_800CDB58();
        level->unk1C1 = true;
    }
    a_thread->PushNewString(result);
    return GM_OK;
}

// Frees the players' objects made before (through a copy of their list)
static void fn_freePlayers(Struct_800CB2A0* level) {
    Struct_80009A94<Struct_80026CAC> old(level->unk18C);
    for (unsigned int i = 0; i < old.unk4; i++) {
        Struct_80021F3C* o = fn_getObject(old.unk0[i]);
        if (o != 0) {
            o->fn_vt20();
        }
    }
}

// 0x800CED1C
// ReConfigurePlayers(places): makes the players' objects again, with the player in each place as
// the 4 digits of places say, and waits for them to load
static int fn_800CED1C(gmThread* a_thread) {
    Struct_8009C0AC timer1;
    Struct_8009C0AC timer2;
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(places, 0);
    if (strlen(places) != 4) {
        return GM_EXCEPTION;
    }
    Struct_800CB2A0* const level = fn_level();
    if (level == 0) {
        return GM_EXCEPTION;
    }
    int order[4] = {-1, -1, -1, -1};
    for (unsigned int i = 0; i < 4; i++) {
        order[i] = places[i] - '0';
        if (order[i] < 0 || order[i] >= 4) {
            return GM_EXCEPTION;
        }
    }
    level->unk1C1 = false;
    fn_freePlayers(level);
    char made[5];
    if (!fn_spawnPlayers(level, order, 0, made)) {
        return GM_EXCEPTION;
    }
    level->fn_800CDB58();
    level->unk1C1 = true;
    // Steps the level on until the new objects have loaded
    bool loaded;
    do {
        while (fn_80067D4C()) {
            fn_800653E4();
            level->fn_vt60();
        }
        loaded = true;
        for (unsigned int i = 0; i < level->unk1C; i++) {
            if (!level->unk20[i]->fn_vt3C()) {
                loaded = false;
                break;
            }
        }
    } while (!loaded);
    level->unk220 = 0;
    return GM_OK;
}

// Adds the aliases a player's own textures make
static void fn_addAliases(Struct_800CB2A0* level, Struct_80021F3C* o) {
    Struct_800CF10C_List list;
    static_cast<Struct_800BE874*>(o->unk34)->fn_800C0E28(&list, level->unk1B8);
    for (Struct_800C0E28_Iter n(list); n.fn_valid(); ++n) {
        Struct_800D1738_Value value;
        value.unk0 = n->unk4;
        value.unk4 = false;
        level->unk1AC.fn_insert(n->unk0, value);
    }
}

// Loads the textures of the aliases that aren't aliases of aliases
static void fn_loadAliases(const Struct_800CAF40<Struct_800D1738_Value>& aliases) {
    fn_80068914(true);
    for (Struct_800CAF40_Iter<Struct_800D1738_Value> it(aliases); it.fn_valid(); ++it) {
        if (!it->unk4.unk4) {
            fn_loadTexture(it->unk4.unk0.unk0);
        }
    }
    fn_80068914(false);
}

// 0x800CF10C
// LoadTextureAliasXML(path): loads the texture aliases, adds the ones the players' own textures
// make and loads the textures that aren't aliases of aliases
static int fn_800CF10C(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(path, 0);
    Struct_800CB2A0* level = fn_level();
    if (level != 0) {
        level->fn_800CBFB8(path);
        for (int i = 0; i < level->unk18C.unk4; i++) {
            Struct_80026CAC ref = level->unk18C[i];
            Struct_80021F3C* o = fn_getObject(ref);
            if (o != 0 && o->unk34 != 0) {
                fn_addAliases(level, o);
            }
        }
        fn_loadAliases(level->unk1AC);
    }
    return GM_OK;
}

// 0x800CF37C
// UnLoadTextureAliases(): lets go of the textures the aliases loaded, and forgets the aliases
static int fn_800CF37C(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    Struct_800CB2A0* level = static_cast<Struct_800CB2A0*>(lbl_804E67C8);
    if (level != 0) {
        for (Struct_800CAF40_Iter<Struct_800D1738_Value> it(level->unk1AC); it.fn_valid(); ++it) {
            if (!it->unk4.unk4) {
                Struct_8006784C* texture = fn_8006784C(it->unk4.unk0.unk0);
                if (texture != 0) {
                    texture->fn_80067BCC();
                }
            }
        }
        level->unk1AC.fn_clear();
    }
    return GM_OK;
}

// 0x800CF474
// PlayersAreLoaded(): whether the players' objects have been made and have loaded
static int fn_800CF474(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    int loaded = 0;
    Struct_800CB2A0* level = static_cast<Struct_800CB2A0*>(lbl_804E67C8);
    if (level != 0 && level->unk1C1) {
        loaded = 1;
        for (int i = 0; i < 4; i++) {
            Struct_80026CAC ref = level->unk18C[i];
            Struct_80021F3C* o = fn_getObject(ref);
            if (o != 0 && !o->unk10) {
                loaded = 0;
                break;
            }
        }
    }
    a_thread->PushInt(loaded);
    return GM_OK;
}

// 0x800CF5B0
// IsVersusScreenSkipButtonDown(): whether a player holds the button that skips the screen
static int fn_800CF5B0(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    Struct_800CB2A0* level = fn_level();
    if (level != 0) {
        a_thread->PushInt(level->fn_800CC390(13, false));
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800CF644
// GetPlayer(i): the script object of the i'th player's object
static int fn_800CF644(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(i, 0);
    Struct_800CB2A0* level = static_cast<Struct_800CB2A0*>(lbl_804E67C8);
    if (level != 0) {
        if (i >= (int)level->unk18C.unk4) {
            return GM_OK;
        }
        Struct_80026CAC ref = level->unk18C.unk0[i];
        Struct_80021F3C* o = fn_getObject(ref);
        if (o != 0 && o->unk24 != 0) {
            a_thread->PushUser(o->unk24->fn_8004724C());
        }
    }
    return GM_OK;
}

// 0x800CF76C
// GetPlayerByName(name): the script object of the player's object with the given name
static int fn_800CF76C(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(name, 0);
    Struct_800CB2A0* level = static_cast<Struct_800CB2A0*>(lbl_804E67C8);
    if (level != 0) {
        for (int i = 0; i < 4; i++) {
            Struct_80026CAC ref = level->unk18C[i];
            Struct_80021F3C* o = fn_findObject(ref);
            if (o != 0 && strcmp(name, o->unk48.unk0) == 0) {
                if (o->unk24 != 0) {
                    a_thread->PushUser(o->unk24->fn_8004724C());
                }
                break;
            }
        }
    }
    return GM_OK;
}

// 0x800CF8AC
// GetProgressiveScore(object): the score the player of the object has built up
static int fn_800CF8AC(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_USER_PARAM(Struct_80021F3C*, lbl_804E6800, o, 0);
    Struct_800CB2A0* level = static_cast<Struct_800CB2A0*>(lbl_804E67C8);
    if (level != 0) {
        for (int i = 0; i < 4; i++) {
            Struct_80026CAC ref = level->unk18C[i];
            Struct_80021F3C* player = fn_getObject(ref);
            if (player != 0 && player == o) {
                if (lbl_804E69C0->unkB10 == 0) {
                    a_thread->PushFloat(0.0f);
                } else {
                    a_thread->PushFloat(lbl_804E69C0->fn_profile()->fn_player(i)->fn_800FF250(""));
                }
                return GM_OK;
            }
        }
    }
    a_thread->PushFloat(0.0f);
    return GM_OK;
}

// 0x800CFA90
// GetDifficulty(object): the player's of the object
static int fn_800CFA90(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_USER_PARAM(Struct_80021F3C*, lbl_804E6800, o, 0);
    Struct_800CB2A0* level = static_cast<Struct_800CB2A0*>(lbl_804E67C8);
    if (level != 0) {
        for (int i = 0; i < 4; i++) {
            Struct_80026CAC ref = level->unk18C[i];
            Struct_80021F3C* player = fn_getObject(ref);
            if (player != 0 && player == o) {
                a_thread->PushFloat(lbl_804E69C0->fn_profile()->fn_player(i)->unkA0);
                return GM_OK;
            }
        }
    }
    a_thread->PushFloat(0.0f);
    return GM_OK;
}

// 0x800CFC0C
// IsWithinScreenSafe(position, camera): whether a point (a vector's or an object's) is seen
// inside the screen
static int fn_800CFC0C(gmThread* a_thread) {
    Struct_800CB2A0* level = fn_level();
    Struct_80061FC8* screen = fn_800213F0(lbl_804E674C);
    Struct_8002A6E8* hud = screen->fn_8006202C("HUD");
    if (level != 0 && hud != 0) {
        GM_CHECK_NUM_PARAMS(1);
        Struct_80007C74 pos(0.0f, 0.0f, 0.0f);
        if (a_thread->ParamType(0) == GM_VECTOR3) {
            GM_CHECK_USER_PARAM(Struct_80007C74*, GM_VECTOR3, v, 0);
            pos = *v;
        } else {
            GM_CHECK_USER_PARAM(Struct_80021F3C*, lbl_804E6800, o, 0);
            //! @bug: o isn't checked for 0 (see fn_800CFF98)
            pos = RwFrameGetLTM(o->unk6C)->pos;
        }
        int camera = 0;
        if (a_thread->GetNumParams() > 1) {
            GM_CHECK_INT_PARAM(n, 1);
            camera = n;
        }
        float at[3];
        if (fn_worldToScreen(camera, &pos, at) && at[0] >= 0.0f &&
            at[0] <= 1.0f && at[1] >= 0.0f && at[1] <= 1.0f) {
            a_thread->PushInt(1);
            return GM_OK;
        }
        a_thread->PushInt(0);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800CFF98
// GetScreenPos(position, camera): where on the screen (0 to 1 across and down, as an array of
// 2) a point is seen
static int fn_800CFF98(gmThread* a_thread) {
    Struct_800CB2A0* level = fn_level();
    if (level != 0) {
        GM_CHECK_NUM_PARAMS(1);
        Struct_80007C74 pos(0.0f, 0.0f, 0.0f);
        if (a_thread->ParamType(0) == GM_VECTOR3) {
            GM_CHECK_USER_PARAM(Struct_80007C74*, GM_VECTOR3, v, 0);
            pos = *v;
        } else {
            GM_CHECK_USER_PARAM(Struct_80021F3C*, lbl_804E6800, o, 0);
            //! @bug: o isn't checked for 0, which is what a script's object turns into once it's
            //! destroyed, so this reads through a null pointer. Rubble Rabble can crash here: the
            //! conveyer's OnJammed script waits for the camera shake's track to load, then asks
            //! where the jammed rock is on the screen. If the rock was pulled out with the lever
            //! (or broken) and destroyed during that wait, it's gone by now.
            pos = RwFrameGetLTM(o->unk6C)->pos;
        }
        int camera = 0;
        if (a_thread->GetNumParams() > 1) {
            GM_CHECK_INT_PARAM(n, 1);
            camera = n;
        }
        float at[3];
        if (fn_worldToScreen(camera, &pos, at)) {
            gmUserArray* array = gmUserArray_Create(a_thread->GetMachine(), 2);
            a_thread->PushNewUser(array, GM_ARRAY);
            gmVariable x;
            x.SetFloat(at[0]);
            array->SetAt(0, x);
            gmVariable y;
            y.SetFloat(at[1]);
            array->SetAt(1, y);
        } else {
            a_thread->PushNull();
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800D0330
// SetProgressiveScore(object, score): sets the score the player of the object has built up, held
// to the most the level's tuning lets it be
static int fn_800D0330(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    GM_CHECK_USER_PARAM(Struct_80021F3C*, lbl_804E6800, o, 0);
    GM_CHECK_FLOAT_PARAM(score, 1);
    Struct_800CB2A0* level = static_cast<Struct_800CB2A0*>(lbl_804E67C8);
    if (level != 0) {
        Struct_80102F18* const data = lbl_804E69C0;
        int i;
        int mode = data->unkB10;
        if (level->unk21C || mode == 2) {
            return GM_OK;
        }
        for (i = 0; i < 4; i++) {
            Struct_80026CAC ref = level->unk18C[i];
            Struct_80021F3C* player = fn_getObject(ref);
            if (player != 0 && player == o) {
                Struct_80103BA8* tuning = data->fn_80103BA8(fn_800DAB78());
                if (tuning != 0) {
                    if (mode == 1) {
                        float old = lbl_804E69C0->fn_profile()->fn_player(i)->fn_800FF250("");
                        score -= old;
                        score *= tuning->unk8[0];
                        if (score > tuning->unk20) {
                            score = tuning->unk20;
                        }
                        score += old;
                    } else {
                        score *= tuning->unk8[lbl_804E69C0->unk8CC.unk80];
                        if (score > tuning->unk20) {
                            score = tuning->unk20;
                        }
                    }
                }
                lbl_804E69C0->fn_profile()->fn_player(i)->fn_800FF3C4(score, "");
                return GM_OK;
            }
        }
    }
    return GM_OK;
}

// 0x800D05C4
// SetLastGameScore(object, score): sets the score the player of the object got last game, and the
// level's best if it's better
static int fn_800D05C4(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    GM_CHECK_USER_PARAM(Struct_80021F3C*, lbl_804E6800, o, 0);
    GM_CHECK_FLOAT_PARAM(score, 1);
    Struct_800CB2A0* level = static_cast<Struct_800CB2A0*>(lbl_804E67C8);
    if (level != 0) {
        for (int i = 0; i < 4; i++) {
            Struct_80026CAC ref = level->unk18C[i];
            Struct_80021F3C* player = fn_getObject(ref);
            if (player != 0 && player == o) {
                lbl_804E69C0->fn_profile()->fn_player(i)->unkA4 = score;
                if (!level->unk21C) {
                    Struct_80102F18* data = lbl_804E69C0;
                    Struct_80103BA8* tuning = data->fn_80103BA8(fn_800DAB78());
                    if (tuning != 0 && score > tuning->unk4) {
                        tuning->unk4 = score;
                    }
                }
                return GM_OK;
            }
        }
    }
    return GM_OK;
}

// 0x800D078C
// GetMovieCatalogueSize(): how many movies there are
static int fn_800D078C(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    Struct_800CB2A0* level = fn_level();
    if (level != 0) {
        a_thread->PushInt(lbl_804E69C0->unk0.unk4);
    } else {
        a_thread->PushInt(0);
    }
    return GM_OK;
}

// 0x800D0824
// AddMovie(name): adds a movie
static int fn_800D0824(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(name, 0);
    if (fn_level() != 0) {
        lbl_804E69C0->fn_80102F18(name);
    }
    return GM_OK;
}

// Adds the segment to the movie (if there is such a movie), playable
static inline void fn_addSegment(const char* movieName, const char* name) {
    Struct_801027E4* movie = lbl_804E69C0->fn_80103010(movieName);
    if (movie != 0) {
        movie->fn_801027E4(name);
        Struct_801027E4_Segment* seg = movie->fn_8010296C(name);
        seg->unkD9 = true;
    }
}

// 0x800D0898
// AddSegmentToMovie(movie, segment): adds a segment to a movie, playable as it has no roles
static int fn_800D0898(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    GM_CHECK_STRING_PARAM(movieName, 0);
    GM_CHECK_STRING_PARAM(segmentName, 1);
    if (fn_level() != 0) {
        fn_addSegment(movieName, segmentName);
    }
    return GM_OK;
}

// Puts the role, played by the character, in the first place the segment has none
static inline void fn_addRole(Struct_801027E4_Segment* seg, const char* role, const char* character) {
    for (unsigned int j = 0; j < 0x1A; j++) {
        if (strcmp(fn_role(seg, j), role) != 0 &&
            *fn_role(seg, j) == '\0') {
            seg->unk6A[j] = seg->unkD4->fn_801021C8(role);
            seg->unk9E[j] = seg->unkD4->fn_801021C8(character);
            break;
        }
    }
}

// 0x800D095C
// AddRoleToSegment(movie, segment, role, character): gives a segment of a movie a role, played by
// the character, in the first place it has none (and says it isn't playable until they're all
// played)
static int fn_800D095C(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(4);
    GM_CHECK_STRING_PARAM(movieName, 0);
    GM_CHECK_STRING_PARAM(segmentName, 1);
    GM_CHECK_STRING_PARAM(role, 2);
    GM_CHECK_STRING_PARAM(character, 3);
    if (fn_level() != 0) {
        Struct_801027E4* movie = lbl_804E69C0->fn_80103010(movieName);
        if (movie != 0) {
            Struct_801027E4_Segment* seg = movie->fn_8010296C(segmentName);
            if (seg != 0) {
                fn_addRole(seg, role, character);
                seg->unkD9 = false;
            }
        }
    }
    return GM_OK;
}

// 0x800D0ACC
// SetCharacterInRole(movie, role, character): has the character play the role in the movie
static int fn_800D0ACC(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(3);
    GM_CHECK_STRING_PARAM(movieName, 0);
    GM_CHECK_STRING_PARAM(role, 1);
    GM_CHECK_STRING_PARAM(character, 2);
    Struct_800CB2A0* level = fn_level();
    if (level != 0) {
        level->fn_800CCA24(movieName, role, character);
    }
    return GM_OK;
}

// 0x800D0B74
// SetMoviePlaybackObject(object): the object the movies are played on
static int fn_800D0B74(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_USER_PARAM(Struct_80021F3C*, lbl_804E6800, o, 0);
    Struct_800CB2A0* level = fn_level();
    if (level != 0) {
        level->unk224 = o;
    }
    return GM_OK;
}

// 0x800D0BEC
// IsMoviePlaying(): whether a movie is set to play
static int fn_800D0BEC(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    Struct_800CB2A0* level = fn_level();
    if (level != 0) {
        if (level->unk228 != 0) {
            a_thread->PushInt(1);
        } else {
            a_thread->PushInt(0);
        }
    } else {
        a_thread->PushInt(0);
    }
    return GM_OK;
}

// 0x800D0CC0
// SetCurrentMovie(name): the movie to play (and no segment of it)
static int fn_800D0CC0(gmThread* a_thread) {
    GM_CHECK_STRING_PARAM(name, 0);
    strcpy(lbl_804C3148, name);
    strcpy(lbl_804C3168, "");
    Struct_800CB2A0* level = fn_level();
    if (level != 0) {
        level->unk228 = lbl_804E69C0->fn_80103010(name);
    }
    return GM_OK;
}

// 0x800D0D60
// IsMovieSegmentPlayable(segment): whether the current movie has the segment and all its roles
// are played
static int fn_800D0D60(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(segmentName, 0);
    Struct_800CB2A0* level = fn_level();
    if (level != 0) {
        if (level->fn_segmentPlayable(segmentName)) {
            a_thread->PushInt(1);
        } else {
            a_thread->PushInt(0);
        }
    } else {
        a_thread->PushInt(0);
    }
    return GM_OK;
}

// 0x800D0EF4
// IsMoviePlayable(): whether the current movie can be played
static int fn_800D0EF4(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    Struct_800CB2A0* level = fn_level();
    if (level != 0) {
        if (level->fn_moviePlayable()) {
            a_thread->PushInt(1);
        } else {
            a_thread->PushInt(0);
        }
    } else {
        a_thread->PushInt(0);
    }
    return GM_OK;
}

// 0x800D1054
// PlayMovieSegment(segment, stand alone): plays a segment of the current movie (unless it's
// played on its own, which is left for PlayCuedMovie)
static int fn_800D1054(gmThread* a_thread) {
    GM_CHECK_STRING_PARAM(segmentName, 0);
    int standAlone = a_thread->ParamInt(1, 0);
    strcpy(lbl_804C3168, segmentName);
    if (standAlone == 0 && fn_level() != 0) {
        fn_level()->fn_800CD0A4(segmentName);
    }
    return GM_OK;
}

// 0x800D1108
// PlayMovie(): plays the current movie
static int fn_800D1108(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    if (fn_level() != 0) {
        fn_level()->fn_800CD4A4();
    }
    return GM_OK;
}

// 0x800D114C
// GetMovieSegmentData(i): has the callback told the data of a segment
static int fn_800D114C(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(i, 0);
    if (fn_level() != 0) {
        fn_level()->fn_800CD74C(i);
    }
    return GM_OK;
}

// 0x800D11B8
// PlayCuedMovie(): plays the movie (or the segment of it) that was set, and forgets them
static int fn_800D11B8(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    Struct_800CB2A0* level = fn_level();
    if (level != 0) {
        level->unk228 = lbl_804E69C0->fn_80103010(lbl_804C3148);
        if (lbl_804C3168[0] != '\0') {
            level->fn_800CD0A4(lbl_804C3168);
        } else {
            level->fn_800CD4A4();
        }
    }
    strcpy(lbl_804C3148, "");
    strcpy(lbl_804C3168, "");
    return GM_OK;
}

// 0x800D1268
// ScoreLimitsExist(): how many score limits there are
static int fn_800D1268(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    a_thread->PushInt(lbl_804E69C0->unk10.unk4);
    return GM_OK;
}

// 0x800D12BC
// CreateScoreLimit(level, a to h): sets a level's score limits
static int fn_800D12BC(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(9);
    GM_CHECK_STRING_PARAM(levelName, 0);
    GM_CHECK_FLOAT_PARAM(a, 1);
    GM_CHECK_FLOAT_PARAM(b, 2);
    GM_CHECK_FLOAT_PARAM(c, 3);
    GM_CHECK_FLOAT_PARAM(d, 4);
    GM_CHECK_FLOAT_PARAM(e, 5);
    GM_CHECK_FLOAT_PARAM(f, 6);
    GM_CHECK_FLOAT_PARAM(g, 7);
    GM_CHECK_FLOAT_PARAM(h, 8);
    int index = fn_800C5BF0(levelName);
    if (index < 0) {
        return GM_EXCEPTION;
    }
    lbl_804E69C0->fn_80103AE8(index, a, b, c, d, e, f, g, h);
    return GM_OK;
}

// 0x800D1674
// SetIgnorePadErrors(on): whether the level goes on when a pad has an error
static int fn_800D1674(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(on, 0);
    if (fn_level() != 0) {
        lbl_804E69C8 = on == 1;
    }
    return GM_OK;
}

// The scripts' functions for the music
static gmFunctionEntry lbl_8039A948[] = {
    {"PlayMusic", fn_800CDE80},
    {"StopMusic", fn_800CDFD8},
    {"PlaySound", fn_800CE0B0},
    {"StopSound", fn_800CE244},
};

// The scripts' functions for the level
static gmFunctionEntry lbl_8039A968[] = {
    {"LoadAndConfigurePlayers", fn_800CE2F4},
    {"LoadAndConfigureTiedPlayers", fn_800CEB14},
    {"ReConfigurePlayers", fn_800CED1C},
    {"LoadTextureAliasXML", fn_800CF10C},
    {"UnLoadTextureAliases", fn_800CF37C},
    {"PlayersAreLoaded", fn_800CF474},
    {"IsVersusScreenSkipButtonDown", fn_800CF5B0},
    {"GetPlayer", fn_800CF644},
    {"GetPlayerByName", fn_800CF76C},
    {"GetProgressiveScore", fn_800CF8AC},
    {"SetProgressiveScore", fn_800D0330},
    {"SetLastGameScore", fn_800D05C4},
    {"GetDifficulty", fn_800CFA90},
    {"IsWithinScreenSafe", fn_800CFC0C},
    {"GetScreenPos", fn_800CFF98},
    {"GetMovieCatalogueSize", fn_800D078C},
    {"AddMovie", fn_800D0824},
    {"AddSegmentToMovie", fn_800D0898},
    {"AddRoleToSegment", fn_800D095C},
    {"SetCharacterInRole", fn_800D0ACC},
    {"IsMoviePlaying", fn_800D0BEC},
    {"SetCurrentMovie", fn_800D0CC0},
    {"SetMoviePlaybackObject", fn_800D0B74},
    {"IsMovieSegmentPlayable", fn_800D0D60},
    {"IsMoviePlayable", fn_800D0EF4},
    {"PlayMovieSegment", fn_800D1054},
    {"PlayMovie", fn_800D1108},
    {"GetMovieSegmentData", fn_800D114C},
    {"PlayCuedMovie", fn_800D11B8},
    {"ScoreLimitsExist", fn_800D1268},
    {"CreateScoreLimit", fn_800D12BC},
    {"SetIgnorePadErrors", fn_800D1674},
};

// 0x800D16D4
void fn_800D16D4(gmMachine* a_machine) {
    a_machine->RegisterLibrary(lbl_8039A948, 4, "MusicManager");
    a_machine->RegisterLibrary(lbl_8039A968, 32, "SBLevel");
}
