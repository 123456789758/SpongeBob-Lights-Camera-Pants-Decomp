#ifndef GAME_UNK_80244088_H
#define GAME_UNK_80244088_H

#include "engine/objects/unk_80021BB0.h"
#include "engine/util/unk_8009A140.h"
#include "game/players/unk_800BE874.h"

// Mother of Pearl: The player's mode part (unk_80244088.cpp), which moves the player along a trench
// at a corner of the arena and smacks the pearls back, with the point and movement types it uses
// and its scripts' functions. The names are made up.

class Struct_80243F34;
class gmMachine;
class gmThread;

// A point in the arena's plane
struct Struct_802466C0_Vec2 {
    Struct_802466C0_Vec2() {}
    Struct_802466C0_Vec2(float s) { x = y = s; }
    Struct_802466C0_Vec2(float x, float y) : x(x), y(y) {}
    Struct_802466C0_Vec2& operator=(const Struct_802466C0_Vec2& v) {
        x = v.x;
        y = v.y;
        return *this;
    }
    Struct_802466C0_Vec2 operator+(const Struct_802466C0_Vec2& v) const {
        return Struct_802466C0_Vec2(x + v.x, y + v.y);
    }
    Struct_802466C0_Vec2 operator-(const Struct_802466C0_Vec2& v) const {
        return Struct_802466C0_Vec2(x - v.x, y - v.y);
    }
    Struct_802466C0_Vec2 operator*(float s) const { return Struct_802466C0_Vec2(x * s, y * s); }
    float fn_lengthSq() const { return x * x + y * y; }
    float fn_length() const { return sqrtf(fn_lengthSq()); }
    void fn_normalize() {
        float len = fn_length();
        if (len == 0.0f) {
            y = 0.0f;
            x = 0.0f;
        } else {
            float inv = 1.0f / len;
            x *= inv;
            y *= inv;
        }
    }
    /* 0x00 */ float x;
    /* 0x04 */ float y;
};

// Where a line from "from" along dir meets the circle of radius r about origin, bounced back
// across it
void fn_802466C0(float r, const Struct_802466C0_Vec2* origin, Struct_802466C0_Vec2* dir,
                 const Struct_802466C0_Vec2* from, Struct_802466C0_Vec2* out, float* dist);

// Which player a point is at: the player's handle, and whether one is there
struct Struct_80245A44_Result {
    Struct_80245A44_Result() : unk4(false) {}

    /* 0x00 */ Struct_80026CAC unk0;
    /* 0x04 */ bool unk4;
};

class Struct_800331EC;

// What the player's part is made from: the speed, height and trench length follow the base's data
struct Struct_802443C0_Data : public Struct_800BEBE8_Data {
    /* 0xC4 */ float unkC4;
    /* 0xC8 */ float unkC8;
    /* 0xCC */ float unkCC;
};

// The player's part
class Struct_80244088 : public Struct_800BE874 {
public:
    Struct_80244088();
    virtual ~Struct_80244088();
    virtual void fn_vt2C(float dt);
    virtual bool fn_vt14();
    virtual void fn_vt0C();
    // 0x802487B8
    // The Clamu player's animations
    virtual Struct_8001C9D4* fn_vt54(int* count) {
        *count = 4;
        return unk418;
    }
    // 0x802487C8
    // Whether the pad steers it
    virtual bool fn_vt48() {
        return unk4D8 == 0 && unk148 >= 0 && !fn_vt44();
    }
    virtual void fn_vt58();
    virtual void fn_vt5C(Struct_8001C9D4* s, const char* event);

    // Works out the trench's bounds from where the player is
    void fn_80244198();
    // Aims the player's place at the middle of the arena (the result isn't used)
    void fn_8024458C();
    void fn_80244710();
    // Switches the movement between walking (0) and standing (1)
    void fn_80244724(int state);
    // Steps the player on: from its pad, or by itself
    void fn_80244A84(float dt);
    // Keeps p inside the trench
    const Struct_80007C74* fn_80245810(Struct_80007C74* p);
    // Whether p is in the trench
    bool fn_80245938(const Struct_80007C74* p);
    // Whether p is close enough to the player
    Struct_80245A44_Result fn_80245A44(const Struct_80007C74* p);
    // Moves the player towards where the pearls are heading
    void fn_80245B60(float dt);
    // Hits back the pearls close to the player
    void fn_80246B34();
    // The direction a pearl at p is hit
    Struct_80007C74 fn_8024737C(Struct_80007C74* p);
    // Reacts to the player being hit by a pearl
    void fn_80247480(Struct_80021F3C* other);
    // The pad steering it (-1 if none)
    int fn_80247504();
    // Sets the reach of the player
    void fn_8024750C(float reach);
    void fn_80247530(float dt);
    // Plays the step animation for a move
    void fn_80247550(Struct_80007C74* from, Struct_80007C74* to);
    // Plays the idle animation
    void fn_8024790C();
    // Calls the object's script function
    void fn_80248364(const Struct_8009A2A8& name, Struct_80021F3C* other);

    /* 0x39C */ float unk39C;
    /* 0x3A0 */ float unk3A0;
    /* 0x3A4 */ float unk3A4;
    /* 0x3A8 */ float unk3A8;
    /* 0x3AC */ float unk3AC;
    /* 0x3B0 */ float unk3B0;
    /* 0x3B4 */ float unk3B4;
    // The trench's outer and inner corners
    /* 0x3B8 */ Struct_802466C0_Vec2 unk3B8;
    /* 0x3C0 */ Struct_802466C0_Vec2 unk3C0;
    /* 0x3C8 */ bool unk3C8;
    /* 0x3C9 */ bool unk3C9;
    /* 0x3CC */ float unk3CC;
    /* 0x3D0 */ float unk3D0;
    /* 0x3D4 */ float unk3D4;
    /* 0x3D8 */ float unk3D8;
    /* 0x3DC */ Struct_80007C74 unk3DC;
    /* 0x3E8 */ float unk3E8;
    /* 0x3EC */ float unk3EC;
    /* 0x3F0 */ float unk3F0;
    /* 0x3F4 */ float unk3F4;
    /* 0x3F8 */ float unk3F8;
    /* 0x3FC */ Struct_80026CAC unk3FC;
    /* 0x400 */ float unk400;
    /* 0x404 */ float unk404;
    /* 0x408 */ float unk408;
    /* 0x40C */ float unk40C;
    /* 0x410 */ bool unk410;
    /* 0x411 */ bool unk411;
    /* 0x414 */ float unk414;
    /* 0x418 */ Struct_8001C9D4 unk418[4];
    /* 0x4D8 */ int unk4D8;
};

// Makes the player's part from its data
Struct_80244088* fn_802443C0(Struct_80243F34* o, Struct_802443C0_Data* data);
// Constructs a part in the given memory
Struct_80244088* fn_80248614(Struct_80244088* p);
// Registers the scripts' functions for the player
void fn_802485E4(gmMachine* a_machine);

int fn_802479A4(gmThread* a_thread);
int fn_80247B50(gmThread* a_thread);
int fn_80247C30(gmThread* a_thread);
int fn_80247CD4(gmThread* a_thread);
int fn_80247DE4(gmThread* a_thread);
int fn_80247EC4(gmThread* a_thread);
int fn_80247F68(gmThread* a_thread);
int fn_80248088(gmThread* a_thread);
int fn_80248170(gmThread* a_thread);
int fn_80248284(gmThread* a_thread);

#endif
