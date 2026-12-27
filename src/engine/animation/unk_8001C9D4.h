#ifndef ENGINE_UNK_8001C9D4_H
#define ENGINE_UNK_8001C9D4_H

#include "engine/animation/unk_8001BE4C.h"
#include "engine/files/unk_80063AFC.h"
#include "engine/util/unk_8009A140.h"
#include "engine/files/unk_80097604.h"

// The animation controller (unk_8001C9D4.cpp) and the parts of other engine classes it uses.
// Placeholder names throughout.

class gmUserObject;
class Struct_8001DA18;
class gmMachine;
class gmThread;

// An animation the controller plays: the animation (unk0), the blend playing it (unk4) and the one
// fading out (unk8), its weight now (unkC, -1 for none) and before (unk10), and its name
struct Struct_8001C9D4 {
    Struct_8001C9D4();
    ~Struct_8001C9D4();
    // How far through the animation it is (0 if it isn't playing)
    float fn_phase() const { return unk4 != 0 ? unk4->fn_phase() : 0.0f; }
    // Sets how much of it is mixed in
    void fn_setWeight(float weight) { unkC = weight; }
    // Sets how fast it plays (if it does)
    void fn_setSpeed(float speed) {
        if (unk4 != 0) {
            unk4->unk2C = speed;
        }
    }
    // The blend it's playing (0 if none)
    Struct_8001E37C* fn_blend() const { return unk4; }
    // Brings back the blend fading out (if it isn't playing one)
    void fn_revive() {
        if (unk4 == 0 && unk8 != 0) {
            unk4 = unk8;
            unk8 = 0;
            unk4->unk28 = 0.0f;
        }
    }

    /* 0x00 */ Struct_8001BDBC* unk0;
    /* 0x04 */ Struct_8001E37C* unk4;
    /* 0x08 */ Struct_8001E37C* unk8;
    /* 0x0C */ float unkC;
    /* 0x10 */ float unk10;
    /* 0x14 */ unsigned int unk14;
    /* 0x18 */ float unk18;
    /* 0x1C */ float unk1C;
    /* 0x20 */ float unk20;
    /* 0x24 */ Struct_8001C9D4* unk24;
    /* 0x28 */ Struct_8009A2A8 unk28;
    /* 0x2C */ int unk2C;
};

// The animation the scripts are playing, with the controller's script handle
struct Struct_8001CAB8_Custom {
    Struct_8001CAB8_Custom() { unk0 = 0; }

    /* 0x00 */ Struct_8001C9D4* unk0;
    /* 0x04 */ Struct_8006C9A0 unk4;
    /* 0x14 */ int unk14[15];
};

// What the controller's owner points at (only the parts used)
struct Struct_8001D32C_Res {
    /* 0x00 */ int unk0;
    /* 0x04 */ int unk4;
    /* 0x08 */ int unk8;
    /* 0x0C */ int unkC;
    /* 0x10 */ int unk10;
    /* 0x14 */ void* unk14;
};

struct Struct_8001D32C_Model {
    /* 0x00 */ int unk0[20];
    /* 0x50 */ Struct_8001D32C_Res* unk50;
};

struct Struct_8001D32C {
    /* 0x00 */ int unk0;
    /* 0x04 */ int unk4;
    /* 0x08 */ int unk8;
    /* 0x0C */ Struct_8001D32C_Model* unkC;
};

// A game object the controller plays animations on (only the parts used): its virtual functions
// come after 0x18 bytes of data
class Struct_8001CAB8;
class Struct_8001DA18;

void* fn_8005D11C(void* x, const char* name);

// The animation sets: a name's animations (with their resources and the axes they move along) and
// the ones it blends out
struct Struct_80097834_Blend {
    /* 0x00 */ const char* unk0;
    /* 0x04 */ int unk4;
};

struct Struct_80097834_Anim {
    /* 0x00 */ const char* unk0;
    /* 0x04 */ const char* unk4;
    /* 0x08 */ const char* unk8;
};

struct Struct_80097834 {
    /* 0x00 */ int unk0;
    /* 0x04 */ void* unk4;
};

// Plays named animations on a game object, cross-fading between them; the scripts can play one of
// their own over them
class Struct_8001CAB8 : public Struct_8006440C {
public:
    Struct_8001CAB8();
    virtual ~Struct_8001CAB8();
    // Puts in the animation set's own animations (they've loaded)
    virtual void fn_vt0C();
    void fn_8001CC78(float a, float b);
    void fn_8001CC84();
    void fn_8001CCD4(Struct_8001C9D4* s);
    void fn_8001CD68(Struct_8001C9D4* s);
    void fn_8001CE00(Struct_8001DA18* e);
    void fn_8001CE54();
    bool fn_8001CF74(float t, Struct_8001C9D4* a, Struct_8001C9D4* b);
    void fn_8001D09C(float t);
    void fn_8001D14C(float t, Struct_8001C9D4* s);
    void fn_8001D1B0(Struct_8001E37C* a);
    void fn_8001D288(Struct_8001E37C* a, const char* event);
    void fn_8001D32C(const char* name);
    void fn_8001D404();
    bool fn_8001D6A8();
    void fn_8001D71C(float speed);
    void fn_8001D77C(bool reset);
    // The set's i-th animation
    Struct_8001C9D4* fn_get(unsigned int i) { return unk2C.unk0[i]; }
    void fn_makeCustom(Struct_8006784C* r);
    void fn_8001D81C(Struct_8001C9D4* s, Struct_8001DA18* e);
    // Moves the set's attachments on while they're loading
    void fn_update() {
        if (unkCC && !unkCD) {
            unk90.fn_80064AA8();
        }
    }

    /* 0x14 */ float unk14;
    /* 0x18 */ float unk18;
    /* 0x1C */ void (*unk1C)(void* data);
    /* 0x20 */ void (*unk20)(void* data, Struct_8001C9D4* s, const char* event);
    /* 0x24 */ Struct_8001D32C* unk24;
    /* 0x28 */ Struct_8001DA18* unk28;
    /* 0x2C */ Struct_80009A94<Struct_8001C9D4*> unk2C;
    /* 0x3C */ Struct_8001CAB8_Custom unk3C;
    /* 0x8C */ bool unk8C;
    /* 0x90 */ Struct_8006477C unk90;
    /* 0xCC */ bool unkCC;
    /* 0xCD */ bool unkCD;
    /* 0xCE */ bool unkCE;
    /* 0xD0 */ Struct_8009A2A8 unkD0;
    /* 0xD4 */ float unkD4;
};

#endif
