#ifndef GAME_UNK_80172180_H
#define GAME_UNK_80172180_H

#include "game/players/unk_800BE874.h"
#include "game/util/unk_80104D88_Matrix.h"

// Order Up: The restaurant customer's behaviour (unk_80172180.cpp and the start of
// unk_80175A30.cpp): the part of the customer object (type 0x50) that walks it along the waypoints
// to a free seat, sits it down, has it wait, order and eat, and walks it out again, telling the
// scripts what it does. Placeholder names throughout.

class gmThread;
class gmMachine;
class Struct_800331EC;
class Struct_80062440;

// The manager's part and a tray of food (unk_80161FC4.h)
class Struct_80161FC4;
class Struct_8016275C;

// What the customer part is made from (the object type's data): how fast it walks, how far it
// reaches and its name, then the manager it belongs to, the names of its three seats' objects, and
// the waypoint it leaves by
struct Struct_80172180_Data : public Struct_80022270 {
    /* 0x60 */ char unk60[0x18];
    /* 0x78 */ float unk78;
    /* 0x7C */ char unk7C[0xA4 - 0x7C];
    /* 0xA4 */ float unkA4;
    /* 0xA8 */ float unkA8;
    /* 0xAC */ char unkAC[0xB8 - 0xAC];
    /* 0xB8 */ const char* unkB8;
    /* 0xBC */ char unkBC[0xC4 - 0xBC];
    /* 0xC4 */ const char* unkC4;
    /* 0xC8 */ const char* unkC8[3];
    /* 0xD4 */ const char* unkD4;
    /* 0xD8 */ int unkD8;
    /* 0xDC */ float unkDC;
};

// A seat: the name of its object and where it is
struct Struct_80172180_Seat {
    // A seat is at the origin until its object is found
    Struct_80172180_Seat(const char* name) {
        unk0 = name;
        unk10.fn_set(0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
        unk10.fn_setFlags(0);
    }

    /* 0x00 */ const char* unk0;
    /* 0x10 */ Struct_80104D88_Matrix unk10;
};

// The customer's behaviour part
class Struct_80172180 : public Struct_800BE874 {
public:
    Struct_80172180();
    virtual ~Struct_80172180();
    // Steps it on by dt
    virtual void fn_vt2C(float dt);
    // Switches it on (and finds its seats)
    virtual bool fn_vt14();
    // Releases it
    virtual void fn_vt0C();
    // Its animations (and how many)
    // 0x80175A20
    virtual Struct_8001C9D4* fn_vt54(int* count) {
        *count = 11;
        return unk3F8;
    }
    // Names the animations
    virtual void fn_vt58();

    // Sets it up from its data
    void fn_80172390(Struct_80172180_Data* data);
    // Changes what it does (0 idle, 1 scripted, 3 and 6 walking in and out, 4 waiting, 5 eating),
    // or only notes it if the scripts have it
    void fn_8017266C(int state, bool force);
    // Plays what it does in each of them
    void fn_80172A2C();
    void fn_80172A74();
    void fn_80172AA0(float dt);
    void fn_80172DB8(float dt);
    void fn_801730FC(float dt);
    void fn_8017396C(float dt);
    // Sends it to a seat (or out of the door)
    void fn_80173C88(bool in);
    // Walks it along the waypoints (true once it gets to the end)
    bool fn_80173D44(float dt);
    // Starts it eating what it's served
    void fn_80174450(Struct_80161FC4* order);
    // Starts it waiting for its food, and for its order to be taken again
    void fn_8017474C();
    void fn_801749B4();
    // Sits it at a free seat (false if there isn't one)
    bool fn_80174C28();
    // Blends the walking animations by how fast it moves
    void fn_80174F30(Struct_800331EC* mover, Struct_8001DA18* anim);
    // The manager it belongs to
    Struct_8016275C* fn_801759BC();

    /* 0x39C */ int unk39C;
    /* 0x3A0 */ Struct_80172180_Seat* unk3A0[3];
    /* 0x3AC */ int unk3AC;
    /* 0x3B0 */ int unk3B0;
    /* 0x3B4 */ int unk3B4;
    /* 0x3B8 */ const char* unk3B8;
    /* 0x3BC */ Struct_80026CAC unk3BC;
    /* 0x3C0 */ int unk3C0;
    /* 0x3C4 */ int unk3C4;
    /* 0x3C8 */ int unk3C8;
    /* 0x3CC */ int unk3CC;
    /* 0x3D0 */ bool unk3D0;
    /* 0x3D4 */ float unk3D4;
    /* 0x3D8 */ float unk3D8;
    /* 0x3DC */ bool unk3DC;
    /* 0x3E0 */ Struct_80161FC4* unk3E0;
    /* 0x3E4 */ int unk3E4;
    /* 0x3E8 */ int unk3E8;
    /* 0x3EC */ const char* unk3EC;
    /* 0x3F0 */ float unk3F0;
    /* 0x3F4 */ float unk3F4;
    /* 0x3F8 */ Struct_8001C9D4 unk3F8[11];
};

// The customer's script functions (the table of them is in unk_80172180.cpp)
int fn_801752DC(gmThread* a_thread);
int fn_801753E0(gmThread* a_thread);
int fn_801754CC(gmThread* a_thread);
int fn_801755DC(gmThread* a_thread);
int fn_80175824(gmThread* a_thread);

// Makes the part for o from its data
Struct_80172180* fn_80172204(Struct_80021F3C* o, Struct_80022270* data);
// Registers the scripts' functions for the customer
void fn_8017598C(gmMachine* a_machine);

#endif
