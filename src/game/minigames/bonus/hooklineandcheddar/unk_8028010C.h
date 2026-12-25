#ifndef GAME_UNK_8028010C_H
#define GAME_UNK_8028010C_H

// Hook, Line & Cheddar: The manager part (unk_8028010C.cpp): it keeps the players, the lines and
// the sea mines, and works out who meets what. The names are made up.

#include "game/minigames/bonus/hooklineandcheddar/unk_802765C8.h"
#include "game/minigames/bonus/hooklineandcheddar/unk_802769A0.h"
#include "game/minigames/bonus/hooklineandcheddar/unk_80276FC0.h"
#include "engine/physics/unk_80007BC8.h"
#include "engine/math/unk_8009D3A8.h"

class gmMachine;
class gmThread;

// The manager object's mode part
class Struct_8027FFDC : public Struct_8002CE84 {
public:
    Struct_8027FFDC() : Struct_8002CE84(0, 4, 0) {
        // NON-MATCHING: first draft
        unk5C = lbl_804C0F60;
        unk68 = lbl_804C0F60;
        unk74 = 0.0f;
        unk78 = -1;
        unk58.unk0 = 0;
    }
    virtual ~Struct_8027FFDC();
    // Releases it
    virtual void fn_vt0C();
    virtual bool fn_vt14();
    virtual void fn_vt18();
    // Steps it on by dt
    virtual void fn_vt2C(float dt);

    // The manager object it's a part of
    Struct_802769A0* fn_manager() { return static_cast<Struct_802769A0*>(Struct_80023F8C::unk4); }

    // Calls a function of a script with up to two objects
    void fn_80280488(Struct_8004729C* script, const Struct_8009A2A8& name, Struct_80021F3C* a,
                     Struct_80021F3C* b);
    // The i'th player's part and the i'th line's part
    Struct_802840BC* fn_80280760(int i);
    Struct_80276FC0* fn_802807B4(int i);
    // Keeps the players and the lines
    void fn_80280808(Struct_80021F3C* player);
    // How many players there are
    int fn_802808C8();
    void fn_802808D0(Struct_80021F3C* line);
    void fn_80280990(Struct_80021F3C* line);
    // From a point on the screen to the world at a depth, and back
    Struct_80007C74 fn_80280A4C(float depth, const Struct_80007C74& p);
    Struct_80007C74 fn_80280BA8(const Struct_80007C74& p);
    // p swayed at time t
    Struct_80007C74 fn_80280DBC(float t, const Struct_80007C74& p, const Struct_802765C8_Wobble* w);
    // Keeps a mover's position inside the play area (stopping it where it hits)
    Struct_80007C74 fn_80280E8C(const Struct_80007C74& pos, const Struct_80007C74& offset, bool useSize,
                                Struct_80007C74* velocity, bool noBottom, bool noTop);
    // Whether p is out of the play area (by more than margin)
    bool fn_80280FCC(const Struct_80007C74& p, const Struct_8009D394& margin);
    // Works out the corners of the play area
    void fn_80281040();
    // Two opposite corners of the play area
    Struct_80007C74 fn_802812A4();
    Struct_80007C74 fn_802812C0();
    // A sea mine explodes
    void fn_802812DC(Struct_80021F3C* mine);
    // The sea mines: how many, and where the i'th is
    int fn_80281688();
    Struct_80007C74 fn_80281690(int i);
    // The lanes: how many, and where the i'th is
    int fn_80281714();
    float fn_8028171C(int i);
    // Drops a sea mine into a lane (mode 1), else into a random one
    inline void fn_addMine(Struct_80021F3C* mine, int mode, int lane);
    // The players meet the lines
    void fn_80281770();
    // Brings back the players that fell off the screen
    void fn_80281F50();
    // Keeps two lines coming to safe places
    void fn_802822E8();
    // Sinks the sea mines, and hits the players with them
    void fn_8028265C(float dt);
    // Steers the players
    void fn_80282B98();
    // A random player for part to go for, and a random line
    Struct_80026CAC fn_802833E0(Struct_802840BC* part);
    Struct_80026CAC fn_80283588(Struct_802840BC* part);
    // Makes a new line
    bool fn_802836E0(Struct_80021F3C** object, Struct_80276FC0** part);
    // The line whose cheese is within radius of p
    Struct_80276FC0* fn_802837A4(float radius, const Struct_80007C74& p);

    // The players, the lines and the sea mines
    /* 0x28 */ Struct_80009A94<Struct_80026CAC> unk28;
    /* 0x38 */ Struct_80009A94<Struct_80026CAC> unk38;
    /* 0x48 */ Struct_80009A94<Struct_80026CAC> unk48;
    // The camera
    /* 0x58 */ Struct_80026CAC unk58;
    // The corners of the play area
    /* 0x5C */ Struct_80007C74 unk5C;
    /* 0x68 */ Struct_80007C74 unk68;
    // The last safe place a line was sent to (across the screen), and the last mine's lane
    /* 0x74 */ float unk74;
    /* 0x78 */ int unk78;
};

// Makes the manager's part
Struct_8002CE84* fn_802801C0(Struct_80021F3C* o, Struct_80022270* data);

// The scripts' functions for the manager
int fn_802839C0(gmThread* a_thread);
int fn_80283B44(gmThread* a_thread);
// Registers them
void fn_8028406C(gmMachine* a_machine);

#endif
