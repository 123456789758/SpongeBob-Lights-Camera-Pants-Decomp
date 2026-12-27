// The Tide Piper: The jellyfish's thrust part (which plays the object's thrust animation, squashes
// the object as it goes and sets how fast its movement part speeds up) and the scripts' functions
// for it. The file name and the names in it are made up.
#include "game/minigames/jellyfishfields/thetidepiper/unk_800DB18C.h"
#include "game/rendering/unk_800AB6D8.h"
#include "game/minigames/jellyfishfields/thetidepiper/unk_800DC068.h"
#include "engine/objects/parts/unk_80042014.h"
#include "engine/math/unk_80093884.h"
#include "engine/objects/parts/unk_80030B20.h"
#include "game/objects/unk_800DC2D4.h"
#include "engine/objects/parts/unk_80031170.h"
#include "engine/memory/unk_8009597C.h"
#include "game/system/unk_800CB2A0.h"
#include "gmThread.h"
#include <stdlib.h>

// A mode part that reacts to an object being thrust into it, as it's used here: which unit's class
// it is isn't known, and only vt60 is called
class Struct_800DB18C_Mode : public Struct_8002CE84 {
public:
    virtual void fn_vt3C() = 0;
    virtual void fn_vt40() = 0;
    virtual void fn_vt44() = 0;
    virtual void fn_vt48() = 0;
    virtual void fn_vt4C() = 0;
    virtual void fn_vt50() = 0;
    virtual void fn_vt54() = 0;
    virtual void fn_vt58() = 0;
    virtual void fn_vt5C() = 0;
    virtual void fn_vt60(Struct_80021F3C* o) = 0;
};

// RenderWare (only the parts used)
extern "C" {
RwMatrixTag* RwMatrixOptimize(RwMatrixTag* m, const void* tolerance);
}

// 0x800DB18C
// The jellyfish's thrust part: nothing to play, nothing squashed
Struct_800DB18C::Struct_800DB18C() : Struct_8002CE84(0, 4, 0) {
    unk28 = 0;
    unk2C = 0.0f;
    unk30 = "";
    unk34 = 0.0f;
    unk38 = 0.5f;
    unk3C = 3.0f;
    unk40 = -1.5f;
    unk44 = 0.0f;
    unk48 = 0.0f;
    unk4C = 0.0f;
    unk50 = 0;
}

// 0x800DB224
Struct_800DB18C::~Struct_800DB18C() {
    if (Struct_80023F8C::unk4 != 0 && Struct_80023F8C::unk4->unk50 != 0) {
        static_cast<Struct_800CB2A0*>(Struct_80023F8C::unk4->unk50)->fn_800CBF04(
            Struct_80023F8C::unk4);
    }
}

// 0x800DB2AC
// Makes the jellyfish's thrust part for o from its data
Struct_800DB18C* fn_800DB2AC(Struct_80021F3C* o, Struct_800DC068_Data* data) {
    Struct_800DB18C* part = new (fn_800959F4(sizeof(Struct_800DB18C), 0)) Struct_800DB18C;
    part->fn_vt10(o);
    part->fn_800DB398(data);
    fn_800DC010(lbl_804E6770);
    return part;
}

// 0x800DB398
// Takes what it plays and how it works from the object's data
void Struct_800DB18C::fn_800DB398(Struct_800DC068_Data* data) {
    unk30 = data->unk8C;
    unk34 = data->unk7C;
    unk38 = data->unk80;
    unk3C = data->unk84;
    unk40 = data->unk88;
    unk44 = data->unk90;
    unk48 = data->unk94;
    unk4C = data->unk98;
    static_cast<Struct_800CB2A0*>(Struct_80023F8C::unk4->unk50)->fn_800CBE88(
        Struct_80023F8C::unk4);
}

// 0x800DB400
// Releases it
void Struct_800DB18C::fn_vt0C() {
    this->~Struct_800DB18C();
    fn_80095A24(this);
}

// 0x800DB444
// Sets how far through the thrust animation it is
void Struct_800DB18C::fn_800DB444(float time) {
    if (Struct_80023F8C::unk4 != 0 && Struct_80023F8C::unk4->unk38 != 0 &&
        Struct_80023F8C::unk4->unk38->fn_vt58() != 0) {
        fn_800AC4BC(time, Struct_80023F8C::unk4->unk38->fn_vt58(), unk30);
    }
}

// 0x800DB4CC
// How long the thrust animation is (-0 until it's known)
float Struct_800DB18C::fn_800DB4CC() {
    if (unk2C == 0.0f && Struct_80023F8C::unk4 != 0 && Struct_80023F8C::unk4->unk38 != 0 &&
        Struct_80023F8C::unk4->unk38->fn_vt58() != 0) {
        unk2C = fn_800AC3E4(Struct_80023F8C::unk4->unk38->fn_vt58(), unk30);
    }
    return unk2C;
}

// 0x800DB55C
// How far through the thrust animation it is (-1 if there's no model to play it on)
float Struct_800DB18C::fn_800DB55C() {
    if (Struct_80023F8C::unk4 != 0 && Struct_80023F8C::unk4->unk38 != 0 &&
        Struct_80023F8C::unk4->unk38->fn_vt58() != 0) {
        return fn_800AC318(Struct_80023F8C::unk4->unk38->fn_vt58(), unk30);
    }
    return -1.0f;
}

// 0x800DB5DC
// Steps it on: sets how fast the movement part speeds up depending on how far through the thrust
// animation it is, squashes the object along it, and lets the objects it touches know
void Struct_800DB18C::fn_vt2C(float dt) {
    Struct_80021F3C* o = Struct_80023F8C::unk4;
    Struct_800DC534* move = static_cast<Struct_800DC534*>(o->unk28);
    float time = -1.0f;
    float phase = -1.0f;
    if (o->unk38 != 0 && o->unk38->fn_vt58() != 0) {
        time = fn_800DB55C();
        float length = fn_800DB4CC();
        if (time >= 0.0f && length > 0.0f) {
            phase = time / length;
            time = phase;
        }
    }
    if ((unk34 < unk38 && unk34 < time && unk38 > time) ||
        (unk34 >= unk38 && (unk34 < time || unk38 > time))) {
        move->fn_vt94(unk3C);
    } else {
        move->fn_vt94(unk40);
    }
    if (phase >= 0.0f) {
        // How squashed it is at this point of the animation
        Struct_800DC068* jelly = static_cast<Struct_800DC068*>(Struct_80023F8C::unk4);
        Struct_80031DC8_Matrix m = jelly->unk6C->unk10;
        float sx = jelly->unk70;
        float sy = jelly->unk74;
        float sz = jelly->unk78;
        float a;
        float b;
        if (phase < unk4C) {
            float k = phase / unk4C;
            b = k * (unk48 - 1.0f) + 1.0f;
            a = k * (unk44 - 1.0f) + 1.0f;
        } else {
            float k = (phase - unk4C) / (1.0f - unk4C);
            b = k * (1.0f - unk48) + unk48;
            a = k * (1.0f - unk44) + unk44;
        }
        sx *= a;
        sy *= a;
        sz *= b;
        fn_80094B58((Struct_80007BC8*)&m, 0);
        m.right.x *= sx;
        m.right.y *= sx;
        m.right.z *= sx;
        m.up.x *= sy;
        m.up.y *= sy;
        m.up.z *= sy;
        m.at.x *= sz;
        m.at.y *= sz;
        m.at.z *= sz;
        RwMatrixOptimize(&m, 0);
        Struct_80021F3C* owner = Struct_80023F8C::unk4;
        m.flags &= ~0x20000;
        RwFrameTransform(owner->unk6C, &m, 0);
    }
    if (fn_vt40()) {
        Struct_80030D80* collision = o->unk2C;
        if (collision != 0) {
            Struct_800CB2A0* world = static_cast<Struct_800CB2A0*>(o->unk50);
            int count = world->unk18C.unk4;
            for (int i = 0; i < count; i++) {
                Struct_80026CAC h = world->unk18C[i];
                Struct_80021F3C* other = fn_getObject(h);
                if (other != 0 && fn_80031170(collision, other->unk2C) && other->unk34 != 0) {
                    static_cast<Struct_800DB18C_Mode*>(other->unk34)->fn_vt60(o);
                }
            }
        }
    }
}

// 0x800DBA50
// Switches it on: the object's collision part stops being offset
bool Struct_800DB18C::fn_vt14() {
    Struct_80030D80* collision = Struct_80023F8C::unk4->unk2C;
    if (collision != 0) {
        collision->unk8 = Struct_80007C74(0.0f, 0.0f, 0.0f);
    }
    return true;
}

// The object a script's function was called on
static inline Struct_80021F3C* fn_thisObject(gmThread* a_thread) {
    return (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
}

// The jellyfish's thrust part for the object a script's function was called on (0 if none)
static inline Struct_800DB18C* fn_thrustPart(gmThread* a_thread) {
    Struct_80021F3C* o = fn_thisObject(a_thread);
    if (o != 0 && o->fn_vt44() == 0x2D) {
        return static_cast<Struct_800DB18C*>(o->unk34);
    }
    return 0;
}

// 0x800DBA78
// Gets its thrust part's counter
int fn_800DBA78(gmThread* a_thread) {
    Struct_800DB18C* part = fn_thrustPart(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt(part->unk50);
    return GM_OK;
}

// 0x800DBB3C
// Sets its thrust part's counter
int fn_800DBB3C(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(value, 0);
    Struct_800DB18C* part = fn_thrustPart(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    part->unk50 = value;
    return GM_OK;
}

// 0x800DBC00
// Sets where in its thrust animation it starts thrusting
int fn_800DBC00(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_FLOAT_PARAM(value, 0);
    Struct_800DB18C* part = fn_thrustPart(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    part->unk34 = value;
    return GM_OK;
}

// 0x800DBD04
// Sets where in its thrust animation it stops thrusting
int fn_800DBD04(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_FLOAT_PARAM(value, 0);
    Struct_800DB18C* part = fn_thrustPart(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    part->unk38 = value;
    return GM_OK;
}

// 0x800DBE08
// Sets how fast it speeds up while thrusting
int fn_800DBE08(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_FLOAT_PARAM(value, 0);
    Struct_800DB18C* part = fn_thrustPart(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    part->unk3C = value;
    return GM_OK;
}

// 0x800DBF0C
// Sets how fast it speeds up the rest of the time
int fn_800DBF0C(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_FLOAT_PARAM(value, 0);
    Struct_800DB18C* part = fn_thrustPart(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    part->unk40 = value;
    return GM_OK;
}

gmFunctionEntry lbl_8039B0A0[] = {
    {"JellyfishGetState", fn_800DBA78},
    {"JellyfishSetState", fn_800DBB3C},
    {"JellyfishSetThrustAnimStart", fn_800DBC00},
    {"JellyfishSetThrustAnimStop", fn_800DBD04},
    {"JellyfishSetThrustAccel", fn_800DBE08},
    {"JellyfishSetThrustDecel", fn_800DBF0C},
};

// 0x800DC010
// Registers the scripts' functions for the jellyfish (on the game objects' type)
void fn_800DC010(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(lbl_804E6800, lbl_8039B0A0, 6);
}
