// Weight & Sea: The player: it walks about with the pad (or by itself), takes a weight from the
// weight station, carries it to the lifting machine, loads it and stops the boost bar, playing the
// matching animations and telling its script what happens. The file name and the names in it are
// made up.
// NON-MATCHING: 10 functions

#include "game/minigames/goolagoon/weightandsea/unk_801A5D60.h"
#include "game/rendering/unk_8010BC20.h"
#include "game/unk_ids.h"
#include "engine/camera/unk_80023FF8.h"
#include "engine/input/unk_80029550.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/objects/parts/unk_80032EE0.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/input/unk_8006FB30.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/system/unk_80020014.h"
#include "gmCallScript.h"
#include "gmThread.h"
#include "gmMachine.h"
#include <math.h>
#include <new>

// The object's part if it's a player (0 if not)
inline Struct_801A5D60* fn_getPlayer(Struct_80021F3C* o) {
    if (o == 0) {
        return 0;
    }
    if (o->fn_vt44() != 0x5Du) {
        return 0;
    }
    return static_cast<Struct_801A5D60*>(o->unk34);
}

inline Struct_80007C74::Struct_80007C74() {}

// The vector made one long (nothing if it's no length)
inline Struct_80007C74 fn_normalized(const Struct_80007C74& v) {
    Struct_80007C74 r(0.0f, 0.0f, 0.0f);
    float len = fn_length(v);
    if (len != 0.0f) {
        r = v * (1.0f / len);
    }
    return r;
}
// Makes the vector one long (or nothing if it's no length)
inline void fn_normalize(Struct_80007C74& v) {
    float len = fn_length(v);
    if (len == 0.0f) {
        v.x = v.y = v.z = 0.0f;
    } else {
        v *= 1.0f / len;
    }
}

// Whether the button (mapped, if there's a map) has just been pressed
inline bool fn_isPressed(const Struct_80029550* pad, unsigned char button) {
    unsigned char b = pad->unkC != 0 ? pad->unkC[button] : button;
    unsigned int bit = 1 << b;
    return (pad->unk18 & bit) != 0 && (pad->unk14 & bit) == 0;
}

// How far through its animation the blend of a is (0 if it isn't playing)
inline float fn_phase(const Struct_8001C9D4& a) {
    return a.unk4 != 0 ? a.unk4->fn_phase() : 0.0f;
}

// The height paths are checked at
// unk_8018507C.cpp
extern const float lbl_804E9318;

// 0x801A5D60
Struct_801A5D60::~Struct_801A5D60() {
}

inline Struct_801A5D60::Struct_801A5D60()
    : unk3B8(1.0f),
      unk3BC(0.0f, 0.0f, 0.0f),
      unk3C8(0),
      unk3CC(-1),
      unk3D0(false),
      unk3D1(false),
      unk3EC(0),
      unk3F0(0),
      unk3F4(0),
      unk3F8(0),
      unk3FC(0),
      unk400(0),
      unk404(0.0f),
      unk408(1.0f),
      unk40C(-1.0f),
      unk410(0),
      unk414(0.0f),
      unk418(0.0f) {
    // NON-MATCHING: first draft
}

// 0x801A5DE4
// Makes the player for o
Struct_801A5D60* fn_801A5DE4(Struct_80021F3C* o, Struct_801A5D60_Data* data) {
    Struct_801A5D60* p = (Struct_801A5D60*)fn_800959F4(sizeof(Struct_801A5D60), 0);
    new (p) Struct_801A5D60;
    p->fn_vt10(o);
    p->fn_800BEBE8(data, true);
    p->fn_801A60C8(0);
    p->unk3AC = data->unkC8;
    p->unk3B0 = data->unkCC;
    p->unk3B4 = data->unkC4;
    p->unk3D4 = data->unkD0;
    p->unk3D8 = data->unkD4;
    p->unk3DC = data->unkD8;
    p->unk3E0 = data->unkDC;
    p->unk3E4 = data->unkE0;
    p->unk3E8 = data->unkE4;
    fn_801AB71C(lbl_804E6770);
    return p;
}

// 0x801A5F9C
// Releases it
void Struct_801A5D60::fn_vt0C() {
    this->~Struct_801A5D60();
    fn_80095A24(this);
}

// 0x801A5FE0
// Switches it on: finds the zones and the weight station, and tells the station about itself
bool Struct_801A5D60::fn_vt14() {
    // NON-MATCHING: first draft
    bool result = Struct_800BE874::fn_vt14();
    Struct_80021F3C* zone = fn_object()->unk50->fn_8005E4E0(unk3AC);
    if (zone != 0) {
        unk3A0.unk4 = zone;
    }
    Struct_80021F3C* zone2 = fn_object()->unk50->fn_8005E4E0(unk3B0);
    if (zone2 != 0) {
        unk3A0.unk8 = zone2;
    }
    Struct_80021F3C* station = fn_object()->unk50->fn_8005E4E0(unk3B4);
    if (station != 0) {
        unk3A0.unk0 = station;
        if (station->fn_vt44() == 0x5Fu) {
            Struct_801A23A8* part = static_cast<Struct_801A23A8*>(station->unk34);
            part->fn_801A26D8(Struct_80026CAC(fn_object()));
        }
    }
    return result;
}

// 0x801A60C8
// Changes what it's doing
void Struct_801A5D60::fn_801A60C8(int state) {
    if (state != unk39C) {
        Struct_800331EC* mover = static_cast<Struct_800331EC*>(fn_object()->unk28);
        mover->fn_vt98(0.0f);
        mover->fn_vt54(0);
        switch (unk39C) {
        case 1:
            mover->fn_vt64(0x409);
            break;
        }
        switch (state) {
        case 0:
            mover->fn_vt64(0x409);
            break;
        case 1: {
            mover->fn_vt64(0x400);
            float speed;
            if (unk41C[2].unk0 != 0) {
                speed = unk41C[2].unk0->unk14;
            } else {
                speed = 0.0f;
            }
            mover->fn_vt98(speed);
            break;
        }
        case 2:
            unk3EC = 0;
            break;
        case 3:
            unk3F0 = 0;
            break;
        case 4:
            unk3F4 = 0;
            break;
        case 5:
            unk3FC = 0;
            break;
        }
        unk39C = state;
    }
}

// 0x801A6238
// Steps it on by dt
void Struct_801A5D60::fn_vt2C(float dt) {
    switch (unk39C) {
    case 0:
        fn_801A62E8(dt);
        break;
    case 1:
        fn_801A7044(dt);
        break;
    case 2:
        fn_801A70B4(dt);
        break;
    case 3:
        fn_801A7520(dt);
        break;
    case 4:
        fn_801A7840(dt);
        break;
    case 5:
        fn_801A8094(dt);
        break;
    }
    fn_vt70(dt);
}

// 0x801A62E8
// Walking about: with the pad (or by itself), and finds what the pad's button does
void Struct_801A5D60::fn_801A62E8(float dt) {
    // NON-MATCHING: first draft
    Struct_80021F3C* o = fn_object();
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(o->unk28);
    Struct_8001DA18* anim = o->unk30;
    if (unk3CC < 0) {
        Struct_80021F3C* zoneObject = fn_getObject(unk3A0.unk4);
        if (zoneObject != 0 && zoneObject->fn_vt44() == 0x5Eu) {
            unk3CC = static_cast<Struct_8019D448*>(zoneObject->unk34)->fn_8019FAFC(o);
            if (unk3CC >= 0) {
                fn_801AA7A8("SetLifterZone", zoneObject, unk3CC);
            }
        }
    } else {
        fn_800BF8D8(&unk41C[2]);
        if (unk148 >= 0) {
            mover->fn_vt64(0x409);
            Struct_8010BFDC* view = lbl_804E6A20->fn_get(unk14C);
            Struct_80023FF8* camera = view != 0 ? view->fn_8010C1A0() : 0;
            Struct_80029550* pad = lbl_804E675C->fn_vt0C(unk148, 4);
            if (pad != 0) {
                float x = pad->fn_80029FFC(0) / 127.0f;
                float y = pad->fn_80029FFC(1) / 127.0f;
                if (camera != 0) {
                    RwMatrix* m = RwFrameGetLTM(camera->unk6C);
                    Struct_80007C74 at(m->unk20.x, 0.0f, m->unk20.z);
                    Struct_80007C74 right(m->unk0.x, 0.0f, m->unk0.z);
                    Struct_80007C74 move(0.0f, 0.0f, 0.0f);
                    fn_normalize(at);
                    move += at * -y;
                    fn_normalize(right);
                    move += right * -x;
                    move *= unk144;
                    if (unk3D0) {
                        move *= unk3B8;
                    }
                    float speed = unk68.unkD4 * fn_length(move);
                    float max = unk144 * unk68.unkD4;
                    if (speed > max) {
                        speed = max;
                    }
                    if (speed < unk144 / 10.0f) {
                        speed = 0.0f;
                    }
                    fn_normalize(move);
                    mover->fn_vt98(speed);
                    if (speed > 0.000001f) {
                        mover->fn_vt8C(&move);
                        mover->fn_vt54(1);
                    } else {
                        mover->fn_vt54(0);
                    }
                    if (fn_isPressed(pad, 0x4D)) {
                        if (unk3D0) {
                            bool drop = true;
                            Struct_80021F3C* zoneObject = fn_getObject(unk3A0.unk4);
                            if (zoneObject != 0 && zoneObject->fn_vt44() == 0x5Eu) {
                                unk3F8 =
                                    static_cast<Struct_8019D448*>(zoneObject->unk34)->fn_8019F854(o);
                                if (unk3F8 == unk3CC) {
                                    fn_801A60C8(4);
                                    drop = false;
                                }
                            }
                            if (drop) {
                                fn_801A60C8(3);
                            }
                        } else {
                            Struct_80021F3C* stationObject = fn_getObject(unk3A0.unk0);
                            if (stationObject != 0 && stationObject->fn_vt44() == 0x5Fu &&
                                static_cast<Struct_801A23A8*>(stationObject->unk34)
                                        ->fn_801A2944(o) != 0) {
                                fn_801A60C8(2);
                            }
                        }
                    }
                }
            } else {
                mover->fn_vt54(0);
            }
        } else {
            fn_801A8C48(dt);
        }
        if (!unk3D0) {
            Struct_80021F3C* zoneObject = fn_getObject(unk3A0.unk4);
            if (zoneObject != 0 && zoneObject->fn_vt44() == 0x5Eu) {
                Struct_8019D448* zone = static_cast<Struct_8019D448*>(zoneObject->unk34);
                unk400 = zone->fn_8019F854(o);
                if (unk400 == unk3CC && zone->fn_8019E90C()) {
                    fn_801A60C8(5);
                    fn_801AA2B8("OnReadyForLift");
                }
            }
        }
        Struct_80021F3C* zoneObject = fn_getObject(unk3A0.unk4);
        Struct_80021F3C* zoneObject2 = fn_getObject(unk3A0.unk8);
        if (zoneObject != 0 && zoneObject->fn_vt44() == 0x5Eu) {
            Struct_8019D448* zone = static_cast<Struct_8019D448*>(zoneObject->unk34);
            if (unk148 >= 0) {
                zone->fn_8019FE48(o, zoneObject, unk3CC);
            }
            if (unk3CC == zone->fn_8019F854(o)) {
                if (!unk3D1) {
                    fn_801AA7A8("OnEnterLifterZone", zoneObject, unk3CC);
                }
                unk3D1 = true;
            } else {
                if (unk3D1) {
                    fn_801AA7A8("OnLeaveLifterZone", zoneObject, unk3CC);
                }
                unk3D1 = false;
            }
        }
        if (unk148 >= 0 && zoneObject2 != 0 && zoneObject2->fn_vt44() == 0x5Eu) {
            static_cast<Struct_8019D448*>(zoneObject2->unk34)->fn_8019FE48(o, zoneObject, unk3CC);
        }
        unk68.fn_8001CE00(anim);
        fn_801A9FA4(mover, anim);
        unk68.fn_8001CE54();
    }
}

// 0x801A7044
// Walking by the scripts: keeps the animations matched to the movement
void Struct_801A5D60::fn_801A7044(float dt) {
    Struct_80021F3C* o = fn_object();
    Struct_8001DA18* anim = o->unk30;
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(o->unk28);
    fn_800BF8D8(&unk41C[2]);
    unk68.fn_8001CE00(anim);
    fn_801A9FA4(mover, anim);
    unk68.fn_8001CE54();
}

// 0x801A70B4
// Grabbing: faces the weight, plays the grab and takes the weight part-way through it
void Struct_801A5D60::fn_801A70B4(float dt) {
    // NON-MATCHING: first draft
    Struct_80021F3C* o = fn_object();
    Struct_8001DA18* anim = o->unk30;
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(o->unk28);
    mover->fn_vt54(0);
    mover->fn_vtB0(0.0f);
    Struct_80021F3C* stationObject = fn_getObject(unk3A0.unk0);
    Struct_801A23A8* station = 0;
    Struct_80021F3C* weight = 0;
    if (stationObject != 0 && stationObject->fn_vt44() == 0x5Fu) {
        station = static_cast<Struct_801A23A8*>(stationObject->unk34);
        weight = station->fn_801A2944(o);
    }
    if (weight != 0 && !unk3D0) {
        Struct_80007C74 to(weight->unk6C->unk10.unk30);
        if (unk148 >= 0) {
            to -= Struct_80007C74(o->unk6C->unk10.unk30);
        }
        mover->fn_vt8C(&to);
        mover->fn_vt54(2);
    }
    switch (unk3EC) {
    case 0:
        unk68.fn_8001CE00(anim);
        unk68.fn_8001D09C(0.01f);
        unk41C[11].unkC = 1.0f;
        unk68.fn_8001CE54();
        unk3EC = 1;
        break;
    case 1: {
        unk68.fn_8001CE00(anim);
        unk41C[11].unkC = 1.0f;
        unk68.fn_8001CE54();
        if (fn_phase(unk41C[11]) > unk3E0) {
            unk3EC = 2;
            if (weight != 0) {
                unk3D0 = station->fn_801A2B24(o, unk3D4, unk3D8, unk3DC, weight, &unk3C8);
                if (unk150 < 0.33f) {
                    unk3C8--;
                    if (unk3C8 < 0) {
                        unk3C8 = 0;
                    }
                } else if (unk150 > 0.66f) {
                    unk3C8++;
                    if (unk3C8 > 2) {
                        unk3C8 = 2;
                    }
                }
                unk3B8 = station->unk48[unk3C8];
                fn_801AA4E8("OnGrabWeight", weight);
                unk3BC = Struct_80007C74(o->unk6C->unk10.unk30);
                unk418 = 0.0f;
            }
        }
        break;
    }
    case 2:
        unk68.fn_8001CE00(anim);
        unk41C[11].unkC = 1.0f;
        if (fn_phase(unk41C[11]) > 0.975f) {
            unk41C[0].unkC = 1.0f;
            fn_801A60C8(0);
        }
        unk68.fn_8001CE54();
        break;
    default:
        fn_801A60C8(0);
        break;
    }
}

// 0x801A7520
// Dropping: plays the drop and lets the weight go part-way through it
void Struct_801A5D60::fn_801A7520(float dt) {
    // NON-MATCHING: first draft
    Struct_80021F3C* o = fn_object();
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(o->unk28);
    Struct_8001DA18* anim = o->unk30;
    mover->fn_vt54(0);
    mover->fn_vtB0(0.0f);
    switch (unk3F0) {
    case 0:
        unk68.fn_8001CE00(anim);
        unk68.fn_8001D09C(0.01f);
        unk41C[12].unkC = 1.0f;
        unk68.fn_8001CE54();
        unk3F0 = 1;
        break;
    case 1: {
        unk68.fn_8001CE00(anim);
        unk41C[12].unkC = 1.0f;
        unk68.fn_8001CE54();
        if (fn_phase(unk41C[12]) > unk3E4) {
            unk3F0 = 2;
            Struct_80021F3C* s = fn_getObject(unk3A0.unk0);
            if (s != 0 && s->fn_vt44() == 0x5Fu) {
                Struct_80021F3C* weight = static_cast<Struct_801A23A8*>(s->unk34)->fn_801A2E88(o);
                unk3D0 = false;
                fn_801AA4E8("OnDropWeight", weight);
            }
        }
        break;
    }
    case 2:
        unk68.fn_8001CE00(anim);
        unk41C[12].unkC = 1.0f;
        if (fn_phase(unk41C[12]) > 0.975f) {
            unk41C[0].unkC = 1.0f;
            fn_801A60C8(0);
        }
        unk68.fn_8001CE54();
        break;
    default:
        fn_801A60C8(0);
        break;
    }
}

// 0x801A7840
// Loading: walks to the machine, plays the load and puts the weight on it (or fails to)
void Struct_801A5D60::fn_801A7840(float dt) {
    // NON-MATCHING: first draft
    Struct_80021F3C* o = fn_object();
    Struct_80007C74 pos(o->unk6C->unk10.unk30);
    Struct_8001DA18* anim = o->unk30;
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(o->unk28);
    Struct_8019D448* zone = 0;
    Struct_80021F3C* zoneObject = fn_getObject(unk3A0.unk4);
    if (zoneObject != 0 && zoneObject->fn_vt44() == 0x5Eu) {
        zone = static_cast<Struct_8019D448*>(zoneObject->unk34);
        if (zone->fn_8019F854(o) == 0) {
            zone = 0;
        }
    }
    if (zone == 0) {
        fn_801A60C8(0);
    } else {
        Struct_80007C74 face;
        Struct_80007C74 stand;
        zone->fn_8019FDA4(unk3F8, &face, &stand);
        if (unk3F4 != 4) {
            Struct_80007C74 dir = face - pos;
            dir.y = 0.0f;
            mover->fn_vt118(&dir, 0);
        }
        if (unk148 >= 0) {
            stand -= pos;
        }
        switch (unk3F4) {
        case 0:
            mover->fn_vt54(0);
            mover->fn_vtB0(0.0f);
            mover->fn_vt8C(&stand);
            mover->fn_vt54(2);
            unk3F4 = 1;
            break;
        case 1:
            if (mover->fn_vt50() == 0) {
                Struct_80021F3C* weight = 0;
                Struct_80021F3C* stationObject = fn_getObject(unk3A0.unk0);
                if (stationObject != 0 && stationObject->fn_vt44() == 0x5Fu) {
                    weight = static_cast<Struct_801A23A8*>(stationObject->unk34)->fn_801A31D4(o);
                }
                if (weight != 0) {
                    unk3F4 = 2;
                    fn_801AAAA8("OnLoadWeightStart", weight, zoneObject);
                } else {
                    fn_801A60C8(0);
                }
            }
            mover->fn_vt8C(&stand);
            mover->fn_vt54(2);
            fn_801A9FA4(mover, anim);
            break;
        case 2:
            unk68.fn_8001CE00(anim);
            unk68.fn_8001D09C(0.01f);
            unk41C[13].unkC = 1.0f;
            unk68.fn_8001CE54();
            unk3F4 = 3;
            break;
        case 3:
            unk68.fn_8001CE00(anim);
            unk41C[13].unkC = 1.0f;
            unk68.fn_8001CE54();
            if (fn_phase(unk41C[13]) > unk3E8) {
                unk3F4 = 4;
                Struct_80021F3C* stationObject = fn_getObject(unk3A0.unk0);
                if (stationObject != 0 && stationObject->fn_vt44() == 0x5Fu) {
                    Struct_80021F3C* weight =
                        static_cast<Struct_801A23A8*>(stationObject->unk34)->fn_801A2E88(o);
                    unk3D0 = false;
                    if (weight != 0) {
                        Struct_80021F3C* lifter = fn_getObject(unk3A0.unk4);
                        if (lifter != 0 && lifter->fn_vt44() == 0x5Eu) {
                            Struct_8019D448* machine = static_cast<Struct_8019D448*>(lifter->unk34);
                            if (!machine->fn_801A050C(unk3F8, weight)) {
                                fn_801A60C8(0);
                                int why;
                                if (!machine->fn_801A0834(unk3F8, 'A')) {
                                    if (!machine->fn_801A0834(unk3F8, 'B')) {
                                        if (!machine->fn_801A0834(unk3F8, 'C')) {
                                            why = 0;
                                        } else {
                                            why = 3;
                                        }
                                    } else {
                                        why = 2;
                                    }
                                } else {
                                    why = 1;
                                }
                                fn_801AAE10("OnFailedLoad", weight, lifter, why);
                            } else {
                                fn_801AAAA8("OnLoadWeightEnd", weight, lifter);
                            }
                            machine->fn_801A03D8(unk3F8, weight);
                        }
                    }
                }
            }
            break;
        case 4:
            unk68.fn_8001CE00(anim);
            unk41C[13].unkC = 1.0f;
            if (fn_phase(unk41C[13]) > 0.975f) {
                unk41C[0].unkC = 1.0f;
                fn_801A60C8(0);
            }
            unk68.fn_8001CE54();
            break;
        default:
            fn_801A60C8(0);
            break;
        }
    }
}

// 0x801A8094
// Lifting: goes to the machine, plays the boost bar with the other player and tells the machine
// how hard each of them lifted
void Struct_801A5D60::fn_801A8094(float dt) {
    // NON-MATCHING: first draft
    Struct_80021F3C* o = fn_object();
    Struct_80007C74 pos(o->unk6C->unk10.unk30);
    Struct_8001DA18* anim = o->unk30;
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(o->unk28);
    Struct_8019D448* zone = 0;
    Struct_80021F3C* zoneObject = fn_getObject(unk3A0.unk4);
    if (zoneObject != 0 && zoneObject->fn_vt44() == 0x5Eu) {
        zone = static_cast<Struct_8019D448*>(zoneObject->unk34);
        if (zone->fn_8019F854(o) == 0) {
            zone = 0;
        }
    }
    if (zone == 0) {
        fn_801A60C8(0);
        return;
    }
    Struct_801A23A8* station = fn_getStation(fn_getObject(unk3A0.unk0));
    if (station == 0) {
        fn_801A60C8(0);
        return;
    }
    Struct_80007C74 face;
    Struct_80007C74 stand;
    zone->fn_8019FDA4(unk400, &face, &stand);
    Struct_80007C74 dir = face - pos;
    dir.y = 0.0f;
    mover->fn_vt118(&dir, 0);
    if (unk148 >= 0) {
        stand -= pos;
    }
    switch (unk3FC) {
    case 0:
        mover->fn_vt54(0);
        mover->fn_vtB0(0.0f);
        mover->fn_vt8C(&stand);
        mover->fn_vt54(2);
        unk3FC = 1;
        break;
    case 1:
        if (mover->fn_vt50() == 0) {
            unk3FC = 2;
        }
        mover->fn_vt8C(&stand);
        mover->fn_vt54(2);
        fn_801A9FA4(mover, anim);
        break;
    case 2: {
        unk68.fn_8001CE00(anim);
        unk41C[14].unkC = 1.0f;
        unk68.fn_8001CE54();
        Struct_80021F3C* other = station->fn_801A2704(o);
        if (other != 0) {
            Struct_801A5D60* p = static_cast<Struct_801A5D60*>(other->unk34);
            if (p->unk39C == 5 && p->unk3FC >= 2) {
                unk404 = 0.0f;
                unk408 = 1.0f;
                unk410 = 0;
                unk40C = -1.0f;
                unk3FC = 3;
                p->unk404 = 0.0f;
                p->unk408 = 1.0f;
                p->unk410 = 0;
                p->unk40C = -1.0f;
                p->unk3FC = 3;
                fn_801AA2B8("OnShowBoostBar");
                p->fn_801AA2B8("OnShowBoostBar");
                zone->fn_801A1738("OnShowBoostBar");
            }
        }
        break;
    }
    case 3: {
        unk68.fn_8001CE00(anim);
        unk41C[14].unkC = 1.0f;
        unk68.fn_8001CE54();
        float rate = fn_800BF968(0, false, unk150);
        unk404 += 2.0f * (unk408 * dt) * rate;
        if (unk404 > 1.0f) {
            if (unk410 > 1) {
                unk3FC = 4;
                unk40C = 1.0f;
            }
            unk404 = 1.0f;
            unk408 *= -1.0f;
        } else if (unk404 < 0.0f) {
            unk408 *= -1.0f;
            unk404 = 0.0f;
            unk410++;
            unk414 = fn_randRange(-0.5f, 0.5f);
            unk414 *= fn_800BF968(1, false, unk150);
            unk414 += 0.5f;
        }
        if (unk148 >= 0) {
            Struct_8010BFDC* view = lbl_804E6A20->fn_get(unk14C);
            if (view != 0) {
                view->fn_8010C1A0();
            }
            Struct_80029550* pad = lbl_804E675C->fn_vt0C(unk148, 4);
            if (pad != 0 && fn_isPressed(pad, 0x4D)) {
                unk40C = unk404;
                unk3FC = 4;
            }
        } else if (unk410 > 0 && unk404 > unk414) {
            unk40C = unk404;
            unk3FC = 4;
        }
        break;
    }
    case 4: {
        unk68.fn_8001CE00(anim);
        unk41C[14].unkC = 1.0f;
        unk68.fn_8001CE54();
        Struct_80021F3C* other = station->fn_801A2704(o);
        if (other != 0) {
            Struct_801A5D60* p = static_cast<Struct_801A5D60*>(other->unk34);
            if (p->unk40C > -0.000001f) {
                if (unk400 == 1) {
                    zone->fn_8019ED00(unk40C, p->unk40C, zone->fn_801A0C10() * 0.5f,
                                      zone->fn_801A0C10() * 0.5f);
                } else {
                    zone->fn_8019ED00(p->unk40C, unk40C, zone->fn_801A0C10() * 0.5f,
                                      zone->fn_801A0C10() * 0.5f);
                }
                unk3FC = 5;
                p->unk3FC = 5;
                fn_801AA2B8("OnHideBoostBar");
                p->fn_801AA2B8("OnHideBoostBar");
                zone->fn_801A1738("OnHideBoostBar");
            }
        }
        break;
    }
    case 5:
        unk68.fn_8001CE00(anim);
        unk68.fn_8001D09C(0.01f);
        unk41C[15].unkC = 1.0f;
        unk68.fn_8001CE54();
        unk3FC = 6;
        break;
    case 6:
        unk68.fn_8001CE00(anim);
        unk41C[15].unkC = 1.0f;
        unk68.fn_8001CE54();
        if (fn_phase(unk41C[15]) > 0.975f) {
            fn_801A60C8(0);
        }
        break;
    default:
        fn_801A60C8(0);
        break;
    }
}

// 0x801A8A40
// Names its animations (and says how each plays)
void Struct_801A5D60::fn_vt58() {
    unk41C[0].unk14 = 2;
    unk41C[0].unk28 = "Idle";
    unk41C[1].unk14 = 2;
    unk41C[1].unk28 = "Walk";
    unk41C[2].unk14 = 2;
    unk41C[2].unk28 = "Run";
    unk41C[3].unk14 = 2;
    unk41C[3].unk28 = "Turn";
    unk41C[4].unk14 = 2;
    unk41C[4].unk28 = "CarryIdle";
    unk41C[5].unk14 = 2;
    unk41C[5].unk28 = "HeavyCarryMove";
    unk41C[6].unk14 = 2;
    unk41C[6].unk28 = "HeavyCarryTurn";
    unk41C[7].unk14 = 2;
    unk41C[7].unk28 = "MediumCarryMove";
    unk41C[8].unk14 = 2;
    unk41C[8].unk28 = "MediumCarryTurn";
    unk41C[9].unk14 = 2;
    unk41C[9].unk28 = "LightCarryMove";
    unk41C[10].unk14 = 2;
    unk41C[10].unk28 = "LightCarryTurn";
    unk41C[11].unk14 = 8;
    unk41C[11].unk28 = "Grab";
    unk41C[11].unk1C = 0.25f;
    unk41C[12].unk14 = 8;
    unk41C[12].unk28 = "Drop";
    unk41C[12].unk1C = 0.25f;
    unk41C[13].unk14 = 8;
    unk41C[13].unk28 = "Load";
    unk41C[13].unk1C = 0.25f;
    unk41C[14].unk14 = 2;
    unk41C[14].unk28 = "Ready";
    unk41C[15].unk14 = 8;
    unk41C[15].unk28 = "Throw";
    unk41C[15].unk1C = 0.25f;
}

// 0x801A8C48
// The computer's player: goes to a weight and picks it up, or takes it to the machine
void Struct_801A5D60::fn_801A8C48(float dt) {
    // NON-MATCHING: first draft
    Struct_80021F3C* o = fn_object();
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(o->unk28);
    mover->fn_vt64(0x400);
    float speed = unk144;
    if (unk3D0) {
        speed *= unk3B8;
    }
    mover->fn_vt98(speed);
    fn_800C0580(mover);
    Struct_80007C74 pos(o->unk6C->unk10.unk30);
    Struct_80021F3C* zoneObject = fn_getObject(unk3A0.unk4);
    if (zoneObject != 0 && zoneObject->fn_vt44() == 0x5Eu) {
        Struct_8019D448* zone = static_cast<Struct_8019D448*>(zoneObject->unk34);
        Struct_80021F3C* stationObject = fn_getObject(unk3A0.unk0);
        if (stationObject != 0 && stationObject->fn_vt44() == 0x5Fu) {
            Struct_801A23A8* station = static_cast<Struct_801A23A8*>(stationObject->unk34);
            Struct_80021F3C* other = station->fn_801A2704(o);
            if (other != 0) {
                Struct_801A5D60* p = static_cast<Struct_801A5D60*>(other->unk34);
                if (zone->fn_801A0AE4() >= 0) {
                    if (unk3D0) {
                        fn_801A60C8(3);
                    } else if (zone->unk39C != 3 && zone->unk39C != 4) {
                        Struct_80007C74 face;
                        Struct_80007C74 stand;
                        zone->fn_8019FDA4(unk3CC, &face, &stand);
                        mover->fn_vt8C(&face);
                        mover->fn_vt54(1);
                    } else {
                        mover->fn_vt54(0);
                    }
                } else if (unk3D0) {
                    Struct_80021F3C* mine = station->fn_801A31D4(o);
                    if (mine != 0) {
                        if (p->unk148 >= 0 && zone->unk3CC[0] + zone->unk3CC[1] < 1 && p->unk3D0) {
                            Struct_80021F3C* theirs = station->fn_801A31D4(other);
                            if (theirs != 0 && zone->fn_801A12D8(theirs, p->unk3CC) != 0) {
                                unsigned char theirSide = station->fn_801A315C(theirs);
                                unsigned char side = station->fn_801A315C(mine);
                                if (theirSide != side) {
                                    Struct_80007C74 to(o->unk6C->unk10.unk30);
                                    bool moved = false;
                                    Struct_80021F3C* partner = station->fn_801A3268(theirSide, o);
                                    if (partner != 0) {
                                        to -= Struct_80007C74(partner->unk6C->unk10.unk30);
                                        if (fn_length(to) > 0.000001f) {
                                            moved = true;
                                        }
                                    } else {
                                        to -= unk3BC;
                                    }
                                    to.y = 0.0f;
                                    unk418 += dt;
                                    if (unk418 > 5.0f || fn_length(to) > 1.5f * station->unk88) {
                                        fn_801A60C8(3);
                                        return;
                                    }
                                    if (!moved) {
                                        to = fn_posOf(o);
                                        to += Struct_80007C74(o->unk6C->unk10.unk20);
                                    } else {
                                        Struct_80007C74 here(o->unk6C->unk10.unk30);
                                        fn_normalize(to);
                                        to += here;
                                    }
                                    mover->fn_vt8C(&to);
                                    mover->fn_vt54(1);
                                    return;
                                }
                            }
                        }
                        if (zone->fn_801A12D8(mine, unk3CC) == 0) {
                            Struct_80007C74 to(o->unk6C->unk10.unk30);
                            Struct_80021F3C* partner = zone->fn_801A0C58(o, other);
                            bool moved = false;
                            if (partner != 0 &&
                                station->fn_801A315C(partner) != station->fn_801A315C(mine)) {
                                to -= Struct_80007C74(partner->unk6C->unk10.unk30);
                                if (fn_length(to) > 0.000001f) {
                                    moved = true;
                                }
                            } else {
                                to -= unk3BC;
                            }
                            to.y = 0.0f;
                            unk418 += dt;
                            if (unk418 > 5.0f || fn_length(to) > 1.5f * station->unk88) {
                                fn_801A60C8(3);
                            } else {
                                if (!moved) {
                                    to = fn_posOf(o);
                                    to += Struct_80007C74(o->unk6C->unk10.unk20);
                                } else {
                                    Struct_80007C74 here(o->unk6C->unk10.unk30);
                                    fn_normalize(to);
                                    to += here;
                                }
                                mover->fn_vt8C(&to);
                                mover->fn_vt54(1);
                            }
                        } else {
                            Struct_80007C74 face;
                            Struct_80007C74 stand;
                            zone->fn_8019FDA4(unk3CC, &face, &stand);
                            mover->fn_vt8C(&face);
                            mover->fn_vt54(1);
                            if (unk3CC == zone->fn_8019F854(o)) {
                                unk3F8 = unk3CC;
                                fn_801A60C8(4);
                            }
                        }
                    } else {
                        unk3D0 = false;
                    }
                } else {
                    Struct_80021F3C* target = 0;
                    bool helping = false;
                    if (p->unk148 >= 0 && zone->unk3CC[0] + zone->unk3CC[1] < 1 && p->unk3D0) {
                        Struct_80021F3C* theirs = station->fn_801A31D4(other);
                        if (theirs != 0 && zone->fn_801A12D8(theirs, p->unk3CC) != 0) {
                            helping = true;
                            target = station->fn_801A3268(station->fn_801A315C(theirs), o);
                        }
                    }
                    if (!helping) {
                        target = zone->fn_801A1034(o, unk3CC);
                    }
                    if (target != 0) {
                        Struct_80007C74 there(target->unk6C->unk10.unk30);
                        mover->fn_vt8C(&there);
                        mover->fn_vt54(1);
                        there -= pos;
                        if (fn_length(there) < 0.75f * station->unk88) {
                            fn_801A60C8(2);
                        }
                    } else {
                        Struct_80007C74 there(other->unk6C->unk10.unk30);
                        Struct_80007C74 d(pos.x - there.x, pos.y - there.y, pos.z - there.z);
                        float range = 2.0f * unk320;
                        if (range < 1.5f) {
                            range = 1.5f;
                        }
                        if (fn_length(d) < range) {
                            there = pos + d;
                            mover->fn_vt8C(&there);
                            mover->fn_vt54(1);
                        } else {
                            mover->fn_vt8C(&there);
                            mover->fn_vt54(2);
                        }
                    }
                }
            }
        }
    }
    fn_800BFA38(mover, false, -1.0f);
}

// 0x801A9FA4
// Sets the weights of the walking (or carrying) animations from how fast it's going
void Struct_801A5D60::fn_801A9FA4(Struct_800331EC* mover, Struct_8001DA18* anim) {
    // NON-MATCHING: first draft
    float speed = fn_length(*mover->fn_vtFC());
    if (!unk3D0) {
        if (mover->fn_vt50() & 4) {
            unk41C[3].unkC = 1.0f;
        } else if (unk68.fn_8001CF74(speed, &unk41C[0], &unk41C[1])) {
            if (speed > 0.001f) {
                unk41C[1].unkC = 1.0f;
                unk41C[0].unkC = -1.0f;
                anim->fn_vt64(speed, 8);
            }
        } else if (!unk68.fn_8001CF74(speed, &unk41C[1], &unk41C[2])) {
            if (unk68.fn_8001CF74(speed, &unk41C[2], 0)) {
                anim->fn_vt64(speed, 0x10);
            }
        }
    } else {
        if (mover->fn_vt50() & 4) {
            switch (unk3C8) {
            case 0:
                unk41C[10].unkC = 1.0f;
                break;
            case 1:
                unk41C[8].unkC = 1.0f;
                break;
            default:
                unk41C[6].unkC = 1.0f;
                break;
            }
        } else if (speed > 0.001f) {
            switch (unk3C8) {
            case 0:
                unk41C[9].unkC = 1.0f;
                break;
            case 1:
                unk41C[7].unkC = 1.0f;
                break;
            default:
                unk41C[5].unkC = 1.0f;
                break;
            }
            anim->fn_vt64(speed, 8);
        } else {
            unk41C[4].unkC = 1.0f;
        }
    }
}

// Adds a script object as a parameter of the call being made (nothing if there's no script)
inline void fn_addScriptParam(Struct_8004729C* script) {
    if (script != 0) {
        gmCallScript::AddParamUser(script->fn_8004724C());
    } else {
        gmCallScript::AddParamNull();
    }
}

// 0x801AA2B8
// Tells the object's script that event happened
void Struct_801A5D60::fn_801AA2B8(const char* event) {
    Struct_8004729C* script = static_cast<Struct_8004729C*>(fn_object()->unk24);
    if (script != 0) {
        if (gmCallScript::BeginObject(event, &script->unk18, script->fn_8004724C(), true)) {
            gmCallScript::Thread()->m_user = (int)fn_object();
            gmCallScript::End();
        }
    }
}

// 0x801AA4E8
// Tells the object's script that event happened to a
void Struct_801A5D60::fn_801AA4E8(const char* event, Struct_80021F3C* a) {
    Struct_8004729C* other = static_cast<Struct_8004729C*>(a->unk24);
    Struct_8004729C* script = static_cast<Struct_8004729C*>(fn_object()->unk24);
    if (script != 0) {
        if (gmCallScript::BeginObject(event, &script->unk18, script->fn_8004724C(), true)) {
            gmCallScript::Thread()->m_user = (int)fn_object();
            fn_addScriptParam(other);
            gmCallScript::End();
        }
    }
}

// 0x801AA7A8
// The same, with a number too
void Struct_801A5D60::fn_801AA7A8(const char* event, Struct_80021F3C* a, int n) {
    Struct_8004729C* other = static_cast<Struct_8004729C*>(a->unk24);
    Struct_8004729C* script = static_cast<Struct_8004729C*>(fn_object()->unk24);
    if (script != 0) {
        if (gmCallScript::BeginObject(event, &script->unk18, script->fn_8004724C(), true)) {
            gmCallScript::Thread()->m_user = (int)fn_object();
            fn_addScriptParam(other);
            gmCallScript::AddParamInt(n);
            gmCallScript::End();
        }
    }
}

// 0x801AAAA8
// Tells the object's script that event happened to a and b
void Struct_801A5D60::fn_801AAAA8(const char* event, Struct_80021F3C* a, Struct_80021F3C* b) {
    Struct_8004729C* first = static_cast<Struct_8004729C*>(a->unk24);
    Struct_8004729C* second = static_cast<Struct_8004729C*>(b->unk24);
    Struct_8004729C* script = static_cast<Struct_8004729C*>(fn_object()->unk24);
    if (script != 0) {
        if (gmCallScript::BeginObject(event, &script->unk18, script->fn_8004724C(), true)) {
            gmCallScript::Thread()->m_user = (int)fn_object();
            fn_addScriptParam(first);
            fn_addScriptParam(second);
            gmCallScript::End();
        }
    }
}

// 0x801AAE10
// The same, with a number too
void Struct_801A5D60::fn_801AAE10(const char* event, Struct_80021F3C* a, Struct_80021F3C* b,
                                  int n) {
    Struct_8004729C* first = static_cast<Struct_8004729C*>(a->unk24);
    Struct_8004729C* second = static_cast<Struct_8004729C*>(b->unk24);
    Struct_8004729C* script = static_cast<Struct_8004729C*>(fn_object()->unk24);
    if (script != 0) {
        if (gmCallScript::BeginObject(event, &script->unk18, script->fn_8004724C(), true)) {
            gmCallScript::Thread()->m_user = (int)fn_object();
            fn_addScriptParam(first);
            fn_addScriptParam(second);
            gmCallScript::AddParamInt(n);
            gmCallScript::End();
        }
    }
}

// 0x801AB1B8
// IThink_WS_PlayerScriptedStateEnable(enable): whether the scripts walk the player
int fn_801AB1B8(gmThread* a_thread) {
    // NON-MATCHING: first draft
    GM_CHECK_NUM_PARAMS(1);
    Struct_801A5D60* player = fn_getPlayer((Struct_80021F3C*)a_thread->ThisUser_NoChecks());
    if (player == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_INT_PARAM(enable, 0);
    if (enable == 0) {
        player->fn_801A60C8(0);
    } else {
        player->fn_801A60C8(1);
    }
    return GM_OK;
}

// 0x801AB3E4
// IThink_WS_PlayerGetBoostLevel(): the boost bar's level
int fn_801AB3E4(gmThread* a_thread) {
    Struct_801A5D60* player = fn_getPlayer((Struct_80021F3C*)a_thread->ThisUser_NoChecks());
    if (player == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushFloat(player->unk404);
    return GM_OK;
}

// 0x801AB4B0
// IThink_WS_PlayerGetBoostWindow(): how wide the boost bar's window is
int fn_801AB4B0(gmThread* a_thread) {
    // NON-MATCHING: first draft
    Struct_801A5D60* player = fn_getPlayer((Struct_80021F3C*)a_thread->ThisUser_NoChecks());
    if (player == 0) {
        return GM_EXCEPTION;
    }
    Struct_80021F3C* zoneObject = fn_getObject(player->unk3A0.unk4);
    if (zoneObject != 0) {
        if (zoneObject->fn_vt44() == 0x5Eu) {
            a_thread->PushFloat(static_cast<Struct_8019D448*>(zoneObject->unk34)->fn_801A0C10() *
                                0.5f);
        } else {
            a_thread->PushFloat(0.0f);
        }
    } else {
        a_thread->PushFloat(0.0f);
    }
    return GM_OK;
}

// 0x801AB650
// IThink_WS_PlayerGetBoostCount(): how many times the boost bar has gone back
int fn_801AB650(gmThread* a_thread) {
    Struct_801A5D60* player = fn_getPlayer((Struct_80021F3C*)a_thread->ThisUser_NoChecks());
    if (player == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt(player->unk410);
    return GM_OK;
}

// The player's script functions
gmFunctionEntry lbl_8039DE3C[] = {
    {"IThink_WS_PlayerScriptedStateEnable", fn_801AB1B8},
    {"IThink_WS_PlayerGetBoostLevel", fn_801AB3E4},
    {"IThink_WS_PlayerGetBoostWindow", fn_801AB4B0},
    {"IThink_WS_PlayerGetBoostCount", fn_801AB650},
};

// 0x801AB71C
// Registers the weight-lifting player's functions
void fn_801AB71C(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(lbl_804E6800, lbl_8039DE3C, 4);
}

// 0x801AB764
// The weight-lifting player's animations (and how many)
Struct_8001C9D4* Struct_801A5D60::fn_vt54(int* count) {
    *count = 16;
    return unk41C;
}
