#ifndef GAME_UNK_8012773C_H
#define GAME_UNK_8012773C_H

#include "game/players/unk_800B608C.h"

// Surface Tension: The player object (unk_8012773C.cpp): the object of type 0x2E, whose part is in
// unk_8012F5DC.cpp. Placeholder names throughout.

// The object of type 0x2E: a player's object in the bubble game, whose mode part is the player's
// behaviour (made by fn_8012F660 of unk_8012F5DC.cpp). The manager's part (unk_80127890.cpp)
// belongs to the object of type 0x2F (unk_80138BB8.cpp)
class Struct_8012773C : public Struct_800B73C8 {
public:
    Struct_8012773C(const Struct_80026CAC& h);
    virtual ~Struct_8012773C();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual bool fn_vt34();
    virtual void fn_vt0C();
    // 0x80127878
    // Its type
    virtual unsigned int fn_vt44() { return 0x2E; }
};

#endif
