#ifndef GAME_UNK_8013B844_H
#define GAME_UNK_8013B844_H

#include "game/players/unk_800BE874.h"
#include "game/minigames/bonus/tetheredandweathered/unk_801257B8.h"
#include "game/minigames/downtown/flinginandswingin/unk_80138D50.h"
#include "game/minigames/downtown/flinginandswingin/unk_8013A2E0.h"

// Flingin' & Swingin': The behaviour of the players (unk_8013B844.cpp): each player hangs from
// anchors on a line it shares with the other player, swings and slings itself from anchor to
// anchor, falls, and respawns. Placeholder names throughout.

class gmMachine;
class gmThread;
class Struct_8013A62C;
class Struct_80143C28;
class Struct_800477D4;
struct Struct_8009D394;

// What a toon effect does when it ends
// unk_80047788.cpp (static there, so no header declares it)
void fn_80047788(Struct_800477D4* s, void* data, int x);

// What the players' objects are made from (only what's read here): the names of the line and the
// connection, the number of the player, the names of its effects and its colour
class Struct_8013B6E4_Object : public Struct_80021F3C {
public:
    /* 0x70 */ char unk70[0x10];
    /* 0x80 */ const char* unk80;
    /* 0x84 */ const char* unk84;
    /* 0x88 */ int unk88;
    /* 0x8C */ const char* unk8C;
    /* 0x90 */ float unk90;
    /* 0x94 */ float unk94;
    /* 0x98 */ float unk98;
    /* 0x9C */ const char* unk9C;
    /* 0xA0 */ int unkA0;
    /* 0xA4 */ int unkA4;
    /* 0xA8 */ float unkA8;
    /* 0xAC */ float unkAC;
    /* 0xB0 */ const char* unkB0;
    /* 0xB4 */ const char* unkB4;
    /* 0xB8 */ const char* unkB8;
};

// A wait: how long it's been, what it started with, and how long it takes
struct Struct_8013B844_Wait {
    Struct_8013B844_Wait() {
        unk0 = 0.0f;
        unk4 = 0.0f;
        unk8 = 0.0f;
    }
    // Starts it, to take limit
    void fn_start(float limit) {
        unk0 = 0.0f;
        unk8 = limit;
    }
    // Whether it's over
    bool fn_done() const {
        if (unk4 + unk0 >= unk8) {
            return true;
        }
        return false;
    }

    /* 0x00 */ float unk0;
    /* 0x04 */ float unk4;
    /* 0x08 */ float unk8;
};

// A player's behaviour part: it hangs from the anchors, swings, slings and falls (a state machine
// runs it)
class Struct_8013B844 : public Struct_800BE874, public Struct_80125D00 {
public:
    Struct_8013B844();
    virtual ~Struct_8013B844();
    // Steps it on by dt
    virtual void fn_vt2C(float dt);
    // Switches it on, and releases it
    virtual bool fn_vt14();
    virtual void fn_vt0C();
    virtual void fn_vt18();
    // 0x80143C18
    // Its animations (and how many)
    virtual Struct_8001C9D4* fn_vt54(int* count) {
        *count = 9;
        return unk3B8;
    }
    // Names the animations
    virtual void fn_vt58();
    // Goes to the state with that name, and tells the script
    virtual void fn_vt0C(const Struct_8009A2A8& name, bool b, float delay);

    // The object it's a part of
    Struct_8013B6E4_Object* fn_object() const {
        return static_cast<Struct_8013B6E4_Object*>(Struct_80023F8C::unk4);
    }
    // The part of the object a handle is for (0 if the object's gone)
    static Struct_8002CE84* fn_partOf(const Struct_80026CAC& h) {
        Struct_80021F3C* o = fn_objectOf(h);
        if (o != 0) {
            return o->unk34;
        }
        return 0;
    }
    // The object a handle is for (0 if it's gone)
    static Struct_80021F3C* fn_objectOf(const Struct_80026CAC& h) {
        Struct_80026ADC& slot = lbl_803ABC94.unk0[h.unk0s.unk2];
        if (slot.unk4 == h.unk0s.unk0) {
            return slot.unk0;
        }
        return 0;
    }
    // Whether a handle is for an object that's still there
    static bool fn_isSet(const Struct_80026CAC& h) { return h.unk0 != 0 && fn_objectOf(h) != 0; }
    // The list of the anchors, and the connection's object
    Struct_80138D74* fn_line() const { return static_cast<Struct_80138D74*>(fn_objectOf(unk570)); }
    Struct_8013A2E0* fn_lineObject() const {
        return static_cast<Struct_8013A2E0*>(fn_objectOf(unk574));
    }
    // The connection's part
    Struct_80143C28* fn_connection() const;
    // Where it is, and where its hand is (above that)
    Struct_80007C74 fn_place() const;
    Struct_80007C74 fn_hand() const;
    Struct_80007C74 fn_handNow() const;
    // Whether the anchor a handle is for is in reach of its hand, and the nearest one that is
    bool fn_inReach(const Struct_80026CAC& h) const;
    Struct_80026CAC fn_nearest() const;
    // Whether the pair should think about the next anchor, and whether the line points at the one
    // it's going to
    bool fn_thinks();
    bool fn_linedUp();
    // Plays the animations of a grab that found nothing, and of getting over it
    void fn_missed(Struct_80021F3C* o);
    void fn_recover(Struct_80021F3C* o);
    // Takes hold of the anchor it was going to, and lets go of the one it has
    void fn_take();
    void fn_letGo();
    // Makes it go to the anchor
    void fn_goTo(Struct_80026CAC anchor) { unk5B4 = anchor; }
    // The connection part, and the other player's
    Struct_80143C28* fn_8013CD90();
    Struct_8013B844* fn_other();
    // The object for an anchor (0 previous, 1 current, 2 next), and its part
    Struct_80021F3C* fn_8013CDDC(int i);
    Struct_8013A62C* fn_8013CEA4(int i);
    // Whether it's holding an anchor
    bool fn_8013CF78();
    // Whether it's holding on to an anchor, whether it's hanging, and sets whether it can't act
    bool fn_8013E88C();
    bool fn_8013D0B8();
    void fn_8013D0B0(bool b);

    // Calls the script's function (On...) of its object, with up to two objects
    void fn_8013CAAC(const Struct_8009A2A8& name, Struct_80021F3C* a, Struct_80021F3C* b,
                     bool delay);
    // Puts the line's end where the player is
    void fn_8013CF8C(const Struct_80007C74& p);
    // Takes the anchor and lets the other player hold it
    void fn_8013CFFC();
    // Makes the objects its effects are, and keeps them where they should be
    void fn_8013D0C0();
    void fn_8013D164();
    void fn_8013D620();
    void fn_8013D684();
    void fn_8013DD5C();
    void fn_8013DDC0();
    // Finds the anchor to go to
    Struct_80026CAC fn_8013DFC8();
    Struct_80026CAC fn_8013E61C();
    void fn_8013E894();
    // Keeps a hold on the next anchor
    void fn_8013E8F8(const Struct_8009D394& aim, float dt);
    bool fn_8013F0C8(float dt);

    // The states
    void fn_8013F820();
    void fn_8013F824(float dt);
    void fn_8013F828();
    void fn_8013F82C(float dt);
    void fn_8013F874();
    void fn_8013F884(float dt);
    void fn_8013FD2C();
    void fn_8013FD94(float dt);
    void fn_8014003C();
    void fn_8014017C(float dt);
    void fn_80140318();
    void fn_801407AC();
    void fn_80140968(float dt);
    void fn_801411C4();
    void fn_80141284();
    void fn_80141290(float dt);
    void fn_80142A9C();
    void fn_80142B38();
    void fn_80142BD8(float dt);
    void fn_801439B4();
    void fn_80143A48();
    void fn_80143AE8(float dt);

    /* 0x3B8 */ Struct_8001C9D4 unk3B8[9];
    /* 0x568 */ Struct_8009A2A8 unk568;
    /* 0x56C */ int unk56C;
    // The line, the connection, and the anchors it had, has and goes to
    /* 0x570 */ Struct_80026CAC unk570;
    /* 0x574 */ Struct_80026CAC unk574;
    /* 0x578 */ Struct_80026CAC unk578;
    /* 0x57C */ Struct_80026CAC unk57C;
    /* 0x580 */ Struct_80026CAC unk580;
    // The effects: its glow, the line's two ends and its spark
    /* 0x584 */ Struct_80026CAC unk584;
    /* 0x588 */ Struct_80026CAC unk588;
    /* 0x58C */ Struct_80026CAC unk58C;
    /* 0x590 */ Struct_80026CAC unk590;
    // How long since it let go
    /* 0x594 */ Struct_8013B844_Wait unk594;
    /* 0x5A0 */ float unk5A0;
    /* 0x5A4 */ float unk5A4;
    /* 0x5A8 */ float unk5A8;
    /* 0x5AC */ int unk5AC;
    /* 0x5B0 */ bool unk5B0;
    /* 0x5B4 */ Struct_80026CAC unk5B4;
    /* 0x5B8 */ Struct_80026CAC unk5B8;
    /* 0x5BC */ Struct_80026CAC unk5BC;
    /* 0x5C0 */ bool unk5C0;
    /* 0x5C4 */ float unk5C4;
    /* 0x5C8 */ Struct_80026CAC unk5C8;
    /* 0x5CC */ Struct_80026CAC unk5CC;
    /* 0x5D0 */ float unk5D0;
    /* 0x5D4 */ bool unk5D4;
    /* 0x5D8 */ Struct_80007C74 unk5D8;
    /* 0x5E4 */ float unk5E4;
    /* 0x5E8 */ int unk5E8;
    // How long it's thought about the next anchor
    /* 0x5EC */ Struct_8013B844_Wait unk5EC;
    /* 0x5F8 */ bool unk5F8;
    // How long it's held on to come back
    /* 0x5FC */ Struct_8013B844_Wait unk5FC;
    /* 0x608 */ bool unk608;
    /* 0x609 */ bool unk609;
    /* 0x60A */ bool unk60A;
    /* 0x60C */ Struct_800477D4* unk60C;
    /* 0x610 */ bool unk610;
    /* 0x611 */ bool unk611;
    /* 0x612 */ bool unk612;
};

// Makes the player's part for o from data
Struct_8002CE84* fn_8013C56C(Struct_80021F3C* o, Struct_800BEBE8_Data* data);

// The scripts' function that turns the players' input off and on, and registering it
int fn_80143B30(gmThread* a_thread);
void fn_80143BBC(gmMachine* a_machine);

#endif
