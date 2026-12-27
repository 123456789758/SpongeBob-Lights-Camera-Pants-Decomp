#ifndef GAME_UNK_800AB6D8_H
#define GAME_UNK_800AB6D8_H

#include "engine/unk_types.h"
#include "engine/util/unk_8009A140.h"
#include "game/rendering/unk_800ACFEC.h"

// The animated materials (unk_800AB6D8.cpp and unk_800ACFEC.cpp): the manager keeps one entry for
// each of the materials the world's atomics use that have animations, shares them between the
// atomics, and plays their animations. Placeholder names throughout.

struct RpMaterial;
struct RpAtomic;
struct RpClump;

// A link in a list that goes round
struct Struct_800AB7CC_Link : public Struct_80008A8C {
    Struct_800AB7CC_Link() { unk0 = unk4 = 0; }
    // Puts it in front of l
    void fn_insert(Struct_80008A8C* l) {
        unk0 = l;
        unk4 = l->unk4;
        unk4->unk0 = this;
        unk0->unk4 = this;
    }
    // Takes it out of its list
    void fn_remove() {
        unk0->unk4 = unk4;
        unk4->unk0 = unk0;
        unk0 = unk4 = 0;
    }
};

// A material the manager keeps: its link in the manager's list, the material, how many atomics use
// it, where it is in the list, and how fast its animation plays
struct Struct_800ABC78_Entry {
    ~Struct_800ABC78_Entry() {
        if (unk0.unk0 != 0) {
            unk0.unk0->unk4 = unk0.unk4;
            unk0.unk4->unk0 = unk0.unk0;
        }
    }
    /* 0x00 */ Struct_800AB7CC_Link unk0;
    /* 0x08 */ RpMaterial* unk8;
    /* 0x0C */ int unkC;
    /* 0x10 */ int unk10;
    /* 0x14 */ float unk14;
};

// The list of the entries (empty while it points at itself)
struct Struct_800AB7CC_List : public Struct_80008A8C {
    Struct_800AB7CC_List() {
        unk0 = this;
        unk4 = this;
    }
    // Takes the first entry out (0 if there is none)
    Struct_800ABC78_Entry* fn_pop() {
        Struct_80008A8C* l = unk0;
        if (l == this) {
            return 0;
        }
        Struct_800ABC78_Entry* entry = reinterpret_cast<Struct_800ABC78_Entry*>(l);
        entry->unk0.fn_remove();
        return entry;
    }
};

// The animated materials' manager
class Struct_800ABC78 {
public:
    Struct_800ABC78();
    ~Struct_800ABC78();
    // Lets go of every entry
    void fn_800AB7CC();
    // Gives an atomic's data to every atomic of a clump
    void fn_800AB8AC(RpClump* clump);
    // Gives an atomic the entry of its material (the one it's given, or makes one)
    Struct_800ABC78_Entry* fn_800AB9FC(RpAtomic* atomic, Struct_800ABC78_Entry* entry);
    // Lets go of an atomic's entry
    void fn_800ABC20(RpAtomic* atomic);
    // Moves the animations on by dt (-1 for the frame's time)
    void fn_800ABC78(float dt);
    // The name a material is kept under
    Struct_8009A2A8 fn_800AC758(RpMaterial* material);
    // Finds the entry of a material with the same animations (0 if none)
    Struct_800ABC78_Entry* fn_800AC7C4(RpMaterial* material);
    // Finds the entry of the material whose texture has a name
    Struct_800ABC78_Entry* fn_800AC894(const char* name);
    // Makes an entry for a material
    Struct_800ABC78_Entry* fn_800AC978(RpMaterial* material);
    // Lets go of an entry
    void fn_800ACC6C(Struct_800ABC78_Entry* entry);
    // Sets the time of the animations of the material with a name, and how long they are
    void fn_800AC610(const char* name, float time);
    float fn_800AC69C(const char* name);
    // Sets how fast the animations of the material with a name play
    void fn_800AC560(const char* name, float speed);

    /* 0x00 */ int unk0;
    /* 0x04 */ int unk4;
    /* 0x08 */ int unk8;
    // The entries
    /* 0x0C */ Struct_800AB7CC_List unkC;
    /* 0x14 */ Struct_800AD16C unk14;
    /* 0x20 */ Struct_800ACFEC unk20;
    // The ones with animations that play
    /* 0x2C */ Struct_80009A94<Struct_800ABC78_Entry*> unk2C;
};

// Whether the game's frame time is what the animations step by (unk_8002096C.cpp)
extern float lbl_804E678C;
// The offset of the game's data in a RenderWare object (a plugin's)
extern int lbl_804E6944;

// The animations of a clump's materials by the materials' names (0 for all): stopped, started
// (looping or not), restarted, set to a time, how far they are and how long, and how fast
void fn_800ABF08(void* clump, const char* name);
void fn_800ABFC4(void* clump, const char* name);
void fn_800AC084(void* clump, const char* name, bool loop);
void fn_800AC174(void* clump, const char* name);
void fn_800AC244(void* clump, const char* name, float time);
float fn_800AC318(void* clump, const char* name);
float fn_800AC3E4(void* clump, const char* name);
void fn_800AC4BC(float speed, void* clump, const char* name);

#endif
