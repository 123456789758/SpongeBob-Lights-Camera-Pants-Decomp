#ifndef GAME_UNK_80209CBC_H
#define GAME_UNK_80209CBC_H

#include "engine/sound/unk_80047788.h"
#include "engine/files/unk_80063AFC.h"
#include "engine/world/unk_8005C3B0.h"
#include "game/minigames/sandstadium/beatsme/unk_80208D18.h"
#include <new>

class gmMachine;
class gmThread;

// Beats Me: The beat match's mode part (unk_80209CBC.cpp): it runs a round, plays the song, loads
// its tracks and answers the BM_ script functions. The names are made up.

// A player's beat match: the player object's mode part (unk_8020DAE8.h)
class Struct_8020DAE8;

// A table by name, its buckets' chains in name order
template <class V>
class Struct_8020D7B0 {
public:
    struct Node {

        /* 0x00 */ Struct_8009A2A8 unk0;
        /* 0x04 */ V unk4;
        /* 0x08 */ Node* unk8;
    };

    Struct_8020D7B0(int size);
    ~Struct_8020D7B0();

    V* fn_8020D878(const Struct_8009A2A8& key);
    bool fn_8020D930(const Struct_8009A2A8& key, const V& value);
    void fn_8020DA34();

    /* 0x00 */ Node** unk0;
    /* 0x04 */ int unk4;
    /* 0x08 */ int unk8;
};

// 0x8020D7B0
template <class V>
Struct_8020D7B0<V>::Struct_8020D7B0(int size) {
    unk8 = size;
    unk0 = new Node*[size];
    int i = unk8;
    while (i-- != 0) {
        unk0[i] = 0;
    }
    unk4 = 0;
}

// 0x8020D820
template <class V>
Struct_8020D7B0<V>::~Struct_8020D7B0() {
    fn_8020DA34();
    delete[] unk0;
}

// 0x8020D878
template <class V>
V* Struct_8020D7B0<V>::fn_8020D878(const Struct_8009A2A8& key) {
    // NON-MATCHING: first draft
    unsigned int h = fn_hash(key.unk0);
    for (Node** p = &unk0[h & (unk8 - 1)]; *p != 0; p = &(*p)->unk8) {
        int c = strcmp((*p)->unk0.unk0, key.unk0);
        if (c == 0) {
            return &(*p)->unk4;
        }
        if (c > 0) {
            return 0;
        }
    }
    return 0;
}

// 0x8020D930
template <class V>
bool Struct_8020D7B0<V>::fn_8020D930(const Struct_8009A2A8& key, const V& value) {
    // NON-MATCHING: first draft
    unsigned int h = fn_hash(key.unk0);
    Node** p;
    for (p = &unk0[h & (unk8 - 1)]; *p != 0; p = &(*p)->unk8) {
        int c = strcmp(key.unk0, (*p)->unk0.unk0);
        if (c == 0) {
            return false;
        }
        if (c < 0) {
            break;
        }
    }
    Node* n = new (fn_800959F4(sizeof(Node), 0)) Node;
    n->unk0 = key;
    n->unk4 = value;
    n->unk8 = *p;
    *p = n;
    unk4++;
    return true;
}

// 0x8020DA34
template <class V>
void Struct_8020D7B0<V>::fn_8020DA34() {
    for (int i = unk8; i-- != 0;) {
        Node* n = unk0[i];
        while (n != 0) {
            Node* next = n->unk8;
            n->~Node();
            fn_80095A24(n);
            n = next;
        }
        unk0[i] = 0;
    }
    unk4 = 0;
}

// A table of sixteen buckets: a track's index by its name
struct Struct_8020D6B0 : public Struct_8020D7B0<int> {
    // 0x8020D6B0
    Struct_8020D6B0() : Struct_8020D7B0<int>(16) {}
};

// A growable array that constructs and destroys its entries
template <class T>
struct Struct_8020CB64 {
    // The capacity a first grow starts from
    static unsigned int lbl_804E5EC4;

    // 0x8020CB64
    Struct_8020CB64() : unk0(0), unk4(0), unk8(0), unkC(0) {}
    // 0x8020CB14
    ~Struct_8020CB64() { fn_8020CB7C(); }

    void fn_8020CB7C();
    void fn_8020CC14(unsigned int n);
    void fn_8020CD1C(unsigned int n);
    // Adds an entry at the end
    void fn_add(const T& v) {
        if (unk4 >= unk8) {
            fn_8020CC14(unk4 + 1);
        }
        new (&unk0[unk4]) T(v);
        unk4++;
    }

    /* 0x00 */ T* unk0;
    /* 0x04 */ unsigned int unk4;
    /* 0x08 */ unsigned int unk8;
    /* 0x0C */ unsigned int unkC;
};

template <class T>
unsigned int Struct_8020CB64<T>::lbl_804E5EC4 = 2;

// 0x8020CB7C
// Destroys and frees the entries
template <class T>
void Struct_8020CB64<T>::fn_8020CB7C() {
    if (unk0 != 0) {
        for (unsigned int i = 0; i < unk4; i++) {
            unk0[i].~T();
        }
        operator delete[](unk0);
        unk0 = 0;
    }
    unk8 = 0;
    unk4 = 0;
}

// 0x8020CC14
// Grows the capacity to at least n (by unkC at a time, else to a power of two)
template <class T>
void Struct_8020CB64<T>::fn_8020CC14(unsigned int n) {
    if (unk8 < n) {
        unsigned int cap;
        if (unkC != 0) {
            cap = unkC * (n / unkC + 1);
        } else {
            unsigned int v = n + 1;
            if (lbl_804E5EC4 > v) {
                v = lbl_804E5EC4;
            }
            v--;
            v |= v >> 16;
            v |= v >> 8;
            v |= v >> 4;
            v |= v >> 2;
            v |= v >> 1;
            cap = v + 1;
        }
        T* p = (T*)operator new[](cap * sizeof(T));
        if (unk0 != 0) {
            for (unsigned int i = 0; i < unk4; i++) {
                new (&p[i]) T(unk0[i]);
            }
            operator delete[](unk0);
        }
        unk0 = p;
        unk8 = cap;
    }
}

// 0x8020CD1C
template <class T>
void Struct_8020CB64<T>::fn_8020CD1C(unsigned int n) {
    if (n < unk4) {
        for (unsigned int i = n; i < unk4; i++) {
            unk0[i].~T();
        }
    } else if (n > unk4) {
        if (n > unk8) {
            fn_8020CC14(n);
        }
        for (unsigned int i = unk4; i < n; i++) {
            new (&unk0[i]) T;
        }
    }
    unk4 = n;
}

// A section of a song, with the tracks of each difficulty
struct Struct_80209CBC_Section {
    // Inline; only used by the beat match
    Struct_80209CBC_Section() : unk0(0.0f), unk4(0.0f), unk8(0.0f) {}

    /* 0x000 */ float unk0;  // when it starts
    /* 0x004 */ float unk4;  // when it ends
    /* 0x008 */ float unk8;  // how long a beat is
    /* 0x00C */ Struct_8020D6B0 unkC[9];
    /* 0x078 */ Struct_8020CB64<Struct_80209014*> unk78[9];
    /* 0x108 */ Struct_80209CBC_Section* unk108;
    /* 0x10C */ Struct_80209CBC_Section* unk10C;
};

// A song's sections (the first and the last)
struct Struct_80209CBC_SectionList {
    // Inline; only used by the beat match
    Struct_80209CBC_SectionList() { unk0 = unk4 = 0; }
    // Inline, in the beat match's destructor
    ~Struct_80209CBC_SectionList() { fn_clear(); }
    // Inline; frees them all
    void fn_clear() {
        Struct_80209CBC_Section* s = unk0;
        while (s != 0) {
            Struct_80209CBC_Section* next = s->unk10C;
            s->~Struct_80209CBC_Section();
            fn_80095A24(s);
            s = next;
        }
        unk4 = 0;
        unk0 = 0;
    }
    // Inline; adds s at the end
    void fn_pushBack(Struct_80209CBC_Section* s) {
        if (unk4 == 0) {
            unk4 = s;
            unk0 = s;
            s->unk10C = 0;
            s->unk108 = 0;
        } else {
            unk4->unk10C = s;
            s->unk108 = unk4;
            s->unk10C = 0;
            unk4 = s;
        }
    }

    /* 0x00 */ Struct_80209CBC_Section* unk0;
    /* 0x04 */ Struct_80209CBC_Section* unk4;
};

// What the beat match object is made from
struct Struct_80209CBC_Data : public Struct_80027AC4 {
    /* 0x78 */ float unk78;
    /* 0x7C */ float unk7C;
    // The names of the files with each player's (and difficulty's) tracks
    /* 0x80 */ const char* unk80[9];
};

// The beat match: the mode part of the object it runs on
class Struct_80209CBC : public Struct_8002CE84 {
public:
    Struct_80209CBC();
    virtual ~Struct_80209CBC();
    // Steps it on by dt
    virtual void fn_vt2C(float dt);
    virtual bool fn_vt14();
    // Releases it
    virtual void fn_vt0C();
    // Does nothing
    virtual void fn_vt18();

    // Stops the round
    void fn_80209FFC();
    // Sets what it's doing
    void fn_8020A268(int state, bool force);
    // Starts a phrase
    void fn_8020A46C();
    // What it does while the partner plays, points and the players play
    void fn_8020A730(float dt);
    void fn_8020A8C4(float dt);
    void fn_8020AC80(float dt);
    // Keeps the music's time
    void fn_8020AD7C();
    // Whether all the players are done
    bool fn_8020AE2C() const;
    // The time in the song
    float fn_8020AEF8();
    void fn_8020AF08(float dt);
    // Fills the combinations left with 0 to n - 1
    void fn_8020AF14(unsigned int n);
    // Loads the tracks in the file into the level's difficulty
    void fn_8020AF9C(const char* name, int level);
    // Adds an event to its section's track
    void fn_8020B320(Struct_80209CBC_Section* s, const char* data, float time, unsigned int* max,
                     int level);
    // The difficulty for the players in the given round
    static int fn_8020B528(const Struct_80009A94<Struct_80026CAC>& players, int round);
    void fn_8020B664();
    void fn_8020B740();
    // Ends a phrase (true when the round's over)
    bool fn_8020B790();
    // Starts the next phrase if it's time
    void fn_8020B804();
    // Ends a round
    void fn_8020B980();
    // How many phrases the round has (and, in first, which players it starts with)
    int fn_8020B9E8(int* first);
    // Picks the players who play the phrase
    bool fn_8020BA64(Struct_80009A94<Struct_80026CAC>* out);
    // Stops the music
    void fn_8020BF48();
    // The partner's beat match
    Struct_8020DAE8* fn_8020BFA8();
    int fn_8020C0CC();
    // Seconds per beat's inverse
    float fn_8020C0E0();

    // Whether the next phrase is due at time t, and when it starts
    bool fn_isDue(float t, float* out);
    // Has s call f with data
    static void fn_setCallback(Struct_800477D4* s, void (*f)(Struct_800477D4*, void*, int),
                               void* data) {
        s->unk54 = f;
        s->unk58 = data;
    }
    // How long four bars of the phrase's track are
    float fn_length() { return 4.0f * (unk78 * unk30->unk38); }
    // Stops the music's voice
    void fn_stopSound() {
        if (unk9C != 0) {
            fn_setCallback(unk9C, 0, 0);
            unk9C->fn_80047AB4(0.0f, false);
            unk9C = 0;
        }
    }
    // Starts the music's clock over
    void fn_resetClock() {
        unkB8 = 0.0f;
        unkA8 = -1;
        unkB0 = 0;
    }

    /* 0x28 */ int unk28;  // the round
    /* 0x2C */ int unk2C;  // the phrase
    /* 0x30 */ Struct_80209014* unk30;  // the phrase's track
    /* 0x34 */ Struct_80009A94<Struct_80026CAC> unk34;  // who plays the phrase
    /* 0x44 */ int unk44;
    /* 0x48 */ Struct_80009A94<unsigned long> unk48;  // the combinations of players left
    /* 0x58 */ bool unk58;
    /* 0x5C */ int unk5C;  // what it's doing
    /* 0x60 */ float unk60;  // how long it's been doing it
    /* 0x64 */ float unk64;
    /* 0x68 */ float unk68;  // the music's time
    /* 0x6C */ int unk6C;
    /* 0x70 */ float unk70;
    /* 0x74 */ float unk74;  // when the phrase started
    /* 0x78 */ float unk78;  // beats per bar
    /* 0x7C */ int unk7C;
    /* 0x80 */ bool unk80;
    /* 0x81 */ bool unk81;
    /* 0x82 */ bool unk82;  // whether it's begun
    /* 0x83 */ bool unk83;  // whether it's paused
    /* 0x84 */ bool unk84;  // the music is ready
    /* 0x88 */ float unk88;  // the track's beat in seconds
    /* 0x8C */ Struct_8006C9A0 unk8C;
    /* 0x9C */ Struct_800477D4* unk9C;  // the music
    /* 0xA0 */ bool unkA0;
    /* 0xA8 */ unsigned long long unkA8;  // when the music started
    /* 0xB0 */ unsigned long long unkB0;  // how long it's played before a pause
    /* 0xB8 */ float unkB8;  // the music's time in seconds
    /* 0xBC */ Struct_80026CAC unkBC;  // the partner
    /* 0xC0 */ unsigned long long unkC0;  // the timer's ticks per second
    /* 0xC8 */ float unkC8;
    /* 0xCC */ float unkCC;  // the song's delay
    /* 0xD0 */ Struct_8009A2A8 unkD0;  // the music's name
    /* 0xD4 */ float unkD4;  // beats per second
    /* 0xD8 */ Struct_80209CBC_SectionList unkD8;
};

// Makes a beat match for o
Struct_80209CBC* fn_8020A0B8(Struct_80021F3C* o, Struct_80022270* data);
// The music's callback
void fn_8020C020(Struct_800477D4* s, void* data, int msg);
// The script bindings
int fn_8020C0E8(gmThread* a_thread);
int fn_8020C2CC(gmThread* a_thread);
int fn_8020C4DC(gmThread* a_thread);
int fn_8020C5C0(gmThread* a_thread);
int fn_8020C6B4(gmThread* a_thread);
int fn_8020C794(gmThread* a_thread);
int fn_8020C994(gmThread* a_thread);
void fn_8020CA90(gmMachine* a_machine);

#endif
