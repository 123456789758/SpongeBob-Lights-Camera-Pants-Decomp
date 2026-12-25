// Flingin' & Swingin': The anchors' part: a state machine with the states Idle, SlingshotLoad and
// SlingshotRelease that blends three animations by how long the sling has been loaded. Also what
// the list of anchors (unk_80138D50.cpp) needs of an anchor: where it is, whether a player has
// taken it, its number. The file name and the names in it are made up.
// NON-MATCHING: 6 functions
#include "game/minigames/downtown/flinginandswingin/unk_8013A62C.h"
#include "game/minigames/bonus/tetheredandweathered/unk_801257B8.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/world/unk_800604C0.h"
#include "gmCallScript.h"

// The vector's default constructor, inline here as in the original
inline Struct_80007C74::Struct_80007C74() {}

// 0x8013A62C
// The anchor's part: it starts with no anchor taken and registers its states (the first anchor makes
// them, the others share them)
Struct_8013A62C::Struct_8013A62C() : Struct_8002CE84(0, 4, 0), unk1B4() {
    // NON-MATCHING: first draft
    unk1AC = false;
    unk1B0 = -1;
    unk1B8 = 0.0f;
    unk1B4 = static_cast<Struct_80021F3C*>(0);
    Struct_80125D00_Table* table = fn_801259C0();
    Struct_80125D00_Def* def = table->fn_80125CB8("IThink_FS_ClimbingHold");
    if (def == 0) {
        def = table->fn_801259C8("IThink_FS_ClimbingHold", 0);
        typedef Struct_8013A62C Self;
        def->fn_801258C8("None", new Struct_80125D00_State("None", 0, 0, 0));
        def->fn_801258C8("Idle", new Struct_80125D00_State("Idle",
                                                           (Struct_80125D00_Begin)&Self::fn_8013B4C8, 0,
                                                           (Struct_80125D00_Step)&Self::fn_8013B4CC));
        def->fn_801258C8("SlingshotLoad",
                         new Struct_80125D00_State("SlingshotLoad",
                                                   (Struct_80125D00_Begin)&Self::fn_8013B514, 0,
                                                   (Struct_80125D00_Step)&Self::fn_8013B520));
        def->fn_801258C8("SlingshotRelease",
                         new Struct_80125D00_State("SlingshotRelease",
                                                   (Struct_80125D00_Begin)&Self::fn_8013B5E4, 0,
                                                   (Struct_80125D00_Step)&Self::fn_8013B5F0));
    } else {
        def->unk4++;
    }
    fn_80125D78(def);
    unk44.fn_8001CC78(0.1f, 0.1f);
    unk44.unk24 = reinterpret_cast<Struct_8001D32C*>(this);
    unk44.unk1C = fn_8013AE68;
    for (int i = 0; i < 3; i++) {
        unk44.fn_8001CCD4(&unk11C[i]);
    }
    unk44.fn_8001CC84();
}

// 0x8013AB8C
// Lets go of its share of the states (the last anchor's frees them)
Struct_8013A62C::~Struct_8013A62C() {
    Struct_80125D00_Table* table = fn_801259C0();
    Struct_80125D00_Def* def = table->fn_80125CB8("IThink_FS_ClimbingHold");
    if (--def->unk4 <= 0) {
        table->fn_80125BC0("IThink_FS_ClimbingHold");
    }
}

// 0x8013ACB0
// Makes the anchor's part for o
Struct_8013A62C* fn_8013ACB0(Struct_80021F3C* o, Struct_80022270* data) {
    Struct_8013A62C* part = (Struct_8013A62C*)fn_800959F4(sizeof(Struct_8013A62C), 0);
    new (part) Struct_8013A62C;
    part->fn_vt10(o);
    return part;
}

// 0x8013AD14
// Releases it
void Struct_8013A62C::fn_vt0C() {
    this->~Struct_8013A62C();
    fn_80095A24(this);
}

// 0x8013AD58
// Steps it on by dt: the state machine runs
void Struct_8013A62C::fn_vt2C(float dt) {
    fn_80125EE0(dt);
}

// 0x8013AD7C
// Switches it on: finds its number from where it is, the object that has it, takes the animations
// from its animation part and starts Idle
bool Struct_8013A62C::fn_vt14() {
    // NON-MATCHING: first draft
    Struct_8014A890* o = fn_object();
    Struct_80062440* places = o->unk50->unk5C;
    const Struct_80007C74& here = fn_8013B1EC();
    unk1B0 = places->fn_800626D4(&here, 0, -1, true);
    if (o->unk74) {
        unk1B4 = o->unk50->fn_8005E4E0(o->unk78.fn_80069074());
    }
    if (o->unk30 != 0) {
        o->unk30->unkB0 = &unk44;
        fn_machine().fn_vt0C("Idle", true, 0.0f);
    }
    return true;
}

// 0x8013AE64
void Struct_8013A62C::fn_vt18() {
}

// 0x8013AE68
// Names the animations the blender blends: the one for each of the states
void Struct_8013A62C::fn_8013AE68(void* data) {
    Struct_8013A62C* p = static_cast<Struct_8013A62C*>(data);
    p->unk11C[0].unk14 = 2;
    p->unk11C[0].unk28 = "Idle";
    p->unk11C[0].unk18 = 0.01f;
    p->unk11C[0].unk20 = 0.01f;
    p->unk11C[1].unk14 = 8;
    p->unk11C[1].unk28 = "SlingshotLoad";
    p->unk11C[1].unk18 = 0.01f;
    p->unk11C[1].unk1C = 0.01f;
    p->unk11C[2].unk14 = 8;
    p->unk11C[2].unk28 = "SlingshotRelease";
    p->unk11C[2].unk18 = 0.01f;
    p->unk11C[2].unk1C = 0.01f;
}

// 0x8013AF08
// Calls the function with that name in its object's script, giving it up to two objects
void Struct_8013A62C::fn_8013AF08(const Struct_8009A2A8& name, Struct_80021F3C* a, Struct_80021F3C* b,
                                  bool delay) {
    Struct_8004729C* script = static_cast<Struct_8004729C*>(fn_object()->unk24);
    if (gmCallScript::BeginObject(name.fn_80069074(), &script->unk18, script->fn_8004724C(), delay)) {
        if (a != 0) {
            gmCallScript::AddParamUser(static_cast<Struct_8004729C*>(a->fn_80022D64())->fn_8004724C());
        }
        if (b != 0) {
            gmCallScript::AddParamUser(static_cast<Struct_8004729C*>(b->fn_80022D64())->fn_8004724C());
        }
        gmCallScript::Thread()->m_user = (int)fn_object();
        gmCallScript::End();
    }
}

// 0x8013B1EC
// Where it is
Struct_80007C74 Struct_8013A62C::fn_8013B1EC() {
    // NON-MATCHING: first draft
    const RwMatrix* m = RwFrameGetLTM(fn_object()->unk6C);
    return Struct_80007C74(m->unk30.x, m->unk30.y, m->unk30.z);
}

// 0x8013B238
// Takes it
void Struct_8013A62C::fn_8013B238() {
    if (!unk1AC) {
        unk1AC = true;
    }
}

// 0x8013B250
// Whether it's been taken
bool Struct_8013A62C::fn_8013B250() {
    return unk1AC;
}

// 0x8013B258
// Its number
int Struct_8013A62C::fn_8013B258() {
    return unk1B0;
}

// 0x8013B260
// Goes to SlingshotLoad
void Struct_8013A62C::fn_8013B260() {
    fn_machine().fn_vt0C("SlingshotLoad", true, 0.0f);
}

// 0x8013B2C8
// Whether it's done loading: it's in SlingshotLoad and its animation's nearly over
bool Struct_8013A62C::fn_8013B2C8() {
    // NON-MATCHING: first draft
    // the state it's in (the "None" state if it hasn't one)
    Struct_80125D00_State* s = unk10;
    if (s == 0) {
        s = unk8->fn_801258F4("None");
    }
    if (fn_80125898(s, "SlingshotLoad")) {
        return false;
    }
    Struct_8001E37C* blend = unk11C[1].unk4;
    float phase = blend != 0 ? blend->fn_phase() : 0.0f;
    return phase >= 0.95f ? true : false;
}

// 0x8013B398
// Goes to SlingshotRelease
void Struct_8013A62C::fn_8013B398() {
    fn_machine().fn_vt0C("SlingshotRelease", true, 0.0f);
}

// 0x8013B400
// Goes to Idle
void Struct_8013A62C::fn_8013B400() {
    fn_machine().fn_vt0C("Idle", true, 0.0f);
}

// 0x8013B468
// Where its peg is (the bone of its model)
Struct_80007C74 Struct_8013A62C::fn_8013B468() {
    Struct_80021F3C* o = fn_object();
    return o->unk30->fn_8002B0CC(o->fn_80022E30()->fn_8002D820("obj_0010_peg_animated_2"), false);
}

// 0x8013B4C8
// Idle starts (nothing to do)
void Struct_8013A62C::fn_8013B4C8() {
}

// 0x8013B4CC
// Idle: plays its animation
void Struct_8013A62C::fn_8013B4CC(float dt) {
    unk44.fn_8001CE00(fn_object()->unk30);
    unk11C[0].unkC = 1.0f;
    unk44.fn_8001CE54();
}

// The ranges the sling's two animations are kept in
#pragma explicit_zero_data on
float lbl_804E58F0 = 0.0f;
float lbl_804E58F4 = 1.0f;
float lbl_804E58F8 = 0.0f;
float lbl_804E58FC = 1.0f;
#pragma explicit_zero_data reset

// 0x8013B514
// SlingshotLoad starts: the loading starts from nothing
void Struct_8013A62C::fn_8013B514() {
    unk1B8 = 0.0f;
}

// 0x8013B520
// SlingshotLoad: its animation goes on as far as the time loaded (up to the whole of it)
void Struct_8013A62C::fn_8013B520(float dt) {
    // NON-MATCHING: first draft
    unk1B8 += dt;
    float t = fn_clamp(unk1B8, lbl_804E58F0, lbl_804E58F4);
    unk44.fn_8001CE00(fn_object()->unk30);
    unk11C[1].unkC = 1.0f;
    unk44.fn_8001CE54();
    if (unk11C[1].unk4 != 0) {
        unk11C[1].unk4->unk2C = 0.0f;
    }
    if (unk11C[1].unk4 != 0) {
        unk11C[1].unk4->fn_setPhase(t);
    }
}

// 0x8013B5E4
// SlingshotRelease starts: the time starts from nothing
void Struct_8013A62C::fn_8013B5E4() {
    unk1B8 = 0.0f;
}

// 0x8013B5F0
// SlingshotRelease: its animation goes on as far as half the time gone (up to the whole of it)
void Struct_8013A62C::fn_8013B5F0(float dt) {
    // NON-MATCHING: first draft
    unk1B8 += dt;
    float t = fn_clamp(unk1B8 * 0.5f, lbl_804E58F8, lbl_804E58FC);
    unk44.fn_8001CE00(fn_object()->unk30);
    unk11C[2].unkC = 1.0f;
    unk44.fn_8001CE54();
    if (unk11C[2].unk4 != 0) {
        unk11C[2].unk4->unk2C = 0.0f;
    }
    if (unk11C[2].unk4 != 0) {
        unk11C[2].unk4->fn_setPhase(t);
    }
}
