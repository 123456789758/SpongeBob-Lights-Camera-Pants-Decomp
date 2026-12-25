// Goo-ladiators: The part of the pinball rider (the type 0x48 object): it rides the pinball around
// the table, is steered by a pad, a computer player or a script, throws its goo, bumps into the
// other riders, falls off the table and is brought back by the hook, and tells the scripts what
// happens. The scripts' functions for the rider are here too. The file name and the names in it are
// made up.
// NON-MATCHING: 34 functions
#include "game/minigames/boatingschool/gooladiators/unk_801506B8.h"
#include "game/minigames/boatingschool/gooladiators/unk_8014AAD8.h"
#include "game/minigames/boatingschool/gooladiators/unk_8014DBDC.h"
#include "game/minigames/boatingschool/gooladiators/unk_8016B468.h"
#include "game/minigames/boatingschool/gooladiators/unk_8015C524.h"
#include "game/minigames/chumbucket/machinemeltdown/unk_8015B4D4.h"
#include "game/minigames/boatingschool/gooladiators/unk_8015CA78.h"
#include "game/util/unk_8018CA60.h"
#include "game/minigames/downtown/ropeburn/unk_8018D284.h"
#include "engine/math/unk_80007C74.h"
#include "engine/physics/unk_80009DAC.h"
#include "engine/system/unk_80020014.h"
#include "engine/objects/unk_80021BB0.h"
#include "engine/camera/unk_80023FF8.h"
#include "engine/input/unk_80029550.h"
#include "engine/objects/parts/unk_80030B20.h"
#include "engine/objects/parts/unk_80032EE0.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/world/unk_8005C3B0.h"
#include "game/rendering/unk_8010BC20.h"
#include "engine/world/unk_8006E550.h"
#include "engine/math/unk_80093884.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/math/unk_8009D3A8.h"
#include "game/system/unk_800DA790.h"
#include "game/unk_ids.h"
#include "game/util/unk_8019B028.h"
#include "gmCallScript.h"
#include "gmMachine.h"
#include "gmThread.h"
#include <math.h>
#include <string.h>
#include "gmVector3Lib.h"
#include <new>
#include "engine/sound/unk_80047788.h"
#include "game/minigames/boatingschool/gooladiators/unk_8016D018.h"

extern gmType GM_VECTOR3;

// The scripts' functions of the rider
static int fn_801590B4(gmThread* a_thread);
static int fn_80158DAC(gmThread* a_thread);
static int fn_80158F14(gmThread* a_thread);
static int fn_8015941C(gmThread* a_thread);
static int fn_80159568(gmThread* a_thread);
static int fn_801596A4(gmThread* a_thread);
static int fn_80159788(gmThread* a_thread);
static int fn_8015924C(gmThread* a_thread);
static int fn_80159304(gmThread* a_thread);
extern gmFunctionEntry lbl_8039CB08[9];

extern "C" void gmVector3_Push(gmThread* a_thread, const float* v);

// A class of which only the destructor is known (it's the last function of the unit)
class Struct_8015A048 {
public:
    virtual ~Struct_8015A048();
};

// The names of the goo's numbers in the script
static const char lbl_80389280[] = "m_gooForce";
static const char lbl_8038928C[] = "m_gooLength";
static const char lbl_80389298[] = "m_gooColour";

// What it signals the scripts when it's got to the point
static const char lbl_804E8DF8[] = "Done";

#pragma explicit_zero_data on
// The clamps of the values passed to the scripts
float lbl_804E5A04 = 1.0f;
float lbl_804E5A00 = 0.0f;
float lbl_804E59FC = 1.0f;
float lbl_804E59F8 = 0.0f;
float lbl_804E59F4 = 1.0f;
float lbl_804E59F0 = 0.1f;
float lbl_804E59EC = 1.0f;
float lbl_804E59E8 = 1.0f;
float lbl_804E59E4 = -1.0f;
float lbl_804E59E0 = 1.0f;
float lbl_804E59DC = 0.0f;
float lbl_804E59D8 = 0.0f;
float lbl_804E59D4 = 1.0f;
float lbl_804E59D0 = 0.0f;
float lbl_804E59CC = 0.5f;
float lbl_804E59C8 = 1.0f;
float lbl_804E59C4 = 1.0f;
// The defaults for the numbers the script gives the rider
float lbl_804E59C0 = 1.0f;
float lbl_804E59BC = 0.2f;
float lbl_804E59B8 = 1.0f;
float lbl_804E59B4 = 0.5f;
float lbl_804E59B0 = 1.0f;
float lbl_804E59AC = 0.1f;
float lbl_804E59A8 = 20.0f;
float lbl_804E59A4 = 0.05f;
float lbl_804E59A0 = 5.0f;
float lbl_804E599C = 0.3f;
float lbl_804E5998 = 1.0f;
float lbl_804E5994 = 0.1f;
float lbl_804E5990 = 5.0f;
float lbl_804E598C = 0.05f;
float lbl_804E5988 = 1.0f;
float lbl_804E5984 = 4.0f;
float lbl_804E5980 = 0.5f;
float lbl_804E597C = 1.0f;
// The floor height under the table
float lbl_804E5978 = 3.4028235e38f;
#pragma explicit_zero_data reset

// Counts the pushes (the latest one wins)
unsigned int lbl_804E6A30;

inline Struct_80007C74::Struct_80007C74() {}

// The object a handle holds (the handle's copied)
static inline Struct_80021F3C* fn_resolve(Struct_80026CAC h) {
    Struct_80021F3C* o = fn_getObject(h);
    if (o != 0) {
        return o;
    }
    return 0;
}

// The number o's script has with the name
static inline float fn_scriptNumber(Struct_80021F3C* o, const char* name, float def) {
    return static_cast<Struct_8004729C*>(o->unk24)->fn_8004766C(name, def);
}

// Calls done with data when s is done
static inline void fn_whenDone(Struct_800477D4* s, void (*done)(Struct_800477D4*, void*, int),
                               void* data) {
    s->unk54 = done;
    s->unk58 = data;
}

// Lets go of a looping sound
static inline void fn_releaseSound(Struct_800477D4*& s) {
    if (s != 0) {
        fn_whenDone(s, 0, 0);
        s->fn_80047AB4(0.0f, false);
        s = 0;
    }
}

// How far the pad's stick is along an axis (-1 to 1)
static inline float fn_stick(Struct_80029550* pad, int axis) {
    signed char v = pad->fn_80029FFC(axis);
    return v / 127.0f;
}

// Whether the pad's button (through its map, if it has one) is held
static inline bool fn_padDown(Struct_80029550* pad, int button) {
    int b = pad->unkC != 0 ? pad->unkC[button] : button;
    return (pad->unk18 & (1 << b)) != 0;
}

// How long the floor vector v is
static inline float fn_length(const Struct_8016BE50_Pair& v) {
    return sqrtf(v.fn_lengthSq());
}

// Makes v one long (or leaves it zero)
static inline void fn_normalize(Struct_8016BE50_Pair& v) {
    float len = fn_length(v);
    if (len == 0.0f) {
        v.unk0 = v.unk4 = 0.0f;
    } else {
        v *= 1.0f / len;
    }
}

// Whether v is zero
static inline bool fn_isZero(const Struct_8016BE50_Pair& v) {
    return v.unk0 == 0.0f && v.unk4 == 0.0f;
}

// v along the floor
static inline Struct_8016BE50_Pair fn_onFloor(const Struct_80007C74& v) {
    return Struct_8016BE50_Pair(v.x, v.z);
}

// The rider part of the object a script function was called on (0 if it isn't a rider)
static inline Struct_801506B8* fn_riderPart(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return 0;
    }
    if ((unsigned int)o->fn_vt44() != 0x48) {
        return 0;
    }
    return static_cast<Struct_801506B8*>(o->unk34);
}

// Starts the invincibility for a random time
static inline void fn_startInvincible(Struct_801506B8* rider) {
    float time = fn_randRange(rider->unk34, rider->unk38);
    rider->unk28 = 0.0f;
    rider->unk30 = time;
}

// 0x8015A090
// Calls o's script function name with other and f
inline void fn_8015A090(Struct_80021F3C* o, const char* name, Struct_80021F3C* other, const float& f) {
    // NON-MATCHING: first draft
    if (fn_beginScript(o, name)) {
        gmCallScript::AddParamUser(static_cast<Struct_8004729C*>(other->unk24)->fn_8004724C());
        gmCallScript::AddParamFloat(f);
        gmCallScript::End();
    }
}

// 0x8015A358
// Calls o's script function name with f
inline void fn_8015A358(Struct_80021F3C* o, const char* name, const float& f) {
    // NON-MATCHING: first draft
    if (fn_beginScript(o, name)) {
        gmCallScript::AddParamFloat(f);
        gmCallScript::End();
    }
}

// 0x8015A5C4
// Calls o's script function name with other, v, a, b and c
inline void fn_8015A5C4(Struct_80021F3C* o, const char* name, Struct_80021F3C* other, const Struct_80007C74& v,
                 const float& a, const float& b, const float& c) {
    // NON-MATCHING: first draft
    if (fn_beginScript(o, name)) {
        gmCallScript::AddParamUser(static_cast<Struct_8004729C*>(other->unk24)->fn_8004724C());
        gmCallScript::AddParamUser(gmVector3_Create(gmCallScript::Thread()->GetMachine(), &v.x));
        gmCallScript::AddParamFloat(a);
        gmCallScript::AddParamFloat(b);
        gmCallScript::AddParamFloat(c);
        gmCallScript::End();
    }
}

// 0x8015A978
// Calls the global script function name
inline void fn_8015A978(const char* name) {
    if (gmCallScript::BeginGlobal(name)) {
        gmCallScript::End();
    }
}

// 0x8015AB48
// Calls o's script function name with i and other
inline void fn_8015AB48(Struct_80021F3C* o, const char* name, const int& i, Struct_80021F3C* other) {
    // NON-MATCHING: first draft
    if (fn_beginScript(o, name)) {
        gmCallScript::AddParamInt(i);
        gmCallScript::AddParamUser(static_cast<Struct_8004729C*>(other->unk24)->fn_8004724C());
        gmCallScript::End();
    }
}

// 0x8015AE10
// Calls o's script function name with i, a and b
inline void fn_8015AE10(Struct_80021F3C* o, const char* name, const int& i, Struct_80021F3C* a, Struct_80021F3C* b) {
    // NON-MATCHING: first draft
    if (fn_beginScript(o, name)) {
        gmCallScript::AddParamInt(i);
        gmCallScript::AddParamUser(static_cast<Struct_8004729C*>(a->unk24)->fn_8004724C());
        gmCallScript::AddParamUser(static_cast<Struct_8004729C*>(b->unk24)->fn_8004724C());
        gmCallScript::End();
    }
}

// 0x8015B134
// Calls o's script function name with other, v, a and b
inline void fn_8015B134(Struct_80021F3C* o, const char* name, Struct_80021F3C* other, const Struct_80007C74& v,
                 const float& a, const float& b) {
    // NON-MATCHING: first draft
    if (fn_beginScript(o, name)) {
        gmCallScript::AddParamUser(static_cast<Struct_8004729C*>(other->unk24)->fn_8004724C());
        gmCallScript::AddParamUser(gmVector3_Create(gmCallScript::Thread()->GetMachine(), &v.x));
        gmCallScript::AddParamFloat(a);
        gmCallScript::AddParamFloat(b);
        gmCallScript::End();
    }
}

// 0x801506B8
Struct_801506B8::Struct_801506B8() : unk6C4(false) {
    unk728 = 0.0f;
    unk72C = 0.0f;
    unk730 = 0.0f;
    unk734 = 0.0f;
    unk738 = 0.0f;
    unk73C = 0.0f;
    unk740 = 0.0f;
    unk744 = 0.0f;
    unk748 = 0.0f;
    unk74C = 0.0f;
    unk750 = 0.0f;
    unk754 = 0.0f;
    unk758 = 0.0f;
    unk75C = 0.0f;
    unk760 = 0.0f;
    unk764 = 0.0f;
    unk768 = 0.0f;
    unk76C = 0.0f;
    unk770 = 0;
    unk774 = false;
    unk6C8 = false;
    unk6D8 = Struct_80007C74(0.0f, 0.0f, 0.0f);
    unk6CC = Struct_80007C74(0.0f, 0.0f, 0.0f);
    unk710 = 0.0f;
    unk714 = -100.0f;
    unk6B4 = 0;
    unk6E4 = false;
    unk6F4 = 0.0f;
    unk6EF = false;
    unk6EE = false;
    unk6F0 = false;
    unk6F8 = 0;
    unk6FC = false;
    unk614 = 0;
    unk618 = 0;
    unk61C = 1.0f;
    unk620 = 0.0f;
    unk624 = 0.0f;
    unk648.unk0 = 0;
    unk644.unk0 = 0;
    unk64C.unk0 = 0;
    unk650.unk0 = 0;
    unk654 = Struct_80007C74(0.0f, 0.0f, 0.0f);
    unk660 = Struct_80007C74(0.0f, 0.0f, 0.0f);
    unk66C = Struct_80007C74(0.0f, 0.0f, 0.0f);
    unk678 = Struct_80007C74(0.0f, 0.0f, 0.0f);
    unk628 = 3.4028235e38f;
    unk62C = 0.5f;
    unk634 = 8.0f;
    unk630 = 8.0f;
    unk638 = 0.2f;
    unk63C = -1.6f;
    unk640 = -0.5f;
    unk6B0 = 0.0f;
    unk6ED = false;
    unk6E8 = 0;
    unk700 = 0;
    unk6EC = true;
    unk704 = 0;
    unk70C = 0.0f;
    unk708 = 0;
    unk6AC = 0.0f;
    fn_80157620();
}

// 0x801508E4
Struct_801506B8::~Struct_801506B8() {
    if (unk700 != 0) {
        unk700->~Struct_8016D034();
        fn_80095A24(unk700);
    }
}

// 0x8015099C
// Makes the part for o from data
Struct_801506B8* fn_8015099C(Struct_80021F3C* o, Struct_8015099C_Data* data) {
    // NON-MATCHING: first draft
    Struct_801506B8* part = (Struct_801506B8*)fn_800959F4(sizeof(Struct_801506B8), 0);
    new (part) Struct_801506B8;
    part->fn_vt10(o);
    part->fn_800BEBE8(data, true);
    memset(&part->unk5E8, 0, sizeof(part->unk5E8));
    part->unk5E8.unk0 = true;
    part->unk5E8.unk4 = 0.0f;
    part->unk614 = data->unkC4;
    part->unk61C = data->unkD4;
    part->unk618 = data->unkD8;
    part->unk620 = data->unkDC;
    part->unk628 = data->unkE0;
    part->unk62C = data->unkE4;
    part->unk634 = data->unkE8;
    part->unk630 = data->unkEC;
    part->unk638 = data->unkF0;
    part->unk63C = data->unkF4;
    part->unk640 = data->unkF8;
    part->unk5E8.unkC = data->unkFC;
    part->unk5E8.unk10 = data->unk100;
    part->unk5E8.unk8 = data->unk104;
    part->unk5E8.unk14 = data->unk108;
    part->unk5E8.unk18 = data->unk10C;
    part->unk5E8.unk1C = data->unk110;
    part->unk5E8.unk20 = data->unk114;
    part->unk5E8.unk24 = data->unk118;
    part->unk5E8.unk28 = data->unk11C;
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(o->unk28);
    if (mover != 0 && mover->fn_vt4C() == 3) {
        static_cast<Struct_800331EC*>(o->unk28)->fn_vt68(0x409);
    }
    fn_80159DBC(lbl_804E6770);
    return part;
}

// 0x80150B20
void Struct_801506B8::fn_vt0C() {
    this->~Struct_801506B8();
    fn_80095A24(this);
}

// 0x80150B64
// Switches it on: finds the table and the goo, and makes the computer player if no pad steers it
bool Struct_801506B8::fn_vt14() {
    // NON-MATCHING: first draft
    bool result = Struct_800BE874::fn_vt14();
    Struct_80021F3C* table = fn_owner()->unk50->fn_8005E4E0(unk614);
    if (table != 0 && table->fn_vt44() == 0x49u) {
        unk644 = table->unk58;
    }
    if (fn_owner()->unk60[0]->unk2C->unk8 != 0) {
        Struct_80021F3C* goo =
            fn_owner()->unk50->fn_vt48(unk618, 0, fn_owner()->unk60[0]->unk2C->unk8, true);
        if (goo != 0 && goo->fn_vt44() == 0x4Bu) {
            Struct_80026CAC h = fn_owner()->unk58;
            static_cast<Struct_8015CA78*>(goo)->fn_8015CCA0(h);
            unk64C = goo->unk58;
            const char* bone = static_cast<Struct_8014DBDC*>(fn_owner())->unk84;
            if (fn_owner()->fn_80022E30()->fn_8002D820(bone) >= 0) {
                lbl_804BFEA0.unkC &= ~0x20000;
                RwFrameTransform(goo->unk6C, reinterpret_cast<const RwMatrix*>(&lbl_804BFEA0), 0);
                fn_owner()->fn_80022E30()->fn_8002D240(goo->fn_80022E30(), bone);
            }
        }
    }
    fn_80151034(unk6B4, true);
    fn_80158BD8(true);
    if (!fn_vt48()) {
        unk700 = (Struct_8016D034*)fn_800959F4(sizeof(Struct_8016D034), 0);
        new (unk700) Struct_8016D034;
        Struct_80026CAC h = fn_owner()->unk58;
        unk700->fn_8017215C(&h);
        unk700->fn_8016D674();
    }
    return result;
}

// 0x80150D20
// The table it rides on
Struct_8014AAD8* Struct_801506B8::fn_80150D20() {
    Struct_80021F3C* o = fn_resolve(unk644);
    return o != 0 ? static_cast<Struct_8014AAD8*>(o->unk34) : 0;
}

// 0x80150D88
void Struct_801506B8::fn_vt18() {
    Struct_800BE874::fn_vt18();
}

// 0x80150DA8
// Hooks it onto hook, or lets it go and drops it at speed f
void Struct_801506B8::fn_80150DA8(const Struct_80026CAC* hook, float f) {
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(fn_owner()->unk28);
    if (hook != 0) {
        fn_80151034(2, false);
        unk648 = *hook;
    } else {
        fn_80151034(3, false);
        unk648.unk0 = 0;
        if (mover != 0) {
            Struct_80007C74 v(0.0f, -f, 0.0f);
            mover->fn_vt128(&v);
        }
    }
    if (mover != 0) {
        mover->fn_vt114(unk648.unk0 == 0);
    }
    unk654 = Struct_80007C74(0.0f, 0.0f, 0.0f);
}

// 0x80150E9C
// Names the animations
void Struct_801506B8::fn_vt58() {
    unk39C[0].unk14 = 2;
    unk39C[0].unk28 = "Idle";
    unk39C[1].unk14 = 2;
    unk39C[1].unk28 = "RideForward";
    unk39C[2].unk14 = 2;
    unk39C[2].unk28 = "RideBack";
    unk39C[3].unk14 = 2;
    unk39C[3].unk28 = "RideLeft";
    unk39C[4].unk14 = 2;
    unk39C[4].unk28 = "RideRight";
    unk39C[5].unk14 = 2;
    unk39C[5].unk28 = "RingOut";
    unk39C[6].unk14 = 2;
    unk39C[6].unk28 = "LifeLine";
    unk39C[7].unk14 = 8;
    unk39C[7].unk28 = "LineDrop";
    unk39C[7].unk1C = 0.25f;
    unk39C[8].unk14 = 8;
    unk39C[8].unk28 = "BumpForward";
    unk39C[8].unk1C = 0.5f;
    unk39C[9].unk14 = 8;
    unk39C[9].unk28 = "BumpLeft";
    unk39C[9].unk1C = 0.5f;
    unk39C[10].unk14 = 8;
    unk39C[10].unk28 = "BumpRight";
    unk39C[10].unk1C = 0.5f;
    unk39C[11].unk14 = 8;
    unk39C[11].unk28 = "GooLaunch";
}

// 0x80151034
// Moves it to a state
void Struct_801506B8::fn_80151034(int state, bool force) {
    // NON-MATCHING: first draft
    if (force || state != unk6B4) {
        unk6E8 = 0;
        switch (state) {
        case 0:
            break;
        case 1:
            if (fn_owner()->unk2C != 0) {
                fn_owner()->unk2C->fn_vt20(false);
            }
            if (unk700 != 0) {
                unk700->fn_8016D7A0(unk684.unk1C != 0 ? &unk684.unk18 : 0);
            }
            fn_80155CF4(true);
            break;
        case 2:
            unk6B0 = 0.0f;
            switch (rand() % 3) {
            case 0:
                static_cast<Struct_80047DF8*>(fn_owner()->fn_80022EF4())
                    ->fn_80047F68(Struct_8009A2A8("moat_rescue01"), false, 0.0f);
                break;
            case 1:
                static_cast<Struct_80047DF8*>(fn_owner()->fn_80022EF4())
                    ->fn_80047F68(Struct_8009A2A8("moat_rescue02"), false, 0.0f);
                break;
            default:
                static_cast<Struct_80047DF8*>(fn_owner()->fn_80022EF4())
                    ->fn_80047F68(Struct_8009A2A8("moat_rescue03"), false, 0.0f);
                break;
            }
            break;
        case 3:
            if (fn_owner()->unk2C != 0) {
                fn_owner()->unk2C->fn_vt20(true);
            }
            fn_801512F4(false);
            fn_8015289C();
            break;
        }
        unk6B4 = state;
    }
}

// 0x80151240
// Takes the control away from the pad, or gives it back
void Struct_801506B8::fn_80151240(bool scripted) {
    unk6E4 = scripted;
    fn_80155CF4(true);
    fn_801512F4(false);
}

// 0x80151280
// Whether it can be picked up now
bool Struct_801506B8::fn_80151280() const {
    // NON-MATCHING: first draft
    if (!unk6EC) {
        bool ready = unk2C + unk28 >= unk30 ? true : false;
        if (ready) {
            ready = !unk6E4;
        }
        if (unk6B4 == 0 && ready) {
            return true;
        }
        return false;
    }
    return true;
}

// 0x801512F4
// Starts or stops it bumping into the others (pushing apart any it starts inside)
void Struct_801506B8::fn_801512F4(bool on) {
    // NON-MATCHING: first draft
    Struct_80021F3C* const o = fn_owner();
    if (o->unk2C != 0 && o->unk2C->unk14 != 0) {
        Struct_80009DAC* c = o->unk2C->unk14;
        if (!on) {
            c->unk58 = 0x100;
            c->unk5C &= ~4;
            unk6EC = false;
            return;
        }
        Struct_80009A94<Struct_80009DAC*> hits;
        fn_80150D20()->fn_8014BDCC(&hits, o->unk58);
        bool found = false;
        const Struct_80007C74* pos = &c->unk30;
        const Struct_80007C74* size = &c->unk3C;
        for (unsigned int i = 0; i < hits.unk4; i++) {
            if (hits.unk0[i] != 0 && hits.unk0[i]->fn_8000A5AC(pos, size, 0)) {
                Struct_80007C74 d = hits.unk0[i]->unk30 - c->unk30;
                d.y = 0.0f;
                if (fn_isZero(d)) {
                    d.x = 1.0f;
                }
                fn_normalize(d);
                d *= 0.15f;
                Struct_80007C74 back = -d;
                fn_8015531C(&back, 0, 0);
                if (hits.unk0[i]->unkC != 0) {
                    Struct_80021F3C* other = hits.unk0[i]->unkC->Struct_80023F8C::unk4;
                    if (other->fn_vt44() == 0x48u && hits.unk0[i]->unkC->Struct_80023F8C::unk4 != 0) {
                        fn_8014DE5C(hits.unk0[i]->unkC->Struct_80023F8C::unk4)->fn_8015531C(&d, 0, 0);
                    }
                }
                found = true;
                break;
            }
        }
        if (!found) {
            c->unk58 = 4;
            c->unk5C |= 4;
            unk6EC = true;
        }
    }
}

// 0x801516DC
// Steps it on by dt
void Struct_801506B8::fn_vt2C(float dt) {
    Struct_80021F3C* o = fn_owner();
    Struct_8001DA18* anim = o->unk30;
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(o->unk28);
    unk710 += dt;
    unk68.fn_8001CE00(anim);
    unk68.fn_8001D71C(1.0f);
    if (unk624 > 0.0f && !fn_80152810()) {
        unk624 -= dt;
    }
    if (unk70C > 0.0f) {
        unk70C -= dt;
    }
    switch (unk6B4) {
    default:
    case 0:
        fn_80152ED8(dt);
        fn_80151D18(dt);
        fn_80153CF8(mover, anim, dt);
        break;
    case 2:
        fn_80153C00(dt);
        break;
    case 1:
        fn_80151C64(dt);
        break;
    case 3:
        fn_80151B14(dt);
        break;
    }
    unk68.fn_8001CE54();
    if (unk684.unk1C != 0 && fn_80157A44(0) && !fn_80152810()) {
        unk6AC += dt;
    }
    fn_800BEE7C(false, dt);
    fn_vt70(dt);
    fn_801518C8(dt);
    Struct_8015C524* goo = fn_80152E80();
    if (goo != 0 && goo->fn_8015C8B8() != 0) {
        goo->fn_8015C8B8()->fn_8016C26C(dt);
    }
}

// 0x801518C8
// Starts, sets and stops the riding sound by how fast it goes
void Struct_801506B8::fn_801518C8(float dt) {
    float speed = sqrtf(unk654.fn_lengthSq());
    if (unk6B4 == 0 && speed > unk738) {
        if (unk704 == 0) {
            unk704 = static_cast<Struct_80047DF8*>(fn_owner()->fn_80022EF4())
                         ->fn_80047F68(unk40 + "bike", false, 0.0f);
            if (unk704 != 0) {
                fn_whenDone(unk704, fn_80047788, &unk704);
            }
        }
        if (unk704 != 0) {
            float volume = fn_8019B0E4(speed, unk738, unk73C, unk740, unk744);
            float pitch = fn_8019B0E4(speed, unk738, unk73C, unk748, unk74C);
            unk704->fn_80047C7C(volume);
            unk704->fn_80047C2C(pitch);
        }
    } else {
        fn_releaseSound(unk704);
    }
}

// 0x80151B14
// Back on the table: turns to face the way it started, then rides again
void Struct_801506B8::fn_80151B14(float dt) {
    // NON-MATCHING: first draft
    fn_80153C48();
    unk39C[7].fn_setWeight(1.0f);
    Struct_80021F3C* o = fn_owner();
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(o->unk28);
    if (unk6E8 == 0) {
        if (mover != 0) {
            mover->fn_vt54(2);
            mover->fn_vt68(0x401);
            mover->fn_vt8C(&static_cast<Struct_8014DBDC*>(o)->unk94);
        }
        unk6E8++;
    } else if (!mover->fn_vt5C(2)) {
        fn_startInvincible(this);
        fn_80151034(0, false);
    }
}

// 0x80151C64
// Falls off the table
void Struct_801506B8::fn_80151C64(float dt) {
    if (!fn_80151D00()) {
        Struct_800331EC* mover = static_cast<Struct_800331EC*>(fn_owner()->unk28);
        if (mover != 0) {
            float d = dt * unk640;
            unk6B0 += d;
            Struct_80007C74 v(0.0f, d, 0.0f);
            mover->fn_vt118(&v, false);
        }
    }
    unk39C[5].fn_setWeight(1.0f);
}

// 0x80151D00
// Whether it's fallen far enough
bool Struct_801506B8::fn_80151D00() const {
    return unk6B0 < unk63C;
}

// 0x80151D18
// Rides: moves along its speed, bouncing off the other riders and the walls
void Struct_801506B8::fn_80151D18(float dt) {
    // NON-MATCHING: first draft
    if (fn_80150D20() != 0) {
        Struct_80009A94<Struct_80009DAC*> hits;
        if (!fn_invincible()) {
            Struct_80021F3C* o = fn_owner();
            fn_80150D20()->fn_8014BDCC(&hits, o->unk58);
        }
        float t = dt;
        int i = 0;
        while (t >= 0.0f && i++ < 1) {
            t = fn_80152300(&hits, false, t);
        }
    }
}

// 0x80151EA4
// How far from the middle its ball reaches
float Struct_801506B8::fn_80151EA4() const {
    Struct_80021F3C* o = fn_owner();
    if (o->unk2C != 0 && o->unk2C->unk14 != 0) {
        Struct_80009DAC* c = o->unk2C->unk14;
        return sqrtf(2.0f * (c->unk3C.x * c->unk3C.x));
    }
    return 0.0f;
}

// 0x80151FBC
// Whether it's gone off the edge of the table (and is down at the floor)
bool Struct_801506B8::fn_80151FBC() const {
    // NON-MATCHING: first draft
    if (lbl_804E5978 == 3.4028235e38f) {
        return false;
    }
    if (fn_owner()->unk2C == 0) {
        return false;
    }
    Struct_80009DAC* c = fn_owner()->unk2C->unk14;
    if (c == 0) {
        return false;
    }
    Struct_801506B8* self = const_cast<Struct_801506B8*>(this);
    const Struct_80007C74& middle = self->fn_80150D20()->unk7C;
    float radius = self->fn_80150D20()->unk88;
    float dx = c->unk30.x - middle.x;
    float dz = c->unk30.z - middle.z;
    if (sqrtf(dx * dx + dz * dz) > radius + 2.0f * fn_80151EA4()) {
        return true;
    }
    return c->unk30.y - c->unk3C.y <= lbl_804E5978 - 0.000001f;
}

// 0x80152300
// Moves it along its speed for dt, bouncing off what it hits
float Struct_801506B8::fn_80152300(Struct_80009A94<Struct_80009DAC*>* hits, bool all, float dt) {
    // NON-MATCHING: first draft
    Struct_80021F3C* o = fn_owner();
    Struct_800146B8* collision = o->unk50->unk58;
    if (collision == 0 || o->unk2C == 0 || o->unk2C->unk14 == 0) {
        return 0.0f;
    }
    Struct_80007C74 p0 = o->unk2C->unk14->unk30;
    if (fn_isZero(unk654)) {
        return 0.0f;
    }
    float radius = fn_80151EA4();
    Struct_80007C74 p1 = p0 + unk654 * dt;
    Struct_80007C74 vel = unk654;
    float t = dt;
    bool bounced = false;
    Struct_8000A870 hit;
    if (collision->fn_800159A8(radius, &p0, &p1, &hit, hits)) {
        bounced = true;
        Struct_80021F3C* obj = 0;
        if (hit.unk24->unkC != 0) {
            obj = hit.unk24->unkC->Struct_80023F8C::unk4;
        }
        if (obj != 0) {
            bool same = false;
            if (hit.unk18 < 0.1f && obj->unk58 == unk650) {
                same = true;
            }
            unk650 = obj;
            if (!same) {
                t = hit.unk18 * dt;
                Struct_80007C74 n = hit.unk24->unk30;
                if (obj->fn_vt44() == 0x48u) {
                    fn_801544D0(obj, &p0, &n);
                }
            }
        }
    } else {
        unk650.unk0 = 0;
    }
    Struct_80007C74 end = p0 + vel * t;
    if (bounced) {
        Struct_80007C74 back = -vel;
        if (back.fn_lengthSq() >= 0.0001f) {
            fn_normalize(back);
            end += back * 0.01f;
        }
    }
    Struct_80007C74 move = end - p0;
    static_cast<Struct_800331EC*>(fn_owner()->unk28)->fn_vt118(&move, false);
    return all ? dt - t : 0.0f;
}

// Sets the goo's strength and length from how far it's charged
static inline void fn_setGooCharge(Struct_801506B8* rider, float f) {
    Struct_8015C524* goo = rider->fn_80152E80();
    float force = f * (rider->unk764 - rider->unk760) + rider->unk760;
    float length = f * (rider->unk76C - rider->unk768) + rider->unk768;
    goo->fn_8015C6E4(false, force);
    goo->unk34 = length;
    goo->unk3C = f;
}

// 0x80152810
// Whether its goo is out
bool Struct_801506B8::fn_80152810() {
    Struct_8015C524* goo = fn_80152E80();
    return goo != 0 ? goo->fn_8015C73C() : false;
}

// 0x80152844
// Its goo has finished
void Struct_801506B8::fn_80152844() {
    unk678 = Struct_80007C74(0.0f, 0.0f, 0.0f);
    fn_80159B8C("OnGooLaunchComplete");
    if (unk700 != 0) {
        unk700->fn_8016E4CC();
    }
}

// 0x8015289C
// Drops into the ring
void Struct_801506B8::fn_8015289C() {
    Struct_8015C524* goo = fn_80152E80();
    if (goo != 0) {
        goo->fn_8015C6CC();
        fn_80158BD8(true);
    }
    unk5DC.fn_reset();
    fn_80157620();
    fn_80159B8C("OnDropIntoRing");
}

// 0x80152910
// Sets the goo's numbers from how far it's charged, and throws it
void Struct_801506B8::fn_80152910(float f) {
    // NON-MATCHING: first draft
    fn_setGooCharge(this, f);
    fn_801529B8(f <= 0.0f);
}

// 0x801529B8
// Throws the goo, if it can
void Struct_801506B8::fn_801529B8(bool b) {
    // NON-MATCHING: first draft
    float speed = sqrtf(unk654.fn_lengthSq());
    if (speed >= unk628 || unk624 > 0.0f) {
        return;
    }
    if (unk684.unk1C != 0 && fn_801580D0() >= -unk638) {
        return;
    }
    Struct_8015C524* goo = fn_80152E80();
    if (goo != 0 && !goo->fn_8015C73C()) {
        unk678 = unk654;
        unk624 = unk700 != 0 ? unk700->fn_80170C70(unk620) : unk620;
        unk6ED = false;
        goo->fn_8015C944(b);
        unk28 = 0.0f;
        unk2C = 0.0f;
        unk30 = 0.0f;
        fn_801512F4(true);
        fn_80159B8C("OnGooLaunch");
        Struct_800331EC* mover = static_cast<Struct_800331EC*>(fn_owner()->unk28);
        if (mover != 0) {
            mover->fn_vt54(0);
        }
    }
}

// 0x80152BF0
// Reads the numbers the script gives it
void Struct_801506B8::fn_80152BF0() {
    // NON-MATCHING: first draft
    unk774 = true;
    unk728 = fn_scriptNumber(fn_owner(), "m_fireTimeAutoRelease", lbl_804E597C);
    unk72C = fn_scriptNumber(fn_owner(), "m_fireWindupPitchMin", lbl_804E5980);
    unk730 = fn_scriptNumber(fn_owner(), "m_fireWindupPitchMax", lbl_804E5984);
    unk734 = fn_scriptNumber(fn_owner(), "m_fireTimeMax", lbl_804E5988);
    unk738 = fn_scriptNumber(fn_owner(), "m_soundRideMinSpeed", lbl_804E598C);
    unk73C = fn_scriptNumber(fn_owner(), "m_soundRideMaxSpeed", lbl_804E5990);
    unk740 = fn_scriptNumber(fn_owner(), "m_soundRideMinVolume", lbl_804E5994);
    unk744 = fn_scriptNumber(fn_owner(), "m_soundRideMaxVolume", lbl_804E5998);
    unk748 = fn_scriptNumber(fn_owner(), "m_soundRideMinPitch", lbl_804E599C);
    unk74C = fn_scriptNumber(fn_owner(), "m_soundRideMaxPitch", lbl_804E59A0);
    unk750 = fn_scriptNumber(fn_owner(), "m_soundRamMinImpactSpeed", lbl_804E59A4);
    unk754 = fn_scriptNumber(fn_owner(), "m_soundRamMaxImpactSpeed", lbl_804E59A8);
    unk758 = fn_scriptNumber(fn_owner(), "m_soundRamMinVolume", lbl_804E59AC);
    unk75C = fn_scriptNumber(fn_owner(), "m_soundRamMaxVolume", lbl_804E59B0);
    unk760 = fn_scriptNumber(fn_owner(), "m_gooStrengthMin", lbl_804E59B4);
    unk764 = fn_scriptNumber(fn_owner(), "m_gooStrengthMax", lbl_804E59B8);
    unk768 = fn_scriptNumber(fn_owner(), "m_gooLengthMin", lbl_804E59BC);
    unk76C = fn_scriptNumber(fn_owner(), "m_gooLengthMax", lbl_804E59C0);
    unk770 = static_cast<Struct_8004729C*>(fn_owner()->unk24)->fn_800476D4("m_gooChargeSoundName", "goo_charger01");
}

// 0x80152E80
// The goo's part
Struct_8015C524* Struct_801506B8::fn_80152E80() {
    return static_cast<Struct_8015C524*>(fn_resolve(unk64C)->unk34);
}

// 0x80152ED8
// Steers it (by the pad, the computer player or a script) and moves it
void Struct_801506B8::fn_80152ED8(float dt) {
    // NON-MATCHING: first draft
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(fn_owner()->unk28);
    unk660 = Struct_80007C74(0.0f, 0.0f, 0.0f);
    if (unk148 >= 0) {
        if (fn_80155CEC() && !unk6E4) {
            fn_80155D48(dt);
        }
    } else if (unk5E8.unk4 <= 0.0f) {
        if (unk5E8.unk0) {
            fn_800C0580(mover);
        }
        fn_80159DEC(dt);
        if (unk5E8.unk0) {
            fn_800BFA38(mover, false, -1.0f);
        }
    } else {
        unk5E8.unk4 -= dt;
    }
    if (!fn_isZero(unk654)) {
        Struct_80007C74 dir = -unk654;
        fn_normalize(dir);
        float brake = fn_80158B80(dt);
        float slow = dt * mover->fn_vtA4();
        dir *= brake + slow;
        fn_8015531C(&dir, 3, 0);
    } else {
        fn_80157B44(&lbl_804C0F60);
    }
    bool ready = !fn_invincible();
    if (ready) {
        ready = !unk6E4;
    }
    if (!unk6EC && ready) {
        fn_801512F4(true);
    }
    fn_8015324C(dt);
}

// 0x8015324C
// Walks it to the point a script has given it, and turns it
void Struct_801506B8::fn_8015324C(float dt) {
    if (!unk6E4) {
        return;
    }
    bool walk = true;
    if (!unk6C4 || unk6C8) {
        fn_80156384(dt);
        walk = false;
        if (unk6C8) {
            if (sqrtf(unk654.fn_lengthSq()) <= 0.000001f) {
                unk6C8 = false;
            }
        }
    }
    if (unk6C4 && walk) {
        Struct_80007C74 face = fn_facing(fn_owner());
        face.y = 0.0f;
        fn_normalize(face);
        Struct_80007C74 d = unk6B8 - fn_posOf(fn_owner());
        d.y = 0.0f;
        float dist = fn_normalize(d);
        bool past = fn_dot(unk6CC, d) < 0.0f;
        if (dist < 0.2f || (past && dist < 0.35f)) {
            unk6C4 = false;
            if (fn_isZero(unk6D8)) {
                unk718.fn_8006CA64(lbl_804E8DF8);
            }
        } else if (fn_dot(face, d) < 0.95f) {
            fn_80156384(dt);
            Struct_800331EC* mover = static_cast<Struct_800331EC*>(fn_owner()->unk28);
            mover->fn_vt54(2);
            mover->fn_vt68(0x401);
            mover->fn_vt8C(&d);
        } else {
            float max = fn_80158B94();
            float speed = fn_8019B0E4(dist, 0.0f, 1.0f, 0.2f * max, max);
            unk66C = d;
            Struct_80007C74 v = d * dt * speed;
            fn_8015531C(&v, 4, 0);
            float limit = fn_8019B0E4(2.0f * dist, 0.0f, unk144, 1.0f, unk144);
            float over = sqrtf(unk654.fn_lengthSq()) - limit;
            if (over > 0.0f) {
                const Struct_80007C74& brake = -d * over;
                fn_8015531C(&brake, 3, 0);
            }
        }
        unk6CC = d;
        return;
    }
    if (!unk6C4) {
        if (!fn_isZero(unk6D8)) {
            Struct_80007C74 face = fn_facing(fn_owner());
            face.y = 0.0f;
            fn_normalize(face);
            if (fn_dot(unk6D8, face) >= 0.985f) {
                unk6D8 = Struct_80007C74(0.0f, 0.0f, 0.0f);
                unk718.fn_8006CA64(lbl_804E8DF8);
                return;
            }
            Struct_800331EC* mover = static_cast<Struct_800331EC*>(fn_owner()->unk28);
            mover->fn_vt54(2);
            mover->fn_vt68(0x401);
            mover->fn_vt8C(&unk6D8);
        }
    }
}

// 0x80153BD4
// How good a computer player it is (0 to 1)
float Struct_801506B8::fn_80153BD4() {
    return fn_800BF968(1, true, unk150);
}

// 0x80153C00
// Hangs from the hook
void Struct_801506B8::fn_80153C00(float dt) {
    unk39C[6].fn_setWeight(1.0f);
    fn_80153C48();
    fn_800DA790(fn_owner(), "HookedStateUpdate");
}

// 0x80153C48
// Makes it invincible again once the last time's over
void Struct_801506B8::fn_80153C48() {
    if (!fn_invincible()) {
        fn_startInvincible(this);
    }
}

// 0x80153CF8
// Chooses the animations by how it's going
void Struct_801506B8::fn_80153CF8(Struct_800331EC* mover, Struct_8001DA18* anim, float dt) {
    // NON-MATCHING: first draft
    if (unk39C[7].unk4 != 0) {
        unk39C[7].fn_setWeight(1.0f);
    }
    Struct_8015C524* goo = fn_80152E80();
    if (goo != 0 && goo->fn_8015C73C()) {
        if (!unk6ED) {
            unk68.fn_8001D09C(0.0f);
        }
        unk6ED = true;
        unk39C[11].fn_setWeight(1.0f);
        return;
    }
    float speed = sqrtf(unk654.fn_lengthSq());
    if (unk5DC.unk0 >= 0) {
        Struct_8001E37C* blend = unk39C[unk5DC.unk0].fn_blend();
        float phase = blend != 0 ? blend->fn_phase() : 0.0f;
        if (phase < 0.97f) {
            float weight = unk5DC.unk4;
            if (weight > 0.8f) {
                weight = fn_8019B0E4(sqrtf(unk654.fn_lengthSq()), 0.0f, 4.0f, 0.8f, weight);
            }
            unk39C[unk5DC.unk0].fn_setWeight(weight);
            if (weight >= 1.0f && unk5DC.unk8 > unk634) {
                return;
            }
        } else {
            unk5DC.unk0 = -1;
        }
    }
    if (speed < 0.1f) {
        unk39C[0].fn_setWeight(1.0f);
        return;
    }
    unk68.fn_8001D71C(1.0f + (fn_clamp(speed, 4.0f, 10.0f) - 4.0f) / 3.0f);
    Struct_80007C74 face = fn_facing(fn_owner());
    fn_normalize(face);
    bool move = true;
    float facing = fn_dot(unk654, face);
    float mine = sqrtf(unk654.fn_lengthSq());
    float theirs = sqrtf(face.fn_lengthSq());
    facing = facing / mine / theirs;
    if (facing <= 0.9f) {
        float angle = fn_8018D2C8(unk654.x, unk654.z, face.x, face.z);
        float weight = 5.0f * ((0.9f - facing) / 1.9f);
        weight = lbl_804E59C4 < weight ? lbl_804E59C4 : weight;
        if (angle < 0.0f) {
            unk39C[3].fn_setWeight(weight);
        } else {
            unk39C[4].fn_setWeight(weight);
        }
        if (weight >= 1.0f) {
            move = false;
        }
    }
    if (move) {
        if (fn_dot(face, unk654) < 0.0f) {
            unk39C[2].fn_setWeight(1.0f);
        } else {
            unk39C[1].fn_setWeight(1.0f);
        }
    }
}

// 0x801544D0
// Bumps it into another rider: shares out their speeds along the line between them
void Struct_801506B8::fn_801544D0(Struct_80021F3C* other, const Struct_80007C74* p,
                                  const Struct_80007C74* n) {
    // NON-MATCHING: first draft
    if (other->unk2C != 0) {
        Struct_801506B8* rider = static_cast<Struct_801506B8*>(other->unk34);
        Struct_80007C74 mine = unk654;
        Struct_80007C74 theirs = rider->unk654;
        Struct_80007C74 myDir = mine;
        Struct_80007C74 theirDir = theirs;
        if (!fn_isZero(myDir)) {
            fn_normalize(myDir);
        }
        if (!fn_isZero(theirDir)) {
            fn_normalize(theirDir);
        }
        Struct_80007C74 axis = *n - *p;
        if (!fn_isZero(axis)) {
            fn_normalize(axis);
        }
        float mySpeed = sqrtf(unk654.fn_lengthSq());
        float theirSpeed = sqrtf(rider->unk654.fn_lengthSq());
        fn_80155254(&axis, &myDir, rider, mySpeed);
        Struct_80007C74 back = -axis;
        rider->fn_80155254(&back, &theirDir, this, theirSpeed);
        unk650 = rider->fn_owner()->unk58;
        rider->unk650 = fn_owner()->unk58;
        fn_8015A090(fn_owner(), "OnPlayerCollide", rider->fn_owner(),
                    sqrtf((mine - unk654).fn_lengthSq()));
        fn_8015A090(rider->fn_owner(), "OnPlayerCollide", fn_owner(),
                    sqrtf((theirs - rider->unk654).fn_lengthSq()));
        Struct_801506B8_Push push = unk684;
        Struct_80026CAC h = other->unk58;
        fn_80157804(2, &h, &rider->unk684, mySpeed, theirSpeed);
        h = fn_owner()->unk58;
        rider->fn_80157804(2, &h, &push, theirSpeed, mySpeed);
        if (unk70C <= 0.0f) {
            float impact =
                sqrtf((mine - unk654).fn_lengthSq()) + sqrtf((theirs - rider->unk654).fn_lengthSq());
            if (impact >= unk750) {
                float volume = fn_8019B0E4(impact, unk750, unk754, unk758, unk75C);
                if (volume > 0.05f) {
                    Struct_800477D4* s = static_cast<Struct_80047DF8*>(fn_owner()->fn_80022EF4())
                                             ->fn_80047F68(unk40 + "ram", false, 0.0f);
                    if (s != 0) {
                        s->fn_80047C7C(volume);
                    }
                    rider->unk70C = 0.2f;
                    unk70C = 0.2f;
                }
            }
        }
    }
}

// 0x80155254
// Shares out a bump along axis between it and the other rider
void Struct_801506B8::fn_80155254(const Struct_80007C74* axis, const Struct_80007C74* dir,
                                  Struct_801506B8* other, float speed) {
    // NON-MATCHING: first draft
    Struct_80007C74 push = *axis * fn_dot(*axis, *dir) * speed;
    other->fn_8015531C(&push, 2, 0);
    Struct_80007C74 back = -push;
    fn_8015531C(&back, 2, 0);
}

// 0x8015531C
// Pushes it by v
void Struct_801506B8::fn_8015531C(const Struct_80007C74* v, int how, Struct_80021F3C* who) {
    // NON-MATCHING: first draft
    if (unk648.unk0 != 0) {
        return;
    }
    float old = sqrtf(unk654.fn_lengthSq());
    Struct_80007C74 next;
    if (how == 3 && (next = unk654 + *v, fn_dot(next, unk654) < 0.0f)) {
        unk654 = Struct_80007C74(0.0f, 0.0f, 0.0f);
    } else {
        unk654 += *v;
    }
    if (sqrtf(unk654.fn_lengthSq()) > 15.0f) {
        fn_normalize(unk654);
        unk654 *= 15.0f;
    } else if (sqrtf(unk654.fn_lengthSq()) > unk144 && how == 4) {
        float limit = old > unk144 ? old : unk144;
        fn_normalize(unk654);
        unk654 *= limit;
    }
    switch (how) {
    case 1:
    case 2: {
        float speed = sqrtf(unk654.fn_lengthSq());
        float ratio = speed / sqrtf(v->fn_lengthSq());
        float share = lbl_804E59C8 < ratio ? lbl_804E59C8 : ratio;
        float scale = lbl_804E59CC > 1.0f - share ? lbl_804E59CC : 1.0f - share;
        Struct_8016BE50_Pair bump(v->x * scale, v->z * scale);
        fn_80158138(&bump);
        if (how == 1) {
            fn_801577D8();
            fn_80155CF4(false);
            fn_801576B4(who);
        }
        break;
    }
    case 3:
    case 4:
        fn_80157B44(v);
        break;
    }
    if (how != 3 && fn_80155CEC()) {
        Struct_800331EC* mover = static_cast<Struct_800331EC*>(fn_owner()->unk28);
        if (mover != 0) {
            mover->fn_vt54(2);
            mover->fn_vt68(0x401);
            mover->fn_vt8C(&unk66C);
        }
    }
}

// 0x80155CEC
bool Struct_801506B8::fn_80155CEC() const {
    return true;
}

// 0x80155CF4
// Stops charging a throw, or marks it interrupted
void Struct_801506B8::fn_80155CF4(bool reset) {
    if (reset) {
        unk6EF = false;
        unk6F4 = 0.0f;
        unk6F0 = false;
        fn_80156874();
        return;
    }
    if (unk6EF) {
        unk6F0 = true;
    }
}

// 0x80155D48
// Reads the pad: steers by the camera, charges a throw and brakes
void Struct_801506B8::fn_80155D48(float dt) {
    // NON-MATCHING: first draft
    Struct_8010BFDC* view = lbl_804E6A20->fn_get(unk14C);
    Struct_80023FF8* camera = view != 0 ? view->fn_8010C1A0() : 0;
    Struct_80029550* pad = lbl_804E675C->fn_vt0C(unk148, 4);
    if (pad != 0) {
        float x = fn_stick(pad, 0);
        float y = fn_stick(pad, 1);
        if (camera != 0) {
            RwMatrix* m = RwFrameGetLTM(camera->unk6C);
            Struct_80007C74 dir(0.0f, 0.0f, 0.0f);
            Struct_80007C74 forward(m->unk20.x, 0.0f, m->unk20.z);
            Struct_80007C74 right(m->unk0.x, 0.0f, m->unk0.z);
            fn_normalize(forward);
            dir += forward * -y;
            fn_normalize(right);
            dir += right * -x;
            fn_normalize(dir);
            unk660 = dir * 1.0f * fn_80158B94();
            unk66C = dir;
            Struct_80007C74 v = unk660 * dt;
            fn_8015531C(&v, 4, 0);
        }
        bool charge = fn_padDown(pad, 0x40);
        bool brake = fn_padDown(pad, 0x41);
        if (!brake) {
            brake = fn_padDown(pad, 0x42);
        }
        fn_801566A0(charge, dt);
        unk6FC = charge;
        if (brake) {
            fn_80156384(dt);
        }
    }
}

// 0x80156384
// Slows it down
void Struct_801506B8::fn_80156384(float dt) {
    float speed = sqrtf(unk654.fn_lengthSq());
    float grip = 1.0f;
    float over = speed - 4.0f;
    if (over > 4.0f) {
        grip = 1.0f - (float)log10(1.0f + 10.0f * over / 14.0f);
    }
    if (grip > 0.0f) {
        float slow = 100.0f * grip;
        Struct_80007C74 dir = -unk654;
        fn_normalize(dir);
        dir *= slow * dt;
        fn_8015531C(&dir, 3, 0);
    }
}

// 0x801566A0
// Charges a throw while held, and throws when it's let go
bool Struct_801506B8::fn_801566A0(bool held, float dt) {
    bool thrown = false;
    bool can = held;
    if (held && unk728 >= 0.0f && unk6F4 > unk728) {
        can = false;
    }
    bool charging = false;
    if (can && !unk6F0) {
        charging = true;
        unk6EF = true;
        unk6F4 += dt;
    } else if (unk6EF && !unk6F0) {
        thrown = true;
        fn_80152910(fn_801568F4());
        unk6EF = false;
    }
    if (charging) {
        unk6EE = true;
        float level = fn_801568F4();
        fn_8015A358(fn_owner(), "OnLauncherCharging", level);
        if (unk708 == 0 && unk770 != 0) {
            unk708 = static_cast<Struct_80047DF8*>(fn_owner()->fn_80022EF4())
                         ->fn_80047F68(Struct_8009A2A8(unk770), false, 0.0f);
            if (unk708 != 0) {
                fn_whenDone(unk708, fn_80047788, &unk708);
            }
        }
        if (unk708 != 0) {
            float charge = fn_801568F4();
            unk708->fn_80047C2C(charge * (unk730 - unk72C) + unk72C);
        }
    } else {
        fn_80156874();
    }
    if (!held) {
        unk6F4 = 0.0f;
        unk6F0 = false;
        unk6EF = false;
    }
    return thrown;
}

// 0x80156874
// Stops the charge sound
void Struct_801506B8::fn_80156874() {
    if (unk6EE) {
        fn_releaseSound(unk708);
        fn_800DA790(fn_owner(), "OnLauncherChargeEnd");
    }
    unk6EE = false;
}

// 0x801568F4
// How far its charge has gone (0 to 1)
float Struct_801506B8::fn_801568F4() const {
    return fn_clamp(unk6F4 / unk734, lbl_804E59D0, lbl_804E59D4);
}

// 0x80156920
// The launcher has touched it: it's pushed away from where the goo is
void Struct_801506B8::fn_80156920(Struct_8016B468* p) {
    // NON-MATCHING: first draft
    if (p != 0) {
        Struct_8016BE50_Pair pos;
        Struct_8016BE50_Pair step;
        p->fn_8016BE50(&pos, &step);
        Struct_80007C74 me = fn_posOf(fn_owner());
        Struct_8016BE50_Pair side(-step.unk4, step.unk0);
        float t;
        float u;
        if (fn_8018CA60(t, u, pos.unk0, pos.unk4, step.unk0, step.unk4, me.x, me.z, side.unk0,
                        side.unk4) != 2) {
            Struct_8016BE50_Pair near;
            if (t >= 0.0f && t <= 1.0f) {
                near = pos + step * t;
            } else if (t <= 0.0f) {
                near = pos;
            } else {
                near = pos + step;
            }
            Struct_8016BE50_Pair away = fn_onFloor(me) - near;
            if (fn_isZero(away)) {
                away = side;
            }
            fn_normalize(away);
            fn_normalize(step);
            float along = p->unk1A4 * (step.unk0 * away.unk0 + step.unk4 * away.unk4);
            float strength = (lbl_804E59D8 > along ? lbl_804E59D8 : along) + p->unk228;
            Struct_8016BE50_Pair push = away * strength;
            fn_80158108(&push);
        }
    }
}

// 0x80156D20
// The launcher has caught it: it's flung along the goo, turned by where on it it was hit
void Struct_801506B8::fn_80156D20(Struct_8016B468* p) {
    // NON-MATCHING: first draft
    if (p != 0) {
        Struct_80021F3C* src = fn_resolve(p->unk20C);
        if (src != 0) {
            Struct_80007C74 me = fn_posOf(fn_owner());
            Struct_8016BE50_Pair pos;
            Struct_8016BE50_Pair step;
            p->fn_8016BE50(&pos, &step);
            Struct_8016BE50_Pair n(step.unk4, -step.unk0);
            if (!fn_isZero(n)) {
                fn_normalize(n);
            }
            float t;
            float u;
            if (fn_8018CA60(t, u, pos.unk0, pos.unk4, step.unk0, step.unk4, me.x, me.z, n.unk0,
                            n.unk4) != 2) {
                float along = fn_clamp(t, lbl_804E59DC, lbl_804E59E0);
                float side = fn_clamp(u / p->unk218, lbl_804E59E4, lbl_804E59E8);
                float angle = (float)acos(side * 0.6f) - 1.5707964f;
                float s = sin(angle);
                float c = cos(angle);
                Struct_8016BE50_Pair dir(step.unk0 * c + step.unk4 * s, step.unk4 * c - step.unk0 * s);
                fn_normalize(dir);
                Struct_8016BE50_Pair carried = fn_onFloor(fn_8014DE5C(src)->unk678);
                carried += p->fn_8016C65C(along);
                float speed = fn_length(carried);
                float d = fabsf((dir.unk0 * carried.unk0 + dir.unk4 * carried.unk4) / speed);
                p->fn_8016CD68(1, false, d);
                d = d > p->unk220 ? p->unk220 : d;
                dir *= d * speed;
                float mySpeed = sqrtf(unk654.fn_lengthSq());
                float otherSpeed = sqrtf(fn_8014DE5C(src)->unk654.fn_lengthSq());
                fn_80158108(&dir);
                Struct_80007C74 contact(0.0f, 0.0f, 0.0f);
                p->fn_8016BFE8(reinterpret_cast<Struct_800059D4*>(&contact));
                fn_8015A5C4(fn_owner(), "OnGooCollide", src, contact, along, fn_length(dir),
                            p->unk1C8);
                Struct_801506B8* rider = fn_8014DE5C(src);
                Struct_80026CAC h = src->unk58;
                fn_80157804(1, &h, &rider->unk684, mySpeed, otherSpeed);
                fn_80155CF4(false);
                unk714 = unk710;
            }
        }
    }
}

// 0x80157620
// Forgets what pushed it last
void Struct_801506B8::fn_80157620() {
    unk6AC = 0.0f;
    unk684.unk0 = lbl_804C0F60;
    unk684.unkC = lbl_804C0F60;
    if (unk684.unk18.unk0 != 0) {
        fn_8015A978("OnRingOutCollisionObjectChanged");
    }
    unk684.unk18.unk0 = 0;
    unk684.unk1C = 0;
    unk684.unk20 = 0;
    unk684.unk24 = false;
}

// 0x801576B4
// Tells the scripts it's been pushed by who
void Struct_801506B8::fn_801576B4(Struct_80021F3C* who) {
    Struct_80021F3C* last = 0;
    if (unk684.unk1C != 0) {
        last = fn_resolve(unk684.unk18);
    }
    int code = 0;
    switch (unk684.unk1C) {
    case 0:
    default:
        code = 0;
        break;
    case 2:
        code = last != 0;
        break;
    case 1:
        code = last != 0 ? 2 : 0;
        break;
    }
    if (who != 0) {
        if (last != 0) {
            fn_8015AE10(fn_owner(), "OnPinballReact", code, who, last);
        } else {
            fn_8015AB48(fn_owner(), "OnPinballReact", code, who);
        }
    }
}

// 0x801577D8
// Keeps its speed as the push
void Struct_801506B8::fn_801577D8() {
    unk684.unk0 = unk654;
    unk684.unkC = Struct_80007C74(0.0f, 0.0f, 0.0f);
}

// 0x80157804
// Remembers what pushed it
void Struct_801506B8::fn_80157804(int kind, const Struct_80026CAC* who,
                                  const Struct_801506B8_Push* push, float a, float b) {
    if (kind == 0) {
        fn_80157620();
        return;
    }
    bool sent = false;
    if (kind == 2) {
        bool mine = false;
        if (push->unk18 == fn_owner()->unk58) {
            mine = true;
        }
        if (!mine) {
            if (push->unk1C == 1) {
                if (unk684.unk1C != 1) {
                    fn_80157998(push);
                    return;
                }
                if (unk684.unk20 < push->unk20) {
                    fn_80157998(push);
                    return;
                }
            } else if (push->unk1C == 2) {
                if (unk684.unk1C == 0) {
                    fn_80157998(push);
                    return;
                }
                if (unk684.unk1C == 2) {
                    if (a < b) {
                        fn_80157998(push);
                        return;
                    }
                    sent = true;
                }
            }
        }
        if (unk684.unk1C == 1) {
            sent = true;
        }
    }
    unk6AC = 0.0f;
    unk684.unk0 = unk654;
    unk684.unkC = Struct_80007C74(0.0f, 0.0f, 0.0f);
    if (!sent) {
        unk684.unk24 = false;
        unk684.unk20 = lbl_804E6A30++;
        if (!(unk684.unk18 == *who)) {
            fn_8015A978("OnRingOutCollisionObjectChanged");
        }
        unk684.unk18 = *who;
        unk684.unk1C = kind;
    }
}

// 0x80157998
// Takes on the other rider's push
void Struct_801506B8::fn_80157998(const Struct_801506B8_Push* push) {
    if (push->unk18.unk0 != 0) {
        unk6AC = 0.0f;
        unk684.unk0 = unk654;
        if (!(unk684.unk18 == push->unk18)) {
            fn_8015A978("OnRingOutCollisionObjectChanged");
        }
        unk684.unk18 = push->unk18;
        unk684.unk1C = push->unk1C;
        unk684.unkC = Struct_80007C74(0.0f, 0.0f, 0.0f);
        unk684.unk20 = push->unk20;
        unk684.unk24 = true;
    }
}

// 0x80157A44
// Whether it has to forget the push (and after how long)
bool Struct_801506B8::fn_80157A44(float* time) {
    Struct_80007C74 pos = fn_posOf(fn_owner());
    if (fn_80150D20()->fn_8014AE5C(&pos)) {
        return false;
    }
    if (fn_80151FBC()) {
        if (time != 0) {
            *time = 3.0f;
        }
    } else if (time != 0) {
        *time = 0.25f;
    }
    return true;
}

// 0x80157B44
// Forgets the push once it's turned away from it
void Struct_801506B8::fn_80157B44(const Struct_80007C74* n) {
    if (unk684.unk1C != 0 && fn_80157BC8(n)) {
        float time = 0.0f;
        if (fn_80157A44(&time)) {
            if (unk6AC >= time) {
                fn_80157620();
            }
        } else {
            fn_80157620();
        }
    }
}

// 0x80157BC8
// Whether it's no longer going the way it was pushed
bool Struct_801506B8::fn_80157BC8(const Struct_80007C74* n) {
    // NON-MATCHING: first draft
    if (sqrtf(unk654.fn_lengthSq()) < 0.000001f) {
        return true;
    }
    if (fabsf(fn_8018D2C8(unk684.unk0.x, unk684.unk0.z, unk654.x, unk654.z)) >= 0.7853982f) {
        if (sqrtf(unk654.fn_lengthSq()) > 1.5f) {
            return true;
        }
    }
    float along = fn_dot(unk684.unk0, unk654);
    float pushed = sqrtf(unk684.unk0.fn_lengthSq());
    float speed = sqrtf(unk654.fn_lengthSq());
    if (along / pushed / speed < -0.25f) {
        return true;
    }
    if (fn_dot(*n, unk684.unk0) < 0.0f) {
        unk684.unkC += *n;
        if (fn_801580D0() < -1.35f) {
            return true;
        }
    }
    return false;
}

// 0x801580D0
// How much it's been braked, against the push
float Struct_801506B8::fn_801580D0() const {
    return fn_dot(unk684.unkC, unk684.unk0) / unk684.unk0.fn_lengthSq();
}

// 0x80158108
// Sets its speed on the floor
void Struct_801506B8::fn_80158108(const Struct_8016BE50_Pair* v) {
    unk654.x = v->unk0;
    unk654.z = v->unk4;
    fn_80158138(v);
}

// 0x80158138
// Plays the bump animation for the side it was bumped on
void Struct_801506B8::fn_80158138(const Struct_8016BE50_Pair* v) {
    // NON-MATCHING: first draft
    if (!(fn_length(*v) < 0.3f)) {
        Struct_80007C74 face = fn_facing(fn_owner());
        fn_normalize(face);
        float angle = fn_8018D2C8(face.x, face.z, -v->unk0, -v->unk4);
        float ratio = fn_length(*v) / unk630;
        float weight = lbl_804E59EC < ratio ? lbl_804E59EC : ratio;
        if (fabsf(angle) < 0.7853982f) {
            fn_801588C4(8, weight, fn_length(*v));
        } else if (fabsf(angle) >= 2.3561945f) {
            fn_801588C4(8, weight, fn_length(*v));
        } else if (angle < 0.0f) {
            fn_801588C4(10, weight, fn_length(*v));
        } else {
            fn_801588C4(9, weight, fn_length(*v));
        }
    }
}

// 0x801588C4
// Starts a bump animation, adding what's left of the one playing
void Struct_801506B8::fn_801588C4(int anim, float a, float b) {
    // NON-MATCHING: first draft
    float duration = unk39C[anim].unk0 != 0 ? unk39C[anim].unk0->unk8 : 0.0f;
    float phase = unk39C[anim].unk4 != 0 ? unk39C[anim].unk4->fn_phase() : 0.0f;
    float weight = 0.0f;
    float length = 0.0f;
    if (unk5DC.unk0 == anim) {
        float k = phase / duration;
        weight = unk5DC.unk4 * k;
        length = unk5DC.unk8 * k;
    }
    unk5DC.unk0 = anim;
    unk5DC.unk4 = fn_clamp(weight + a, lbl_804E59F0, lbl_804E59F4);
    unk5DC.unk8 = length + b;
    if (unk39C[anim].unk4 != 0) {
        unk39C[anim].unk4->fn_setPhase(0.0f);
    }
}

// 0x8015899C
// Two riders' goo has met: each is pushed back by both
void Struct_801506B8::fn_8015899C(Struct_8016B468* ballA, Struct_801506B8* other,
                                  Struct_8016B468* ballB, const Struct_800059D4& contact,
                                  float tA, float tB) {
    // NON-MATCHING: first draft
    if (ballA == 0 || other == 0 || ballB == 0) {
        return;
    }
    Struct_8016BE50_Pair mine = fn_onFloor(unk654) + ballA->fn_8016C65C(tA);
    Struct_8016BE50_Pair theirs = fn_onFloor(other->unk654) + ballB->fn_8016C65C(tB);
    Struct_8016BE50_Pair push = -mine * ballA->unk224;
    fn_80158108(&push);
    Struct_8016BE50_Pair otherPush = -theirs * ballB->unk224;
    other->fn_80158108(&otherPush);
    Struct_80021F3C* me = fn_owner();
    Struct_80021F3C* them = other->fn_owner();
    float a = fn_clamp(tA, lbl_804E59F8, lbl_804E59FC);
    float b = fn_clamp(tB, lbl_804E5A00, lbl_804E5A04);
    fn_8015B134(me, "OnStreamStreamCollide", them,
                reinterpret_cast<const Struct_80007C74&>(contact), a, b);
    fn_80157620();
    other->fn_80157620();
}

// 0x80158B80
// How far it takes to stop after t
float Struct_801506B8::fn_80158B80(float t) const {
    return t * (4.0f * unk61C);
}

// 0x80158B94
// How fast it can go
float Struct_801506B8::fn_80158B94() {
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(fn_owner()->unk28);
    return mover != 0 ? mover->fn_vt9C() : 0.0f;
}

// 0x80158BD8
// Gives the goo's numbers to the script, or takes them from it
void Struct_801506B8::fn_80158BD8(bool set) {
    Struct_8004729C* script = static_cast<Struct_8004729C*>(fn_owner()->fn_80022D64());
    Struct_8015C524* goo = fn_80152E80();
    if (script == 0 || goo == 0) {
        return;
    }
    if (set) {
        script->fn_80047570(lbl_80389280, goo->unk38);
        script->fn_80047570(lbl_8038928C, goo->unk34);
        script->fn_80047530(lbl_80389298, goo->unk40);
    } else {
        goo->fn_8015C6E4(true, script->fn_8004766C(lbl_80389280, 0.0f));
        goo->unk34 = script->fn_8004766C(lbl_8038928C, 0.0f);
        goo->unk40 = script->fn_80047610(lbl_80389298, 0);
    }
}

// 0x80158D14
// Finds the floor height under p (once)
void Struct_801506B8::fn_80158D14(const Struct_80007C74* p) const {
    if (lbl_804E5978 == 3.4028235e38f) {
        Struct_8005DF84* world = fn_owner()->unk50;
        if (world != 0) {
            Struct_800146B8* collision = world->unk58;
            Struct_80007C74 end = *p + Struct_80007C74(0.0f, -100.0f, 0.0f);
            Struct_8000A870 hit;
            if (collision->fn_80015018(p, &end, &hit, 2, 0)) {
                lbl_804E5978 = hit.unkC.y;
            }
        }
    }
}

// 0x80158DA4
// It has no properties
bool Struct_801506B8::fn_vt38(const char* name, const char* value) {
    return false;
}

// 0x80158DAC
// GL_Invalidate: takes the goo's numbers from the script again
static int fn_80158DAC(gmThread* a_thread) {
    // NON-MATCHING: first draft
    GM_CHECK_NUM_PARAMS(0);
    Struct_801506B8* part = fn_riderPart(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    part->fn_80158BD8(false);
    return GM_OK;
}

// 0x80158F14
// GL_GetGooStream: the launcher's object of its goo
static int fn_80158F14(gmThread* a_thread) {
    // NON-MATCHING: first draft
    GM_CHECK_NUM_PARAMS(0);
    Struct_801506B8* part = fn_riderPart(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    if (part->fn_80152E80() != 0) {
        Struct_8016B468* ball = part->fn_80152E80()->fn_8015C8B8();
        if (ball != 0) {
            a_thread->PushUser(static_cast<Struct_8004729C*>(
                                   ball->Struct_80023F8C::unk4->fn_80022D64())
                                   ->fn_8004724C());
            return GM_OK;
        }
    }
    return GM_EXCEPTION;
}

// 0x801590B4
// GL_RequestLinePickup: asks the table for the hook
static int fn_801590B4(gmThread* a_thread) {
    // NON-MATCHING: first draft
    GM_CHECK_NUM_PARAMS(0);
    Struct_801506B8* part = fn_riderPart(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    bool ok;
    Struct_8014AAD8* table = part->fn_80150D20();
    if (table != 0) {
        if (part->unk6B4 != 1) {
            ok = table->fn_8014BFA4(part->fn_owner()->unk58);
            if (ok) {
                part->fn_80151034(1, false);
            }
        } else {
            ok = true;
        }
    } else {
        ok = false;
    }
    a_thread->PushInt(ok);
    return GM_OK;
}

// 0x8015924C
// GL_GetVelocity
static int fn_8015924C(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    Struct_801506B8* part = fn_riderPart(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    gmVector3_Push(a_thread, &part->unk654.x);
    return GM_OK;
}

// 0x80159304
// GL_ApplyPinballImpulse: pushes it (from the given object)
static int fn_80159304(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    Struct_801506B8* part = fn_riderPart(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    if (part->unk6E4) {
        return GM_OK;
    }
    GM_CHECK_USER_PARAM(Struct_80007C74*, GM_VECTOR3, v, 0);
    GM_CHECK_USER_PARAM(Struct_80021F3C*, lbl_804E6800, o, 1);
    part->fn_8015531C(v, 1, o);
    return GM_OK;
}

// 0x8015941C
// GL_GetRingOutCollisionObject: the object it was pushed off by
static int fn_8015941C(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    Struct_801506B8* part = fn_riderPart(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    if (part->unk684.unk1C != 0) {
        Struct_80021F3C* o = fn_getObject(part->unk684.unk18);
        if (o != 0 && o->unk24 != 0) {
            a_thread->PushUser(static_cast<Struct_8004729C*>(o->unk24)->fn_8004724C());
            return GM_OK;
        }
    }
    return GM_OK;
}

// 0x80159568
// GL_ShouldRingOutAwardFullPoints
static int fn_80159568(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    Struct_801506B8* part = fn_riderPart(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    switch (part->unk684.unk1C) {
    case 2:
        a_thread->PushInt(1);
        break;
    case 1:
        a_thread->PushInt(part->unk684.unk24);
        break;
    case 0:
    default:
        return GM_EXCEPTION;
    }
    return GM_OK;
}

// 0x801596A4
// GL_SetScriptedState
static int fn_801596A4(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    Struct_801506B8* part = fn_riderPart(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_INT_PARAM(scripted, 0);
    part->fn_80151240(scripted != 0);
    return GM_OK;
}

// 0x80159788
// GL_ReturnToStartPos: walks it back to where it started (the script can wait for it)
static int fn_80159788(gmThread* a_thread) {
    Struct_801506B8* part = fn_riderPart(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(0);
    Struct_8014DBDC* o = static_cast<Struct_8014DBDC*>(part->fn_owner());
    part->unk6C8 = true;
    part->unk6B8 = o->unk88;
    part->unk6C4 = true;
    part->unk6CC = o->unk88 - fn_posOf(part->fn_owner());
    part->unk6CC.y = 0.0f;
    part->unk6D8 = o->unk94;
    part->unk6D8.y = 0.0f;
    part->unk718.fn_8006CA64("");
    a_thread->PushUser(part->unk718.fn_8006CA14());
    return GM_OK;
}

// 0x80159914
// Calls the object's script function name with f
void Struct_801506B8::fn_80159914(const char* name, float f) {
    Struct_8004729C* script = static_cast<Struct_8004729C*>(fn_owner()->unk24);
    if (script != 0) {
        if (gmCallScript::BeginObject(name, &script->unk18, script->fn_8004724C(), true)) {
            gmCallScript::Thread()->m_user = (int)fn_owner();
            gmCallScript::AddParamFloat(f);
            gmCallScript::End();
        }
    }
}

// 0x80159B8C
// Calls the object's script function name
void Struct_801506B8::fn_80159B8C(const char* name) {
    Struct_8004729C* script = static_cast<Struct_8004729C*>(fn_owner()->unk24);
    if (script != 0) {
        if (gmCallScript::BeginObject(name, &script->unk18, script->fn_8004724C(), true)) {
            gmCallScript::Thread()->m_user = (int)fn_owner();
            gmCallScript::End();
        }
    }
}

// The scripts' functions of the rider
gmFunctionEntry lbl_8039CB08[9] = {
    {"GL_RequestLinePickup", fn_801590B4},
    {"GL_Invalidate", fn_80158DAC},
    {"GL_GetGooStream", fn_80158F14},
    {"GL_GetRingOutCollisionObject", fn_8015941C},
    {"GL_ShouldRingOutAwardFullPoints", fn_80159568},
    {"GL_SetScriptedState", fn_801596A4},
    {"GL_ReturnToStartPos", fn_80159788},
    {"GL_GetVelocity", fn_8015924C},
    {"GL_ApplyPinballImpulse", fn_80159304},
};

// 0x80159DBC
// Gives the rider type's functions to the scripts
void fn_80159DBC(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(lbl_804E6800, lbl_8039CB08, 9);
}

// 0x80159DEC
// Steers it as the computer player wishes
void Struct_801506B8::fn_80159DEC(float dt) {
    // NON-MATCHING: first draft
    if (unk700 != 0) {
        unk700->fn_8016D7B4(dt);
        if (!unk6E4) {
            unk66C = unk700->unk1C;
            if (!fn_isZero(unk700->unkC)) {
                Struct_80007C74 v = unk700->unkC * dt;
                fn_8015531C(&v, 4, 0);
            }
            bool charge = unk700->unkA;
            if (unk700->unk8) {
                charge = !unk6EF ? true : false;
            }
            if (charge) {
                if (!unk6EF && unk6F4 > 0.0f) {
                    charge = false;
                } else if (unk6F0) {
                    charge = false;
                }
            }
            fn_setGooCharge(this, fn_801568F4());
            fn_801566A0(charge, dt);
            if (unk700->unk9) {
                fn_80156384(dt);
            }
        }
    }
}

// 0x8015A048
Struct_8015A048::~Struct_8015A048() {
}
