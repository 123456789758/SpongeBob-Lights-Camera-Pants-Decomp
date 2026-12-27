// Loot Scootin': The ingot carrier: walking with a leaning stack of gold ingots, loading them,
// losing them and putting them in the chest. The file name and the names in it are made up.

#include "game/util/unk_80104D88_Matrix.h"
#include "game/minigames/bonus/lootscootin/unk_80263950.h"
#include "game/ui/widgets/unk_80262F40.h"
#include "game/minigames/bonus/lootscootin/unk_802695B0.h"
#include "game/system/unk_800DA790.h"
#include "game/system/unk_800DA9D0.h"
#include "game/rendering/unk_8010BC20.h"
#include "game/minigames/downtown/ropeburn/unk_8018D284.h"
#include "game/util/unk_8019B028.h"
#include "game/util/unk_8019C608.h"
#include "game/util/unk_801B81FC.h"
#include "game/minigames/bonus/lootscootin/unk_8028B908.h"
#include "game/minigames/bonus/lootscootin/unk_8028FAF4.h"
#include "game/minigames/bonus/lootscootin/unk_8028BA9C.h"
#include "game/minigames/bonus/lootscootin/unk_802938FC.h"
#include "game/minigames/bonus/lootscootin/unk_802AA654.h"
#include "engine/physics/unk_80007BC8.h"
#include "engine/camera/unk_8004EB88.h"
#include "engine/math/unk_80007C74.h"
#include "engine/physics/unk_8000A5E0.h"
#include "engine/physics/unk_8000B700.h"
#include "engine/physics/unk_8000BE94.h"
#include "engine/system/unk_8002096C.h"
#include "engine/input/unk_80029550.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/objects/parts/unk_80030B20.h"
#include "engine/objects/parts/unk_80032EE0.h"
#include "engine/world/unk_8006E550.h"
#include "engine/input/unk_8006FB30.h"
#include "engine/math/unk_80093884.h"
#include "engine/memory/unk_8009597C.h"
#include "game/minigames/bonus/tetheredandweathered/unk_800FCFA0.h"
#include "gmMachine.h"
#include "gmThread.h"
#include <math.h>
#include <new>
#include <stdlib.h>
#include "engine/objects/parts/unk_800446B4.h"
#include "game/minigames/bonus/lootscootin/unk_80269060.h"
#include "gmCallScript.h"

extern "C" {
RwMatrixTag* RwMatrixOptimize(RwMatrixTag* m, const void* tolerance);
}

inline Struct_80007C74::Struct_80007C74() {}

// The particle settings' names it reads
static const char lbl_804EA900[] = "release";
static const char lbl_804EA908[] = "dust";

// Moves o's frame by m, whose flags no longer hold
static inline void fn_transformFrame(Struct_80021F3C* o, Struct_80031DC8_Matrix* m) {
    m->flags &= ~0x20000;
    RwFrameTransform(o->unk6C, m, 0);
}

// Sets out to p placed by m
inline void fn_transformPoint(Struct_80007C74* out, const Struct_80007C74& p, const RwMatrixTag& m) {
    fn_transform(out, &p, reinterpret_cast<const Struct_80007BC8*>(&m));
}

// A RenderWare vector as the engine's own type
inline const Struct_80007C74& fn_vector(const RwV3d& v) {
    return *reinterpret_cast<const Struct_80007C74*>(&v);
}

// The point halfway between a and b
inline Struct_80007C74 fn_middle(const Struct_80007C74& a, const Struct_80007C74& b) {
    return Struct_80007C74((a.x + b.x) / 2.0f, (a.y + b.y) / 2.0f, (a.z + b.z) / 2.0f);
}

inline void fn_identity(RwMatrixTag& m) {
    m.right.x = 1.0f;
    m.up.x = 0.0f;
    m.at.x = 0.0f;
    m.pos.x = 0.0f;
    m.right.y = 0.0f;
    m.up.y = 1.0f;
    m.at.y = 0.0f;
    m.pos.y = 0.0f;
    m.right.z = 0.0f;
    m.up.z = 0.0f;
    m.at.z = 1.0f;
    m.pos.z = 0.0f;
    m.pad3 = m.pad2 = m.pad1 = m.flags = 0;
}

// A turn about the z axis
inline void fn_rotationZ(RwMatrixTag& m, float angle) {
    fn_identity(m);
    float s = sinf(angle);
    float c = cosf(angle);
    m.right.x = c;
    m.right.y = s;
    m.up.y = c;
    m.up.x = -s;
}

// A turn about the y axis
inline void fn_rotationY(RwMatrixTag& m, float angle) {
    fn_identity(m);
    float s = sinf(angle);
    float c = cosf(angle);
    m.at.x = s;
    m.right.x = c;
    m.at.z = c;
    m.right.z = -s;
}

// Whether the pad's button is held, and whether it was just pressed
inline bool fn_isHeld(const Struct_80029550* pad, int button) {
    int i = pad->unkC != 0 ? pad->unkC[button] : button;
    return (pad->unk18 & (1 << i)) != 0;
}
int fn_802689DC(gmThread* a_thread);

// 0x80263950
Struct_80263950::Struct_80263950() :
    unk648(0), unk64C(false), unk684(false) {
    unk6DC = 0;
    unk714 = false;
    unk6D9 = false;
    unk6BC = -100.0f;
    unk6B0 = Struct_80007C74(0.0f, 0.0f, 0.0f);
    unk6C4 = 0.0f;
    unk6C0 = -100.0f;
    unk6C8 = 0.0f;
    unk68C = 0.0f;
    unk688 = false;
    unk6D8 = false;
    unk6E4 = 0.0f;
    unk6E8 = -1.0f;
    unk6EC = false;
    unk715 = false;
    unk6F0 = 0;
    unk6F4 = 0.0f;
    unk6F8 = 0.0f;
    unk6FC = 0.0f;
    unk700 = 0.0f;
    unk704 = 0.0f;
    unk708 = 0.0f;
    unk70C = 0.0f;
    unk710 = 0;
}

// 0x80263A90
Struct_80263950::~Struct_80263950() {
    if (unk6F0 != 0) {
        unk6F0->~Struct_802AA670();
        fn_80095A24(unk6F0);
        unk6F0 = 0;
    }
}

// 0x80263B94
Struct_80263950* fn_80263B94(Struct_80021F3C* o, Struct_80263950_Data* data) {
    Struct_80263950* part = (Struct_80263950*)fn_800959F4(sizeof(Struct_80263950), 0);
    new (part) Struct_80263950;
    part->fn_vt10(o);
    part->fn_800BEBE8(data, true);
    part->unk640 = true;
    part->unk644 = 0.0f;
    part->unk39C = 0;
    part->unk718 = data->unkC4;
    fn_80269010(lbl_804E6770);
    return part;
}

// 0x80263CEC
void Struct_80263950::fn_vt0C() {
    for (int i = 0; i < unk650.unk4; i++) {
        Struct_80021F3C* ingot = fn_getObject(unk650.unk1C[i]);
        if (ingot != 0) {
            ingot->fn_vt20();
        }
    }
    unk650.unk1C.fn_clear();
    this->~Struct_80263950();
    fn_80095A24(this);
}

// 0x80263DE4
bool Struct_80263950::fn_vt14() {
    Struct_800BE874::fn_vt14();
    Struct_800331EC* mover = fn_mover();
    unk6E4 = mover->fn_vtB4();
    unk6E8 = mover->fn_vtCC();
    if (!fn_vt48()) {
        unk6F0 = (Struct_802AA670*)fn_800959F4(sizeof(Struct_802AA670), 0);
        new (unk6F0) Struct_802AA670;
        unk6F0->fn_802AE0E8(fn_object()->unk58);
        unk6F0->fn_802AA7FC();
    }
    Struct_80030D80* collision = fn_object()->unk2C;
    if (collision != 0 && collision->unk14 != 0) {
        unk710 = collision->unk14->unk5C;
    }
    return true;
}

// 0x80263ED4
void Struct_80263950::fn_vt18() {
    Struct_800BE874::fn_vt18();
}

// Whether the animations' attachments are there
static inline bool fn_isLoaded(const Struct_8001CAB8& anims) {
    return anims.unkCC && anims.unkCD;
}

// An animation, as the keys its events are read from
static inline const Struct_8019D054& fn_keys(const Struct_8001C9D4& a) {
    return *reinterpret_cast<const Struct_8019D054*>(&a);
}

// 0x80263EF4
void Struct_80263950::fn_80263EF4() {
    if (!unk714 && fn_isLoaded(unk68)) {
        fn_keys(unk3A0[11]).fn_8019D054(lbl_804EA908, &unk6F4);
        fn_keys(unk3A0[11]).fn_8019D054(lbl_804EA900, &unk6F8);
        fn_keys(unk3A0[9]).fn_8019D054(lbl_804EA900, &unk6FC);
        fn_keys(unk3A0[10]).fn_8019D054(lbl_804EA900, &unk700);
        fn_keys(unk3A0[12]).fn_8019D054(lbl_804EA900, &unk704);
        fn_keys(unk3A0[13]).fn_8019D054(lbl_804EA900, &unk708);
        unk714 = true;
    }
}

// 0x80264048
void Struct_80263950::fn_80264048() {
    for (unsigned int i = 0; i < unk690.unk4;) {
        if (unk6A0.fn_find(unk690.unk0[i]) == -1) {
            unk690.fn_removeAt(i);
        } else {
            i++;
        }
    }
    unk6A0.fn_resize(0);
}

// 0x80264144
void Struct_80263950::fn_vt2C(float dt) {
    Struct_802695B0* arms = static_cast<Struct_802695B0*>(fn_80267EBC());
    arms->unk90 = false;
    unk6C8 += dt;
    switch (unk39C) {
    case 0:
        fn_8026435C(dt);
        break;
    case 1:
    default:
        fn_802654C0(dt);
        break;
    case 2:
        fn_80267040(dt);
        break;
    case 3:
        fn_8026737C(dt);
        break;
    case 4:
        fn_802674F8(dt);
        break;
    }
    fn_80268944(dt);
    fn_80266238();
    fn_80267EC4()->fn_8028FE64(fn_object());
    Struct_800331EC* mover = fn_mover();
    unk6B0 = *mover->fn_vtFC() + *mover->fn_vt100();
    fn_80264D20(dt, unk650.unk4 > 0 && unk39C != 2);
    if (unk6D9 && (!fn_isPlaying(11) || unk68C > unk6F4)) {
        fn_800DA790(fn_object(), "OnReleased");
        unk6D9 = false;
    }
    fn_80265464();
}

// 0x8026433C
void Struct_80263950::fn_8026433C(Struct_80021F3C* o) {
    if (o != 0) {
        unk6D4 = o->unk58;
    } else {
        unk6D4.unk0 = 0;
    }
}

// 0x8026435C
void Struct_80263950::fn_8026435C(float dt) {
    if (unk6D8 || unk684) {
        fn_mover()->fn_vt54(0);
        if (unk6D8 && unk650.unk4 > 0 && (!fn_isPlaying(11) || unk68C > unk6F8)) {
            fn_80266AF8();
        }
    } else {
        fn_8026443C(dt);
    }
    fn_80265B8C(dt);
}

// 0x8026443C
void Struct_80263950::fn_8026443C(float dt) {
    Struct_800331EC* mover = fn_mover();
    if (unk148 >= 0) {
        Struct_8010BFDC* view = fn_view(unk14C);
        Struct_80021F3C* camera = view != 0 ? view->fn_8010C1A0() : 0;
        Struct_80029550* pad = lbl_804E675C->fn_vt0C(unk148, 4);
        if (pad != 0) {
            float limit;
            float x = pad->fn_80029FFC(0) / 127.0f;
            float y = pad->fn_80029FFC(1) / 127.0f;
            if (camera != 0) {
                const RwMatrixTag* m = RwFrameGetLTM(camera->unk6C);
                Struct_80007C74 forward(m->at);
                Struct_80007C74 right(m->right);
                Struct_80007C74 move(0.0f, 0.0f, 0.0f);
                Struct_80007C74 flat;
                flat = forward;
                flat.y = 0.0f;
                fn_normalize(flat);
                flat *= -y;
                move += flat;
                flat = right;
                flat.y = 0.0f;
                fn_normalize(flat);
                flat *= -x;
                move += flat;
                float scale = fn_802686A4();
                move *= scale;
                float top = unk68.unkD4;
                float speed = top * sqrtf(move.fn_lengthSq());
                limit = scale * top;
                if (speed < limit) {
                    limit = speed;
                }
                if (limit < scale / 10.0f) {
                    limit = 0.0f;
                }
                fn_normalize(move);
                mover->fn_vt98(limit);
                if (limit > 1e-6f) {
                    mover->fn_vt8C(&move);
                    mover->fn_vt54(1);
                } else {
                    mover->fn_vt54(0);
                }
            }
            fn_80264BAC(fn_isHeld(pad, 0x76));
        } else {
            mover->fn_vt54(0);
        }
    } else {
        fn_80267B44(dt);
    }
    unk650.unkC = mover->fn_vtFC()->x;
}

// 0x80264BAC
void Struct_80263950::fn_80264BAC(bool pressed) {
    if (pressed) {
        if (unk650.unk4 > 0 && fn_80267D58()) {
            fn_80266BFC(false, 0);
        } else if (unk64C && unk650.unk4 < unk718.unk1C) {
            fn_setState(2);
        }
        unk6CC = true;
    } else {
        unk6CC = false;
    }
}

// 0x80264D20
void Struct_80263950::fn_80264D20(float dt, bool on) {
    Struct_800331EC* mover = fn_mover();
    if (unk6EC != on) {
        if (on) {
            mover->fn_vtB8(0.0f);
            mover->fn_vtD0(-1.0f);
        } else {
            mover->fn_vtB8(unk6E4);
            mover->fn_vtD0(unk6E8);
            mover->fn_vtC0(&lbl_804BFEA0);
        }
        if (unk6EC != on) {
            fn_802651A0(on);
        }
        unk6EC = on;
    }
    if (unk6EC) {
        bool turned = false;
        Struct_80031DC8_Matrix m = fn_object()->unk6C->unk10;
        Struct_80007C74 dir(0.0f, 0.0f, 1.0f);
        if (fn_801B8720(&m, &dir, 3.14159265f * (dt * unk6E4) / 180.0f)) {
            turned = true;
        }
        RwMatrixOptimize(&m, 0);
        fn_transformFrame(fn_object(), &m);
        if (turned) {
            if (mover->fn_vt50() == 1) {
                Struct_80007C74 v = mover->fn_vt88();
                const RwV3d& forward = fn_object()->unk6C->unk10.at;
                Struct_80007C74 at(forward);
                at.y = 0.0f;
                fn_normalize(at);
                if (!fn_isZero(at)) {
                    float angle = -fn_8018D2C8(at.x, at.z, v.x, v.z);
                    Struct_80104D88_Matrix rot;
                    fn_rotationY(rot.unk0, angle);
                    mover->fn_vtC0(&rot.unk0);
                }
            }
        } else {
            mover->fn_vt54(0);
        }
    }
}

// The collision part of o
static inline Struct_80030D80* fn_collisionOf(Struct_80021F3C* o) {
    return o->unk2C;
}

// 0x802651A0
void Struct_80263950::fn_802651A0(bool on) {
    Struct_80007C74 extent;
    Struct_80007C74 centre;
    extent.x = extent.y = extent.z = 0.0f;
    centre.x = centre.y = centre.z = 0.0f;
    if (on) {
        centre = Struct_80007C74(0.0f, 0.7f, 0.2f);
        extent = Struct_80007C74(0.3f, 0.7f, 0.4f);
    } else {
        centre = Struct_80007C74(0.0f, 0.7f, 0.0f);
        extent = Struct_80007C74(0.2f, 0.7f, 0.2f);
    }
    Struct_80030D80* collision = fn_collisionOf(fn_object());
    Struct_8000A5E0* box = static_cast<Struct_8000A5E0*>(collision->unk14);
    collision->fn_vt20(false);
    collision->unk8 = centre;
    box->fn_8000A684(&extent);
    box->unk58 = 0x100;
    box->unk5C = 0;
    Struct_8028FAF4* chest = fn_80267EC4();
    unsigned int i = 0;
    while (!fn_8019CD34(fn_object(), 0)) {
        Struct_80031DC8_Matrix m = fn_object()->unk6C->unk10;
        Struct_80007C74 pos(m.pos);
        fn_800FCFA0(&pos.z, 0.0f, 0.1f);
        if (fabsf(pos.x - chest->unkC4) < 1.0f || fabsf(pos.x - chest->unkC8) < 1.0f) {
            fn_800FCFA0(&pos.x, 0.0f, 0.1f);
        } else if (pos.x < 0.0f) {
            pos.x -= 0.1f;
        } else {
            pos.x += 0.1f;
        }
        m.pos.x = pos.x;
        m.pos.y = pos.y;
        m.pos.z = pos.z;
        fn_transformFrame(fn_object(), &m);
        if (++i > 3) {
            collision->fn_vt20(true);
            break;
        }
    }
    unk6DC = 1;
    fn_80265464();
}

// 0x80265464
void Struct_80263950::fn_80265464() {
    switch (unk6DC) {
    case 1:
        if (fn_8019CF28(fn_object(), 4, unk710, 0)) {
            unk6DC = 0;
        }
        break;
    }
}

// 0x802654C0
void Struct_80263950::fn_802654C0(float dt) {
    unk68.fn_8001CE00(fn_object()->unk30);
    unk3A0[0].unkC = 1.0f;
    unk68.fn_8001CE54();
}

// 0x80265508
void Struct_80263950::fn_vt58() {
    unk3A0[0].unk14 = 2;
    unk3A0[0].unk28 = "Idle";
    unk3A0[1].unk14 = 2;
    unk3A0[1].unk28 = "CarryIdle";
    unk3A0[2].unk14 = 2;
    unk3A0[2].unk28 = "LoadingIdle";
    unk3A0[3].unk14 = 2;
    unk3A0[3].unk28 = "Walk";
    unk3A0[4].unk14 = 2;
    unk3A0[4].unk28 = "SlowCarryWalk";
    unk3A0[5].unk14 = 2;
    unk3A0[5].unk28 = "FastCarryWalk";
    unk3A0[6].unk14 = 2;
    unk3A0[6].unk28 = "Run";
    unk3A0[7].unk14 = 2;
    unk3A0[7].unk28 = "SlowCarryRun";
    unk3A0[8].unk14 = 2;
    unk3A0[8].unk28 = "FastCarryRun";
    unk3A0[12].unk14 = 8;
    unk3A0[12].unk1C = 0.15f;
    unk3A0[12].unk28 = "FallLeft";
    unk3A0[13].unk14 = 8;
    unk3A0[13].unk1C = 0.15f;
    unk3A0[13].unk28 = "FallRight";
    unk3A0[11].unk14 = 8;
    unk3A0[11].unk1C = 0.15f;
    unk3A0[11].unk28 = "Shake";
    unk3A0[9].unk14 = 8;
    unk3A0[9].unk1C = 0.15f;
    unk3A0[9].unk28 = "LoadIngot";
    unk3A0[10].unk14 = 8;
    unk3A0[10].unk1C = 0.15f;
    unk3A0[10].unk28 = "UnloadIngot";
}

// The animation playing
static inline Struct_8001C9D4* fn_animOf(Struct_80263950* o) { return &o->unk3A0[o->unk680]; }

// 0x802656E0
void Struct_80263950::fn_802656E0(float dt, Struct_800331EC* mover, Struct_8001DA18* model) {
    if (unk39C == 4) {
        if (unk684) {
            Struct_8001C9D4* a = fn_animOf(this);
            if (!unk688) {
                if (a->unk4 != 0) {
                    a->unk4->fn_setPhase(0.0f);
                }
                unk688 = true;
            }
            a->unkC = 1.0f;
            if (a->unk4 != 0) {
                a->unk4->unk2C = 0.0f;
            }
            float limit = 1.0f;
            if (unk6D0.unk0 != 0) {
                Struct_80021F3C* o = fn_deref<Struct_80021F3C>(unk6D0);
                if (o != 0 && fn_80293A30(o)->unk2C == 6) {
                    limit = 0.95f;
                }
            }
            float phase = a->unk4 != 0 ? a->unk4->fn_phase() : 0.0f;
            if (phase < limit) {
                phase = fn_8019B244(a, dt, limit);
                if (a->unk4 != 0) {
                    a->fn_setSpeed(0.0f);
                }
                unk68C = phase * (a->unk0 != 0 ? a->unk0->unk8 : 0.0f);
                if (phase >= 1.0f) {
                    unk684 = false;
                }
            }
        } else {
            unk3A0[0].unkC = 1.0f;
        }
    } else {
        if (unk684) {
            float phase = 0.0f;
            Struct_8001C9D4* a = fn_animOf(this);
            if (!fn_8019B028(a, &unk688, &phase)) {
                unk68C = phase * (a->unk0 != 0 ? a->unk0->unk8 : 0.0f);
                return;
            }
            unk68C = phase * (a->unk0 != 0 ? a->unk0->unk8 : 0.0f);
            unk684 = false;
        }
        if (unk39C == 2) {
            if (unk3A0[9].unkC <= 0.0f) {
                unk3A0[2].unkC = 1.0f;
            }
        } else {
            const Struct_80007C74* v = mover->fn_vtFC();
            float speed = sqrtf(v->x * v->x + v->z * v->z);
            bool carrying = unk650.unk4 > 0;
            int carried = 8;
            if ((float)unk650.unk4 / (float)unk718.unk1C > 0.5f) {
                carried = 7;
            }
            unsigned int idle = carrying ? 1 : 0;
            int run = carrying ? carried : 6;
            if (mover->fn_vt50() & 4) {
                unk3A0[idle].unkC = 1.0f;
            } else if (!unk68.fn_8001CF74(speed, &unk3A0[idle], &unk3A0[run]) &&
                       unk68.fn_8001CF74(speed, &unk3A0[run], 0)) {
                model->fn_vt64(speed, 0x10);
            }
        }
    }
}

// The way a stack leaning by a points
static inline Struct_80007C74 fn_leanDir(float a) {
    float s = sinf(a);
    float c = cosf(a);
    return Struct_80007C74(-s, c, 0.0f);
}

// 0x80265B8C
void Struct_80263950::fn_80265B8C(float dt) {
    Struct_80007C74 pull = fn_80267EC4()->fn_8028FE0C();
    unk650.unk10 = Struct_80007C74(-pull.x, pull.y, -pull.z);
    if (fn_80268140()) {
        unk70C = 0.0f;
    } else if (unk650.unk4 > 1) {
        Struct_800331EC* mover = fn_mover();
        float angle;
        float force = unk718.unk18;
        float weight = fn_8026871C();
        weight += fn_80268114();
        force += 0.5f * weight * unk718.unk28;
        if (fn_8026868C() > 0.0f) {
            force += unk6C4;
        }
        force = fn_lesser(unk718.unk40, force);
        Struct_80007C74 up = fn_leanDir(unk650.unk8);
        up *= 3.0f;
        up.x -= unk650.unkC * dt;
        unk650.unkC = 0.0f;
        up += unk650.unk10 * force * dt;
        fn_normalize(up);
        angle = acosf(fn_clamp(fn_dot(Struct_80007C74(0.0f, 1.0f, 0.0f), up), -1.0f, 1.0f));
        if (up.x > 0.0f) {
            angle *= -1.0f;
        }
        float speed = sqrtf(mover->fn_vtFC()->fn_lengthSq());
        if (speed < 0.5f) {
            float step = (1.0f - speed / 0.5f) * (unk718.unk8 * dt);
            if (angle > 0.0f) {
                if (unk70C > 0.0f) {
                    step *= 3.0f;
                }
                unk70C = fn_clamp(unk70C - step, -unk718.unk4, unk718.unk4);
            } else {
                if (unk70C < 0.0f) {
                    step *= 3.0f;
                }
                unk70C = fn_clamp(unk70C + step, -unk718.unk4, unk718.unk4);
            }
            float turn = 0.017453292f * unk70C * dt;
            angle += turn;
        } else {
            unk70C = 0.0f;
        }
        if (fabsf(angle) > 0.78539816f) {
            angle = angle > 0.0f ? 0.78539816f : -0.78539816f;
            fn_80266BFC(true, &up);
        }
        unk650.unk8 = angle;
        float lean = sinf(angle);
        lean *= unk718.unk20 * (unk650.unk4 - 1);
        Struct_80007C74 v = fn_vector(fn_object()->unk6C->unk10.right);
        v *= -lean * dt;
        mover->fn_vt118(&v, 1);
    } else {
        unk650.unk8 = 0.0f;
        unk70C = 0.0f;
    }
    int steps = (int)(unk650.unk8 / 0.051836282f);
    if (labs(unk650.unk0 - steps) > 1) {
        fn_80269060(fn_object(), "OnStackAngleChanged", 180.0f * unk650.unk8 / 3.14159265f);
        unk650.unk0 = steps;
    }
}

// Gives the player the lean of their stack and the width of its bottom ingot
static inline void fn_setLean(Struct_802695B0* o, float angle, float width) {
    o->unk80 = angle;
    o->unk8C = width;
}

// Has the world free o (once)
static inline void fn_free(Struct_8005DF84* game, Struct_80021F3C* o) {
    Struct_80026CAC h(o);
    if (game->unk100.fn_find(h) == -1) {
        game->unk100.fn_80009A94(h);
    }
}

// 0x80266238
void Struct_80263950::fn_80266238() {
    if (unk650.unk4 <= 0) {
        Struct_802695B0* o = static_cast<Struct_802695B0*>(fn_80267EBC());
        o->unk80 = 0.0f;
        o->unk8C = 0.0f;
        return;
    }
    Struct_80007C74 at(fn_object()->unk6C->unk10.at);
    fn_normalize(at);
    Struct_80104D88_Matrix rot;
    fn_rotationZ(rot.unk0, unk650.unk8);
    Struct_80031DC8_Matrix chestM = fn_80267EC4()->fn_8029246C()->unk6C->unk10;
    fn_80094840(&chestM);
    fn_800951F8(&rot.unk0, &chestM);
    Struct_80031DC8_Matrix inverse = fn_object()->unk6C->unk10;
    fn_80094840(&inverse);
    Struct_80007C74 base = fn_8026859C();
    fn_8019BD48(&fn_object()->unk6C->unk10, &base);
    for (int i = unk650.unk4 - 1; i >= 0; i--) {
        Struct_80021F3C* ingot = fn_getObject(unk650.unk1C[i]);
        if (ingot == 0) {
            continue;
        }
        float height = i * unk718.unk24;
        Struct_80007C74 pos = base;
        if (i != 0) {
            float sq = height * height;
            Struct_80007C74 way;
            way.z = 0.0f;
            way.y = height;
            way.x = 0.35f * sq + 0.8f * height;
            way.x *= -unk650.unk8;
            if (way.fn_lengthSq() > 0.01f) {
                fn_normalize(way);
                way *= height;
                pos += way;
            }
        }
        if (at.z > 0.95f && i == unk650.unk4 - 1 && unk650.unk4 > 1) {
            Struct_80030D80* collision = ingot->unk2C;
            const Struct_80007C74* extent = collision->unk14->fn_extent();
            Struct_80007C74 point;
            fn_transformPoint(&point, pos, fn_object()->unk6C->unk10);
            point += collision->unk8;
            if (fn_object()->unk60[0]->unk30->fn_8000A5AC(&point, extent,
                                                           0)) {
                fn_802692CC(ingot, "OnFloorCollide", false, fn_object());
                fn_free(lbl_804E67C8, ingot);
                unk650.unk1C.unk4--;
                unk650.unk4--;
                continue;
            }
        }
        float share = fn_lerp(0.6f, 1.0f, (float)i / (float)unk650.unk4);
        float angle = share * (unk650.unk8 * unk718.unk14);
        Struct_80104D88_Matrix m;
        fn_rotationZ(m.unk0, angle);
        if (i == 0) {
            fn_setLean(static_cast<Struct_802695B0*>(fn_80267EBC()), angle,
                       ingot->unk2C->unk14->fn_extent()->x);
        }
        fn_8019BD48(&inverse, &pos);
        m.unk0.pos.x = pos.x;
        m.unk0.pos.y = pos.y;
        m.unk0.pos.z = pos.z;
        RwMatrixOptimize(&m.unk0, 0);
        m.unk0.flags &= ~0x20000;
        RwFrameTransform(ingot->unk6C, &m.unk0, 0);
    }
}

// 0x80266AF8
void Struct_80263950::fn_80266AF8() {
    if (unk650.unk4 > 0) {
        Struct_80007C74 p;
        const Struct_80007C74& offset = fn_8026859C();
        fn_transformPoint(&p, offset, fn_object()->unk6C->unk10);
        fn_80267EC4()->fn_80290304(fn_object(), p, unk650.unk1C);
        unk650.unk4 = 0;
        unk650.unk1C.fn_resize(0);
    }
}

// 0x80266BFC
void Struct_80263950::fn_80266BFC(bool fallen, const Struct_80007C74* dir) {
    if (unk650.unk4 > 0) {
        if (fallen) {
            if (unk6F0 != 0) {
                unk6F0->unk70++;
            }
            fn_setState(4);
            Struct_80031DC8_Matrix m = fn_object()->unk6C->unk10;
            fn_80094840(&m);
            float x = dir->x;
            float y = dir->y;
            float z = dir->z;
            Struct_80007C74 v(x, y, z);
            fn_8019BD48(&m, &v);
            if (fn_dot(Struct_80007C74(fn_object()->unk6C->unk10.right), v) < 0.0f) {
                fn_80267B24(13);
            } else {
                fn_80267B24(12);
            }
        } else {
            if (unk6F0 != 0) {
                unk6F0->unk70 = 0;
            }
            fn_setState(3);
        }
    }
}

// 0x80266F28
void Struct_80263950::fn_80266F28() {
    unk650.unk4++;
    Struct_80021F3C* ingot = fn_object()->unk50->fn_vt48(unk718.unk44, 0,
                                                         fn_object()->unk60[0]->unk2C->unk8, 0);
    if (ingot != 0) {
        ingot->unk2C->fn_vt20(false);
        fn_8019CFE0(ingot->unk28, false);
        Struct_8002CF54* child = ingot->fn_80022E30();
        fn_object()->fn_80022E30()->fn_8002D240(child, 0);
        unk650.unk1C.fn_add() = ingot;
        fn_800DA790(fn_object(), "OnIngotLoaded");
    }
}

// 0x80267040
void Struct_80263950::fn_80267040(float dt) {
    Struct_800331EC* mover = fn_mover();
    mover->fn_vtB0(0.0f);
    Struct_80007C74 way(0.0f, 0.0f, -1.0f);
    mover->fn_vt8C(&way);
    mover->fn_vt54(2);
    unk650.unk8 = 0.0f;
    switch (unk648) {
    case 0:
        if (unk650.unk4 >= unk718.unk1C) {
            fn_setState(0);
        } else {
            fn_80267890(dt);
        }
        break;
    case 1:
        if (!fn_isPlaying(9) || unk68C > unk6FC) {
            fn_80267ADC(2);
        }
        break;
    case 2:
        fn_80266F28();
        fn_80267ADC(3);
        break;
    case 3:
        if (!fn_isPlaying(9) || unk68C >= 1.0f) {
            fn_80267ADC(0);
        }
        break;
    default:
        fn_setState(0);
        break;
    }
}

// 0x8026737C
void Struct_80263950::fn_8026737C(float dt) {
    if (!fn_isPlaying(10) || unk68C > unk700) {
        fn_80267EC4()->fn_802905FC(this, unk650.unk1C);
        fn_800DA790(fn_object(), "OnIngotsReleasedToChest");
        unk650.unk1C.fn_resize(0);
        unk650.unk4 = 0;
        fn_setState(0);
    }
}

// 0x802674F8
void Struct_80263950::fn_802674F8(float dt) {
    bool release;
    bool done = false;
    if (fn_isPlaying(12)) {
        release = unk68C > unk704;
    } else if (fn_isPlaying(13)) {
        release = unk68C > unk708;
    } else {
        release = true;
        done = true;
    }
    if (release && unk650.unk4 > 0) {
        if (unk6F0 != 0) {
            unk6F0->unk70++;
        }
        if (fabsf(unk650.unk8) <= 0.62831855f) {
            fn_80266AF8();
        } else {
            Struct_80007C74 p;
            const Struct_80007C74& offset = fn_8026859C();
            fn_transformPoint(&p, offset, fn_object()->unk6C->unk10);
            fn_80267EC4()->fn_8028FFE4(fn_object(), p, unk650.unk1C);
            unk650.unk4 = 0;
            unk650.unk1C.fn_resize(0);
        }
        fn_800DA790(fn_object(), "OnIngotsDropped");
    }
    if (done) {
        fn_setState(0);
    }
}

// Whether the computer player is moving it
static inline bool fn_moving(const Struct_802AA670* ai) {
    return ai->unk4 != 1;
}

// 0x80267890
void Struct_80263950::fn_80267890(float dt) {
    bool stop = false;
    bool pressed = false;
    if (unk148 < 0) {
        unk6F0->fn_802AA90C(dt);
        stop = fn_moving(unk6F0);
        if (unk6F0->unk74 & 1) {
            pressed = true;
        }
    } else {
        Struct_80029550* pad = lbl_804E675C->fn_vt0C(unk148, 4);
        if (pad == 0) {
            return;
        }
        if (pad->fn_80029FFC(1) / 127.0f > 0.5f) {
            stop = true;
        }
        if (fn_justPressed(pad, 0x76)) {
            pressed = true;
        }
    }
    if (stop) {
        if (unk650.unk4 != 0) {
            fn_setState(0);
        }
    } else if (pressed && unk39C == 2 && unk648 != 1 && unk648 != 2) {
        fn_80267ADC(1);
    }
}

// 0x80267ADC
void Struct_80263950::fn_80267ADC(int step) {
    if (step == 1) {
        fn_80267B24(9);
    }
    unk648 = step;
}

// 0x80267B24
void Struct_80263950::fn_80267B24(int anim) {
    unk680 = anim;
    unk684 = true;
    unk688 = false;
    unk68C = 0.0f;
}

// 0x80267B44
void Struct_80263950::fn_80267B44(float dt) {
    if (unk644 <= 0.0f) {
        Struct_800331EC* mover = fn_mover();
        if (unk640) {
            fn_800C0580(mover);
        }
        fn_80267C10(dt);
        unk640 = unk6F0->fn_802AAA98();
        if (unk640) {
            fn_800BFA38(mover, false, -1.0f);
            if (unk310.unkC) {
                unk6F0->fn_802AAAD8();
            }
        }
    } else {
        unk644 -= dt;
    }
}

// 0x80267C10
void Struct_80263950::fn_80267C10(float dt) {
    Struct_800331EC* mover = fn_mover();
    unk6F0->fn_802AA90C(dt);
    float speed = unk6F0->fn_802AAA50() * fn_802686A4();
    Struct_80007C74 way = *unk6F0->fn_802AAA58();
    if (speed > 0.0f && !fn_isZero(way)) {
        mover->fn_vt98(speed);
        mover->fn_vt8C(&way);
        mover->fn_vt54(1);
    } else {
        mover->fn_vt54(0);
    }
    bool pressed = true;
    unsigned int flags = unk6F0->unk74;
    if ((flags & 1) == 0 && (flags & 2) == 0) {
        pressed = false;
    }
    fn_80264BAC(pressed);
}

// 0x80267D58
bool Struct_80263950::fn_80267D58() {
    Struct_80021F3C* zone = fn_80267EC4()->fn_80290B7C();
    Struct_80009DAC* body;
    Struct_8000BE94* trigger;
    trigger = static_cast<Struct_8000BE94*>(zone->unk2C->unk14);
    body = fn_object()->unk2C->unk14;
    return trigger->unkA4.fn_find(body) != -1;
}

// 0x80267DF4
Struct_80007C74 Struct_80263950::fn_80267DF4() {
    Struct_80007C74 pos(fn_object()->unk6C->unk10.pos);
    return pos;
}

// 0x80267E18
Struct_8028B908* Struct_80263950::fn_80267E18() {
    if (unk6E0.unk0 == 0) {
        Struct_80021F3C* o = lbl_804E67C8->fn_8005E4E0(unk718.unk58);
        if (o != 0) {
            unk6E0 = o->unk58;
        } else {
            return 0;
        }
    }
    return static_cast<Struct_8028B908*>(fn_deref<Struct_80021F3C>(unk6E0));
}

// 0x80267EBC
Struct_80021F3C* Struct_80263950::fn_80267EBC() const {
    return fn_object();
}

// 0x80267EC4
Struct_8028FAF4* Struct_80263950::fn_80267EC4() {
    return static_cast<Struct_8028B908*>(fn_80267E18())->fn_8028BA7C();
}

// 0x80267F6C
Struct_80007C74 Struct_80263950::fn_80267F6C() {
    Struct_800331EC* mover = fn_mover();
    const Struct_80007C74* carried = mover->fn_vt100();
    const Struct_80007C74* v = mover->fn_vtFC();
    return *v + *carried;
}

// 0x80268008
Struct_80007C74 Struct_80263950::fn_80268008() {
    Struct_80021F3C* zone = fn_80267EC4()->fn_80290B7C();
    float theirs = zone->unk2C->unk14->fn_extent()->z;
    float mine = fn_object()->unk2C->unk14->fn_extent()->z;
    return fn_vector(zone->unk6C->unk10.pos) +
           Struct_80007C74(0.0f, 0.0f, -(theirs - 2.0f * mine));
}

// 0x80268114
float Struct_80263950::fn_80268114() {
    return fn_800BF968(0, true, unk150);
}

// 0x80268140
bool Struct_80263950::fn_80268140() const {
    return unk39C == 2;
}

// 0x80268154
bool Struct_80263950::fn_80268154() const {
    return fn_80268140() || unk39C == 2 || unk39C != 0;
}

// 0x80268178
void Struct_80263950::fn_80268178(const Struct_80007C74* point, const char* event) {
    if (unk39C != 0 || unk39C == 2 || unk6D8) {
        return;
    }
    fn_800DA790(fn_object(), event);
    fn_setState(4);
    const RwMatrixTag& m = fn_object()->unk6C->unk10;
    Struct_80007C74 at(m.right);
    Struct_80007C74 position(m.pos);
    if (fn_dot(at, *point - position) > 0.0f) {
        fn_80267B24(13);
    } else {
        fn_80267B24(12);
    }
}

// 0x80268334
void Struct_80263950::fn_80268334(const Struct_80021F3C* from) {
    fn_80268178(&fn_vector(from->unk6C->unk10.pos), "OnDutchmanStun");
    if (unk39C == 4) {
        unk6D0 = from->unk58;
    }
}

// 0x80268394
bool Struct_80263950::fn_80268394(const Struct_80021F3C& from) {
    return false;
}

// 0x8026839C
void Struct_80263950::fn_8026839C() {
    fn_80267B24(11);
    fn_800DA790(fn_object(), "OnGrabbed");
}

// Dummy, not in the game: the linker stripped whatever used this string. What it did is unknown.
static const char* dummy() {
    return "OnBumpedByPlayer";
}

// 0x802683EC
void Struct_80263950::fn_802683EC(const Struct_80026CAC* by, float t) {
    bool was = unk6D8;
    unk6D8 = by != 0;
    if (was != unk6D8 && by == 0) {
        unk6D9 = true;
        if (unk650.unk4 > 0) {
            fn_80266AF8();
        }
    }
}

// 0x8026859C
Struct_80007C74 Struct_80263950::fn_8026859C() {
    Struct_802695B0* o = static_cast<Struct_802695B0*>(
        static_cast<Struct_80021F3C*>(fn_object()));
    int left = o->unk94;
    int right = o->unk98;
    if (left >= 0 && right >= 0) {
        Struct_80007C74 middle = fn_middle(fn_object()->unk30->fn_8002B0CC(left, true),
                                           o->unk30->fn_8002B0CC(right, true));
        return middle;
    }
    if (!unk715) {
        unk715 = true;
    }
    return Struct_80007C74(0.0f, 0.75f, 0.5f);
}

// 0x8026868C
float Struct_80263950::fn_8026868C() const {
    return unk718.unk3C - (unk6C8 - unk6C0);
}

// 0x802686A4
float Struct_80263950::fn_802686A4() {
    return unk144 * fn_800BF968(4, true, (float)unk650.unk4 / (float)unk718.unk1C);
}

// 0x8026871C
float Struct_80263950::fn_8026871C() {
    if (unk650.unk4 <= 1) {
        return 0.0f;
    }
    float a = fn_800BF968(2, true, (float)unk650.unk4 / (float)unk718.unk1C);
    float speed = sqrtf(unk6B0.fn_lengthSq());
    float b = fn_800BF968(4, true, (float)unk650.unk4 / (float)unk718.unk1C);
    float v = speed / (unk144 * b);
    float c = fn_800BF968(3, true, fn_lesser(1.0f, v));
    return 0.5f * (a + c);
}

// 0x80268944
void Struct_80263950::fn_80268944(float dt) {
    Struct_8001DA18* model = fn_object()->unk30;
    Struct_800331EC* const mover = fn_mover();
    unk68.fn_8001CE00(model);
    fn_802656E0(dt, mover, model);
    if (unk3A0[9].unk4 != 0) {
        unk3A0[9].fn_setSpeed(unk718.unk0);
    }
    unk68.fn_8001CE54();
}

// The carrier part of the thread's object (0 if it isn't a carrier)
static inline Struct_80263950* fn_getScripted(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && o->fn_vt44() == 0x82) {
        return static_cast<Struct_80263950*>(o->unk34);
    }
    return 0;
}

// 0x802689DC
// LSPlayer_SetScriptedState(scripted)
int fn_802689DC(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(scripted, 0);
    Struct_80263950* part = fn_getScripted(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    if (scripted) {
        part->fn_setState(1);
    } else {
        part->fn_setState(0);
    }
    return GM_OK;
}

// The carrier part of the thread's object (0 if it isn't a carrier)
inline Struct_80263950* fn_getCarrier(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && o->fn_vt44() == 0x82) {
        return static_cast<Struct_80263950*>(o->unk34);
    }
    return 0;
}

// 0x80268C88
// LSPlayer_EnterLoadStateZone(object, enter)
int fn_80268C88(gmThread* a_thread) {
    Struct_80263950* part = fn_getCarrier(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(2);
    GM_CHECK_USER_PARAM(Struct_80021F3C*, lbl_804E6800, o, 0);
    GM_CHECK_INT_PARAM(enter, 1);
    part->unk64C = enter > 0;
    return GM_OK;
}

// 0x80268D7C
// LSPlayer_SetUnloadZoneFlag
int fn_80268D7C(gmThread* a_thread) {
    return GM_EXCEPTION;
}

// 0x80268D84
// LSPlayer_ClearUnloadZoneFlag
int fn_80268D84(gmThread* a_thread) {
    return GM_EXCEPTION;
}

// 0x80268D8C
// LSPlayer_GetIngotCount
int fn_80268D8C(gmThread* a_thread) {
    Struct_80263950* part = fn_getCarrier(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(0);
    a_thread->PushInt(part->unk650.unk1C.unk4);
    return GM_OK;
}

// 0x80268E64
// LSPlayer_GetIngot(index)
int fn_80268E64(gmThread* a_thread) {
    Struct_80263950* part = fn_getCarrier(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(index, 0);
    if (index >= 0 && index < (int)part->unk650.unk1C.unk4) {
        Struct_80021F3C* ingot = fn_getObject(part->unk650.unk1C.unk0[index]);
        if (ingot != 0) {
            a_thread->PushUser(ingot->fn_80022D64()->fn_8004724C());
        } else {
            a_thread->PushNull();
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x80269008
// LSPlayer_SetReturnPoint
int fn_80269008(gmThread* a_thread) {
    return GM_EXCEPTION;
}

gmFunctionEntry lbl_803A0B08[] = {
    { "LSPlayer_SetScriptedState", fn_802689DC },
    { "LSPlayer_EnterLoadStateZone", fn_80268C88 },
    { "LSPlayer_SetUnloadZoneFlag", fn_80268D7C },
    { "LSPlayer_ClearUnloadZoneFlag", fn_80268D84 },
    { "LSPlayer_GetIngotCount", fn_80268D8C },
    { "LSPlayer_GetIngot", fn_80268E64 },
    { "LSPlayer_SetReturnPoint", fn_80269008 },
};

// 0x80269010
void fn_80269010(gmMachine* m) {
    m->RegisterTypeLibrary(lbl_804E6800, lbl_803A0B08,
                           sizeof(lbl_803A0B08) / sizeof(lbl_803A0B08[0]));
}
