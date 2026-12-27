#ifndef GAME_UNK_801257B8_H
#define GAME_UNK_801257B8_H

#include "engine/objects/unk_80021BB0.h"
#include "game/objects/unk_80126BF0.h"

// Tethered & Weathered: The part that moves the wind meter (unk_80126838.cpp), and a state machine
// that runs the states other parts define, with the tables it keeps its states in
// (unk_801257B8.cpp). Placeholder names throughout.

// A table of values by name: the names are kept in order in each of its buckets
template <class T>
struct Struct_80126020 {
    struct Node {
        /* 0x00 */ Struct_8009A2A8 unk0;
        /* 0x04 */ T unk4;
        /* 0x08 */ Node* unk8;
    };

    Struct_80126020(unsigned int buckets);
    ~Struct_80126020();
    // Takes them all out
    void fn_clear();
    // Adds a value under a name (false if the name has one already), and takes it out
    bool fn_insert(const Struct_8009A2A8& name, const T& value);
    bool fn_remove(const Struct_8009A2A8& name);
    // The value of name (0 if there isn't one)
    T* fn_find(const Struct_8009A2A8& name);

    /* 0x00 */ Node** unk0;
    /* 0x04 */ unsigned int unk4;
    /* 0x08 */ unsigned int unk8;
};

// Steps through every value of a table, bucket by bucket
template <class T>
struct Struct_80126020_Iter {
    typedef typename Struct_80126020<T>::Node Node;

    Struct_80126020_Iter(const Struct_80126020<T>& t) : unk0(t) {
        unsigned int i = 0;
        Node* n = 0;
        while (n == 0 && i < t.unk8) {
            n = t.unk0[i++];
        }
        unk8 = n;
        unk4 = i;
    }
    // Goes on to the next bucket that has something in it
    void fn_skip() {
        while (unk8 == 0 && unk4 < unk0.unk8) {
            unk8 = unk0.unk0[unk4++];
        }
    }
    void fn_next() {
        if (unk8 != 0) {
            unk8 = unk8->unk8;
        }
        fn_skip();
    }

    /* 0x00 */ const Struct_80126020<T>& unk0;
    // The next bucket, and the node it's at (0 at the end)
    /* 0x04 */ unsigned int unk4;
    /* 0x08 */ Node* unk8;
};

// A state machine's state: its name, what it does when it's entered and left, and every step
class Struct_80125D00;
typedef void (Struct_80125D00::*Struct_80125D00_Begin)();
typedef void (Struct_80125D00::*Struct_80125D00_Step)(float dt);
struct Struct_80125D00_State {
    Struct_80125D00_State(const Struct_8009A2A8& name, Struct_80125D00_Begin enter,
                          Struct_80125D00_Begin leave, Struct_80125D00_Step step);
    Struct_80125D00_State(const Struct_80125D00_State& from) { *this = from; }

    /* 0x00 */ Struct_8009A2A8 unk0;
    /* 0x04 */ Struct_80125D00_Begin unk4;
    /* 0x10 */ Struct_80125D00_Begin unk10;
    /* 0x1C */ Struct_80125D00_Step unk1C;
};

// The states of one machine, found by their names
struct Struct_80125D00_Def {
    // An empty one, and one with copies of another's states
    Struct_80125D00_Def() {
        unk0 = new Struct_80126020<Struct_80125D00_State*>(0x20);
        unk4 = 1;
    }
    Struct_80125D00_Def(const Struct_80125D00_Def& from) {
        unk0 = new Struct_80126020<Struct_80125D00_State*>(0x20);
        for (Struct_80126020_Iter<Struct_80125D00_State*> it(from.fn_states()); it.unk8 != 0; it.fn_next()) {
            fn_801258C8(it.unk8->unk0, new Struct_80125D00_State(*it.unk8->unk4));
        }
    }
    // Takes its states out, with their table
    ~Struct_80125D00_Def() {
        while (unk0->unk4 != 0) {
            Struct_80126020_Iter<Struct_80125D00_State*> it(*unk0);
            Struct_80125D00_State* s = it.unk8->unk4;
            unk0->fn_remove(it.unk8->unk0);
            delete s;
        }
        delete unk0;
    }
    // Its states
    const Struct_80126020<Struct_80125D00_State*>& fn_states() const { return *unk0; }
    // Adds a state under its name, and finds one (0 if there isn't)
    void fn_801258C8(const Struct_8009A2A8& name, Struct_80125D00_State* state);
    Struct_80125D00_State* fn_801258F4(const Struct_8009A2A8& name);

    /* 0x00 */ Struct_80126020<Struct_80125D00_State*>* unk0;
    // How many machines are using it
    /* 0x04 */ int unk4;
};

// The machines' definitions by name
struct Struct_80125D00_Table {
    Struct_80125D00_Table() { unk0 = 0; }
    ~Struct_80125D00_Table() {
        if (unk0 != 0) {
            unk0->fn_clear();
            delete unk0;
        }
    }
    // The definition with that name (0 if there isn't one)
    Struct_80125D00_Def* fn_80125CB8(const Struct_8009A2A8& name);
    // Makes the one with that name (a copy of from, or an empty one)
    Struct_80125D00_Def* fn_801259C8(const Struct_8009A2A8& name, Struct_80125D00_Def* from);
    // Takes it out, with its states
    void fn_80125BC0(const Struct_8009A2A8& name);

    /* 0x00 */ Struct_80126020<Struct_80125D00_Def*>* unk0;
};

// The one table of definitions (made and let go of by the game)
Struct_80125D00_Table* fn_801259C0();
void fn_8012592C();
void fn_80125964();

// A state machine: it runs the state it's in, and switches when it's told to (after a wait)
class Struct_80125D00 {
public:
    Struct_80125D00();
    virtual ~Struct_80125D00();
    // Tells it to go to the state with that name (at once, or after the delay)
    virtual void fn_vt0C(const Struct_8009A2A8& name, bool force, float delay);
    // Gives it the states it can be in (stopping it)
    void fn_80125D78(Struct_80125D00_Def* def);
    void fn_80125D98(Struct_80125D00_Def* def);
    // Leaves the state it's in and stops
    void fn_80125DD4();
    // Steps it on by dt
    void fn_80125EE0(float dt);

    /* 0x04 */ bool unk4;
    /* 0x08 */ Struct_80125D00_Def* unk8;
    /* 0x0C */ Struct_80125D00_State* unkC;
    /* 0x10 */ Struct_80125D00_State* unk10;
    /* 0x14 */ Struct_80125D00_State* unk14;
    /* 0x18 */ float unk18;
};

// Whether a state's name is the given one, and whether it isn't
bool fn_8012586C(const Struct_80125D00_State* s, const char* name);
bool fn_80125898(const Struct_80125D00_State* s, const char* name);

class Struct_8001DA18;

// The wind meter's part: the blend of three animations, moved by how hard the tumbleweed manager's
// (unk_8011154C.cpp) wind blows to either side
class Struct_80126838 : public Struct_80126BF0 {
public:
    Struct_80126838();
    virtual ~Struct_80126838();
    // Steps it on by dt: sets the weights from the manager's wind
    virtual void fn_vt2C(float dt);
    // Releases it
    virtual void fn_vt0C();

    // The wind it last showed
    /* 0x1A0 */ float unk1A0;
};

// Makes the meter's part for o from its data
Struct_80126838* fn_801268A0(Struct_80021F3C* o, Struct_80022270* data);

#endif
