#ifndef GAME_UNK_8018507C_H
#define GAME_UNK_8018507C_H

#include "engine/objects/unk_80021BB0.h"
#include "engine/memory/unk_8009597C.h"
#include "game/system/unk_800DA790.h"
#include "gmCallScript.h"

// Jellyfish Jamboree: The jellyfish manager's part (unk_8018507C.cpp). Placeholder names
// throughout.

class gmMachine;
class gmThread;

// A zone in the manager's list
struct Struct_8018507C_Node {
    Struct_8018507C_Node() {}

    /* 0x00 */ Struct_80026CAC unk0;
    /* 0x04 */ Struct_8018507C_Node* unk4;
    /* 0x08 */ Struct_8018507C_Node* unk8;
};

// The manager's list of the zones' objects
struct Struct_8018507C_List {
    // Goes through the zones
    struct Iterator {
        Iterator(const Struct_8018507C_List& list) : unk0(list.unk0) {}
        bool fn_valid() const { return unk0 != 0; }
        void fn_next() {
            if (unk0 != 0) {
                unk0 = unk0->unk8;
            }
        }

        /* 0x00 */ Struct_8018507C_Node* unk0;
    };

    Struct_8018507C_List() {
        unk4 = 0;
        unk0 = 0;
    }
    // Adds n at the end
    void fn_add(Struct_8018507C_Node* n) {
        if (unk4 == 0) {
            unk4 = n;
            unk0 = n;
            n->unk8 = 0;
            n->unk4 = 0;
        } else {
            unk4->unk8 = n;
            n->unk4 = unk4;
            n->unk8 = 0;
            unk4 = n;
        }
    }
    // Takes n out and frees it
    void fn_remove(Struct_8018507C_Node* n) {
        if (n == 0) {
            return;
        }
        if (n->unk4 != 0) {
            n->unk4->unk8 = n->unk8;
        }
        if (n->unk8 != 0) {
            n->unk8->unk4 = n->unk4;
        }
        if (unk0 == n) {
            unk0 = n->unk8;
        }
        if (unk4 == n) {
            unk4 = n->unk4;
        }
        fn_80095A24(n);
    }
    ~Struct_8018507C_List() {
        Struct_8018507C_Node* n = unk0;
        while (n != 0) {
            Struct_8018507C_Node* next = n->unk8;
            fn_80095A24(n);
            n = next;
        }
        unk4 = 0;
        unk0 = 0;
    }

    /* 0x00 */ Struct_8018507C_Node* unk0;
    /* 0x04 */ Struct_8018507C_Node* unk4;
};

// The jellyfish manager's part: it keeps the zones the jellyfish may be in, starts dances, runs the
// techno beat box, tells the jellyfish how near the characters are and keeps the ones zapping
class Struct_80187194;

class Struct_8018507C : public Struct_8002CE84 {
public:
    // Inline in fn_8018514C
    Struct_8018507C();
    virtual ~Struct_8018507C();
    virtual void fn_vt2C(float dt);
    virtual bool fn_vt14();
    virtual void fn_vt0C();
    // Does nothing when switched off
    virtual void fn_vt18();

    // Adds a zone's object to the list, or takes it out
    void fn_80185270(const Struct_80026CAC& h, bool add);
    void fn_80185558(float dt);
    // Tells the jellyfish how near the characters are and starts dances
    void fn_8018555C();
    // Starts or stops the beat box
    void fn_80185800(bool active, Struct_80021F3C* o);
    // Whether the beat box is on, and where
    bool fn_801858A0(Struct_80007C74* pos);
    // Makes a jellyfish of the given kind at pos (0 if it can't)
    Struct_80021F3C* fn_createJellyfish(const Struct_80007C74& pos, int kind);
    // Whether p is outside every zone for a jellyfish of the given kind
    bool fn_801858DC(const Struct_80007C74* p, Struct_80187194* catcher);
    // Cuts the move from from to to short at the zones and the scenery
    Struct_80007C74 fn_80185B14(float radius, Struct_80187194* catcher, Struct_80007C74 from, Struct_80007C74 to,
                                bool checkZones, bool* hit);

    /* 0x28 */ Struct_8018507C_List unk28;
    // Whether the jellyfish are stopped by a script
    /* 0x30 */ bool unk30;
    // Time until the next look for dances
    /* 0x34 */ float unk34;
    // The beat box: whether it's on and where it is
    /* 0x38 */ bool unk38;
    /* 0x3C */ Struct_80007C74 unk3C;
    /* 0x48 */ int unk48;
    // The beat box's beat: the first jellyfish's phase, and whether it's set
    /* 0x4C */ float unk4C;
    /* 0x50 */ bool unk50;
    // The jellyfish that are zapping
    /* 0x54 */ Struct_80009A94<Struct_80026CAC> unk54;
};

// Makes the manager's part for o (it doesn't use the data)
Struct_8018507C* fn_8018514C(Struct_80021F3C* o, Struct_80022270* data);
// The script function making a jellyfish
int fn_801865B8(gmThread* a_thread);
// Registers the scripts' functions for the manager, and the functions
void fn_80186C60(gmMachine* m);
int fn_801868E8(gmThread* a_thread);
int fn_801869E0(gmThread* a_thread);
int fn_80186B7C(gmThread* a_thread);

// Call the script function name of o, if it has one, with the given parameter

// 0x80186CB0
inline void fn_80186CB0(const Struct_80021F3C* o, const char* name, const float& a) {
    if (fn_beginScript(o, name)) {
        gmCallScript::AddParamFloat(a);
        gmCallScript::End();
    }
}

// 0x80186F1C
inline void fn_80186F1C(const Struct_80021F3C* o, const char* name, const bool& a) {
    if (fn_beginScript(o, name)) {
        gmCallScript::AddParamInt(a ? 1 : 0);
        gmCallScript::End();
    }
}

#endif
