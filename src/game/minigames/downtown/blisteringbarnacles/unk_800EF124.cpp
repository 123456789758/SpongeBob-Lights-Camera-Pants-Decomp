// Blistering Barnacles: The part that runs a character on the pulley (the bot or the player, whose
// object is in unk_800F4EB0.cpp): it has three states, 0 walks (steered by a pad or by itself) and
// watches for the plates, 1 hangs on a plate and pulls it up and down, 2 scrapes the hull. It plays
// the walk animations by how fast it goes and the pulley ones as it pulls, and tells the scripts
// about the plank it's moved or scraped. The bot goes to the barnacles in its reach, and pulls the
// plates to level them and to bring more barnacles in reach (going along with what the player
// does). Also the script function that sets the part's state, and its registering. The file name
// and the names in it are made up.
#include "game/minigames/downtown/blisteringbarnacles/unk_800EF124.h"
#include "game/minigames/downtown/blisteringbarnacles/unk_800E979C.h"
#include "game/unk_ids.h"
#include "engine/math/unk_80007C74.h"
#include "engine/input/unk_80029550.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/objects/parts/unk_80032EE0.h"
#include "game/rendering/unk_8010BC20.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/input/unk_8006FB30.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/camera/unk_80023FF8.h"
#include "engine/animation/unk_8001C9D4.h"
#include "engine/world/unk_8005C3B0.h"
#include "gmCallScript.h"
#include "gmMachine.h"
#include "gmThread.h"
#include <new>
#include <math.h>

// The controller pads' interface (unk_8002096C.cpp)
extern Struct_8006FB30* lbl_804E675C;

inline Struct_80007C74::Struct_80007C74() {}

// Whether the button was pressed this frame (and not the one before)
static inline bool fn_pressed(Struct_80029550* pad, int button) {
    unsigned char index = pad->unkC != 0 ? pad->unkC[button] : button;
    int bit = 1 << index;
    return (pad->unk18 & bit) != 0 && (pad->unk14 & bit) == 0;
}

// The object h is a handle to (0 if that's been freed)
static inline Struct_80021F3C* fn_handleObject(Struct_80026CAC h) {
    Struct_80026ADC& slot = lbl_803ABC94.unk0[h.unk0s.unk2];
    if (slot.unk4 == h.unk0s.unk0) {
        return slot.unk0;
    }
    return 0;
}

// Where o is in the world (its place is relative to its parent's, if it has one)
static inline void fn_worldPos(Struct_80021F3C* o, Struct_80007C74* pos) {
    const RwV3d& at = o->unk6C->unk10.pos;
    pos->x = at.x;
    pos->y = at.y;
    pos->z = at.z;
    Struct_8002CF54* node = o->unk3C;
    if (node != 0 && node->fn_parent() != 0) {
        *pos += Struct_80007C74(node->fn_parent()->fn_80023F9C()->unk6C->unk10.pos);
    }
}

// Sets d to x, y and z
static inline void fn_set(Struct_80007C74& d, float x, float y, float z) {
    d.x = x;
    d.y = y;
    d.z = z;
}

// d = a - b
static inline void fn_subtract(Struct_80007C74& d, const Struct_80007C74& a, const Struct_80007C74& b) {
    fn_set(d, a.x - b.x, a.y - b.y, a.z - b.z);
}

// p placed by m
static inline Struct_80007C74 fn_placed(const Struct_80007C74& p, const RwMatrixTag& m) {
    Struct_80007C74 out;
    out.x = m.pos.x + (p.x * m.right.x + p.y * m.up.x + p.z * m.at.x);
    out.y = m.pos.y + (p.x * m.right.y + p.y * m.up.y + p.z * m.at.y);
    out.z = m.pos.z + (p.x * m.right.z + p.y * m.up.z + p.z * m.at.z);
    return out;
}

// The same, into out (which may be p)
static inline void fn_place(Struct_80007C74& out, const Struct_80007C74& p, const RwMatrixTag& m) {
    float x = m.pos.x + (p.x * m.right.x + p.y * m.up.x + p.z * m.at.x);
    float y = m.pos.y + (p.x * m.right.y + p.y * m.up.y + p.z * m.at.y);
    float z = m.pos.z + (p.x * m.right.z + p.y * m.up.z + p.z * m.at.z);
    out.x = x;
    out.y = y;
    out.z = z;
}

static inline float fn_tiltOf(Struct_800E979C* a) {
    return a->unk104.unk0;
}

static inline Struct_8004729C* fn_scriptOf(Struct_80021F3C* o) {
    return o->unk24;
}

// Speeds it up, to top at most
inline void Struct_800EF1A8::fn_speedUp(Struct_800331EC* mover, const float& top, float dt) {
    if (unk3B0 < top) {
        unk3B0 += dt * mover->fn_vt9C();
        if (unk3B0 > top) {
            unk3B0 = top;
        }
    }
}

// Slows it down
inline void Struct_800EF1A8::fn_slowDown(Struct_800331EC* mover, float dt) {
    unk3B0 -= dt * mover->fn_vtA4();
    if (unk3B0 < 0.000001f) {
        unk3B0 = 0.0f;
    }
}

// Moves the object by d
inline void Struct_800EF1A8::fn_moveBy(const Struct_80007C74& d) {
    Struct_80021F3C* o = Struct_80023F8C::unk4;
    Struct_80031DC8_Matrix m = o->fn_matrix();
    Struct_80007C74 at(m.pos);
    at += d;
    m.pos.x = at.x;
    m.pos.y = at.y;
    m.pos.z = at.z;
    m.flags &= ~0x20000;
    RwFrameTransform(o->unk6C, &m, 0);
}

// Stops at pos, and turns away from the character at otherX. Gives which way that is (or, if it
// still has to turn, the point it turns to).
inline void Struct_800EF1A8::fn_faceAway(Struct_80021F3C* o, Struct_800331EC* mover,
                                         const Struct_80007C74& pos, float otherX, float dt,
                                         Struct_80007C74* dir) {
    if (unk3B0 > 0.000001f) {
        fn_slowDown(mover, dt);
    }
    *dir = Struct_80007C74(0.0f, 0.0f, 0.0f);
    if (otherX < pos.x) {
        dir->x += 1.0f;
    } else {
        dir->x -= 1.0f;
    }
    if (fn_dot(Struct_80007C74(o->unk6C->unk10.at), *dir) < 0.95f) {
        *dir += pos;
        mover->fn_vt8C(dir);
        mover->fn_vt54(2);
    }
}

// Leans the way there are more barnacles out of reach (up if there are more above)
inline void Struct_800EF1A8::fn_lean(int above, int below) {
    unk5C8.unk10 *= 0.95f;
    if (above != 0 || below != 0) {
        if (above > below) {
            unk5C8.unk10 += 0.05f;
        } else {
            unk5C8.unk10 -= 0.05f;
        }
    }
}

// 0x800EF124
Struct_800EF1A8::~Struct_800EF1A8() {
}

inline Struct_800EF1A8_Reach::Struct_800EF1A8_Reach() {
    unk0 = 0;
    unk4 = 0;
    unk8 = 0.0f;
    unkC = 0.05f;
    unk10 = 0.15f;
    unk18 = 0.0f;
    unk14 = 0.0f;
    unk1C = 0.1f;
    unk20 = 0;
    unk24 = 0.0f;
    unk28 = true;
}

inline Struct_800EF1A8_Bot::Struct_800EF1A8_Bot() {
    unk0 = 0.4f;
    unk4 = 1.2f;
    unk8 = 0.4f;
    unkC = 0.0f;
    unk10 = 0.0f;
    unk14 = 0.0f;
    unk18 = 0.0f;
    unk1C = 0.0f;
    unk20 = fn_randRange(0.0f, 6.2831855f);
    unk24 = 0;
    unk28 = false;
    unk29 = false;
}

inline Struct_800EF1A8::Struct_800EF1A8() {
    unk39C = 0;
    unk3A0 = false;
    unk3A2 = false;
    unk3A3 = false;
    unk3A4 = 0.0f;
    unk3A8 = 0.0f;
    unk5C8.unk24 = 0;
    unk3B0 = 0.0f;
    unk3B8 = false;
    unk3B9 = false;
    unk3B4 = -1;
}

// 0x800EF1A8
// Makes the character's part for o, set up from its data
Struct_800EF1A8* fn_800EF1A8(Struct_80021F3C* o, Struct_80022270* data) {
    Struct_800EF1A8_Data* d = static_cast<Struct_800EF1A8_Data*>(data);
    Struct_800EF1A8* p = (Struct_800EF1A8*)fn_800959F4(sizeof(Struct_800EF1A8), 0);
    new (p) Struct_800EF1A8;
    p->fn_vt10(o);
    // (the part's own data is read as the character's data)
    p->fn_800BEBE8(reinterpret_cast<Struct_800BEBE8_Data*>(data), true);
    RwFrame* frame = o->unk6C;
    p->unk5F4 = frame->unk10.pos.x;
    p->unk5F8 = frame->unk10.pos.y;
    p->unk5FC = frame->unk10.pos.z;
    p->unk3BC.unk0 = d->unkC4;
    p->unk3BC.unk8 = d->unkC8;
    p->unk3BC.unk10 = d->unkF0;
    p->unk3BC.unkC = d->unkEC;
    p->unk3AC = d->unkCC;
    p->unk3BC.unk14 = d->unkD0;
    p->unk3BC.unk18 = d->unkD4;
    p->unk3BC.unk1C = d->unkD8;
    p->unk3BC.unk20 = d->unkDC;
    p->unk5C8.unk0 = d->unkE0;
    p->unk5C8.unk4 = d->unkE4;
    p->unk5C8.unk8 = d->unkE8;
    if (o->unk28 != 0 && o->unk28->fn_vt4C() == 3) {
        o->unk28->fn_vt64(0x409);
    }
    fn_800F4E5C(lbl_804E6770);
    return p;
}

// 0x800EF448
// Releases it
void Struct_800EF1A8::fn_vt0C() {
    this->~Struct_800EF1A8();
    fn_80095A24(this);
}

// 0x800EF48C
// Switches it on: finds the apparatus's object (and tells it about the object)
bool Struct_800EF1A8::fn_vt14() {
    Struct_800BE874::fn_vt14();
    Struct_80021F3C* apparatus = fn_object()->unk50->fn_8005E4E0(unk3BC.unk0);
    if (apparatus != 0) {
        unk3BC.unk4 = apparatus;
        if (apparatus->fn_vt44() == 0x34) {
            static_cast<Struct_800E979C*>(apparatus->unk34)->fn_800EA28C(fn_object());
        }
    }
    return true;
}

// 0x800EF510
// Goes to a state, setting the mover up for it
void Struct_800EF1A8::fn_800EF510(int state) {
    if (state == unk39C) {
        return;
    }
    switch (unk39C) {
    case 0:
        unk3A2 = false;
        unk3A3 = false;
        break;
    case 1: {
        Struct_800331EC* mover = static_cast<Struct_800331EC*>(fn_object()->unk28);
        mover->fn_vt64(0x409);
        mover->fn_vt98(0.0f);
        mover->fn_vt54(0);
        mover->fn_vtDC(unk3AC);
        break;
    }
    case 2: {
        Struct_800331EC* mover = static_cast<Struct_800331EC*>(fn_object()->unk28);
        mover->fn_vt64(0x409);
        mover->fn_vt98(0.0f);
        mover->fn_vt54(0);
        break;
    }
    }
    switch (state) {
    case 0:
        break;
    case 1: {
        Struct_800331EC* mover = static_cast<Struct_800331EC*>(fn_object()->unk28);
        mover->fn_vt64(0x400);
        mover->fn_vt98(unk3E8[2].unk0 != 0 ? unk3E8[2].unk0->unk14 : 0.0f);
        mover->fn_vt54(0);
        mover->fn_vtDC(1.0f);
        break;
    }
    case 2: {
        Struct_800331EC* mover = static_cast<Struct_800331EC*>(fn_object()->unk28);
        mover->fn_vt64(0x400);
        mover->fn_vt98(unk3E8[2].unk0 != 0 ? unk3E8[2].unk0->unk14 : 0.0f);
        mover->fn_vt54(0);
        mover->fn_vtDC(1.0f);
        unk3BC.unk24 = unk3E8[9].unk0 != 0 ? unk3E8[9].unk0->unk8 : 0.0f;
        unk3BC.unk28 = true;
        break;
    }
    }
    unk39C = state;
}

// 0x800EF788
// Steps it on by dt: the state's step, then the part that puts the object where its animation
// leaves it, then the base's
void Struct_800EF1A8::fn_vt2C(float dt) {
    switch (unk39C) {
    case 0:
        fn_800EF824(dt);
        break;
    case 1:
    default:
        fn_800F0CDC(dt);
        break;
    case 2:
        fn_800F0D44(dt);
        break;
    }
    fn_800F39BC(dt);
    fn_vt70(dt);
}

// v scaled and moved (a wave of -1 to 1 into another range)
static inline float fn_range(float v, float scale, float offset) {
    return v * scale + offset;
}

// 0x800EF824
// Steps state 0 on (walking): the pad's stick moves it relative to the camera, speeding up and
// slowing down, and at a plate's rope it pulls the plate up and down (as the bot does by itself).
// It calls its script when it starts to move a plank up or down.
void Struct_800EF1A8::fn_800EF824(float dt) {
    Struct_80021F3C* o = fn_object();
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(o->unk28);
    Struct_8001DA18* anim = o->unk30;
    fn_800BF8D8(&unk3E8[2]);
    bool wasUp = unk3A2;
    bool wasPulling = wasUp | unk3A3;
    unk3A2 = false;
    unk3A3 = false;
    bool wasMoving = unk3B9;
    unk3B9 = false;
    if (mover != 0) {
        mover->fn_vtDC(unk3AC);
    }
    if (unk148 >= 0) {
        // Steered by a pad
        Struct_8010D524* views = lbl_804E6A20;
        Struct_8010BFDC* drawer = views->fn_get(unk14C);
        Struct_80023FF8* camera = drawer != 0 ? drawer->fn_8010C1A0() : 0;
        Struct_80029550* pad = lbl_804E675C->fn_vt0C(unk148, 4);
        if (pad != 0) {
            float side = pad->fn_80029FFC(0) / 127.0f;
            float forward = pad->fn_80029FFC(1) / 127.0f;
            if (camera != 0) {
                // Walks the way the stick points, as the camera sees it
                RwMatrixTag* ltm = RwFrameGetLTM(camera->unk6C);
                Struct_80007C74 at(ltm->at);
                Struct_80007C74 right(ltm->right);
                Struct_80007C74 dir(0.0f, 0.0f, 0.0f);
                Struct_80007C74 flat = at;
                flat.y = 0.0f;
                fn_normalize(flat);
                flat *= -forward;
                dir += flat;
                flat = right;
                flat.y = 0.0f;
                fn_normalize(flat);
                flat *= -side;
                dir += flat;
                dir *= unk144;
                float scale = unk68.unkD4;
                dir.z = 0.0f;
                float speed = scale * sqrtf(dir.fn_lengthSq());
                float top = unk144 * scale;
                if (speed > top) {
                    speed = top;
                }
                if (speed < unk144 / 10.0f) {
                    speed = 0.0f;
                }
                fn_normalize(dir);
                if (speed > 0.000001f) {
                    mover->fn_vt8C(&dir);
                    mover->fn_vt54(2);
                    fn_speedUp(mover, speed, dt);
                } else if (unk3B0 > 0.000001f) {
                    fn_slowDown(mover, dt);
                } else {
                    // Standing still, it faces the hull
                    dir.x = 0.0f;
                    dir.y = 0.0f;
                    dir.z = 1.0f;
                    mover->fn_vt8C(&dir);
                    mover->fn_vt54(2);
                }
            }
            // At a plate it takes hold of it, until the stick points away from it (further when it
            // was pulling already) or the scrape button is pressed
            bool hold = false;
            if (unk3A0) {
                float limit = -unk3BC.unkC;
                if (wasPulling) {
                    limit = unk3BC.unk10;
                }
                if (unk3A1) {
                    if (side > -limit && !fn_pressed(pad, 0x2F)) {
                        hold = true;
                    }
                } else if (side < limit && !fn_pressed(pad, 0x2F)) {
                    hold = true;
                }
            }
            if (hold) {
                if (unk3A0) {
                    bool moved = false;
                    Struct_80021F3C* apparatus = fn_getObject(unk3BC.unk4);
                    if (fabsf(forward) < 0.1f) {
                        forward = 0.0f;
                    } else {
                        unk3B9 = true;
                    }
                    // Changing direction counts as starting again
                    if (forward > 0.000001f) {
                        if (wasUp) {
                            wasMoving = false;
                        }
                    } else if (forward < -0.000001f) {
                        if (!wasUp) {
                            wasMoving = false;
                        }
                    }
                    if (apparatus != 0 && apparatus->fn_vt44() == 0x34) {
                        Struct_800E979C* a = static_cast<Struct_800E979C*>(apparatus->unk34);
                        if (unk3A1) {
                            moved = a->fn_800EAEEC(unk40.fn_80069074(), forward, dt);
                        } else {
                            moved = a->fn_800EADF0(unk40.fn_80069074(), forward, dt);
                        }
                    }
                    if (forward > 0.0f) {
                        unk3A3 = true;
                    } else {
                        unk3A2 = true;
                    }
                    if (moved) {
                        unk3A4 = fabsf(forward);
                        unk3A8 = unk3A4;
                        if (!wasMoving && unk3B9) {
                            if (unk3A2) {
                                Struct_8004729C* script = o->unk24;
                                if (script != 0 &&
                                    gmCallScript::BeginObject("OnMovePlankUp", &script->unk18,
                                                              script->fn_8004724C(), true)) {
                                    gmCallScript::Thread()->m_user = (int)o;
                                    gmCallScript::End();
                                }
                            } else {
                                Struct_8004729C* script = o->unk24;
                                if (script != 0 &&
                                    gmCallScript::BeginObject("OnMovePlankDown", &script->unk18,
                                                              script->fn_8004724C(), true)) {
                                    gmCallScript::Thread()->m_user = (int)o;
                                    gmCallScript::End();
                                }
                            }
                        }
                    } else {
                        unk3A4 = 0.0f;
                    }
                    // Stops, facing the plate
                    Struct_80007C74 facing(1.0f, 0.0f, 0.0f);
                    if (unk3A1) {
                        facing.x = -1.0f;
                    }
                    mover->fn_vt8C(&facing);
                    mover->fn_vt54(2);
                    fn_slowDown(mover, dt);
                }
            } else if (fn_pressed(pad, 0x2F)) {
                fn_800EF510(2);
            }
        } else {
            mover->fn_vt54(0);
        }
        unk68.fn_8001CE00(anim);
        fn_800F37B4(mover, anim);
        unk68.fn_8001CE54();
        return;
    }
    // A bot: it chooses what to do, and pulls in waves (the less skilled, the more they show)
    unk5C8.unk20 += dt;
    unk5C8.unk20 = fmod(unk5C8.unk20, 6.2831855f);
    fn_800F14AC(dt);
    if (unk3A2 || unk3A3) {
        bool moved = false;
        float skill = unk150;
        float wave = cos(unk5C8.unk20);
        float strength = 1.0f - fn_range(wave, 0.5f, 0.5f) * fn_800BF968(4, false, skill);
        Struct_80021F3C* apparatus = fn_getObject(unk3BC.unk4);
        if (apparatus != 0 && apparatus->fn_vt44() == 0x34) {
            Struct_800E979C* a = static_cast<Struct_800E979C*>(apparatus->unk34);
            if (unk3A1) {
                moved = a->fn_800EAEEC(unk40.fn_80069074(), unk3A4 * strength, dt);
            } else {
                moved = a->fn_800EADF0(unk40.fn_80069074(), unk3A4 * strength, dt);
            }
        }
        if (moved) {
            unk3A4 = fabsf(unk3A4);
            if (unk3A4 > 0.000001f) {
                unk3B9 = true;
            }
            if (!wasMoving && unk3B9) {
                if (unk3A2) {
                    Struct_8004729C* script = o->unk24;
                    if (script != 0 &&
                        gmCallScript::BeginObject("OnMovePlankUp", &script->unk18,
                                                  script->fn_8004724C(), true)) {
                        gmCallScript::Thread()->m_user = (int)o;
                        gmCallScript::End();
                    }
                } else {
                    Struct_8004729C* script = o->unk24;
                    if (script != 0 &&
                        gmCallScript::BeginObject("OnMovePlankDown", &script->unk18,
                                                  script->fn_8004724C(), true)) {
                        gmCallScript::Thread()->m_user = (int)o;
                        gmCallScript::End();
                    }
                }
            }
        } else {
            unk3A4 = 0.0f;
        }
    }
    unk68.fn_8001CE00(anim);
    fn_800F37B4(mover, anim);
    unk68.fn_8001CE54();
}

// 0x800F0CDC
// Steps state 1 on (hanging on a plate): plays the pulley animations
void Struct_800EF1A8::fn_800F0CDC(float dt) {
    Struct_80021F3C* o = fn_object();
    Struct_8001DA18* anim = o->unk30;
    Struct_80031DC8* mover = o->unk28;
    unk68.fn_8001CE00(anim);
    fn_800F37B4(mover, anim);
    unk68.fn_8001CE54();
}

// 0x800F0D44
// Steps state 2 on (scraping the hull): keeps the mover at the character, counts the scrape's time
// down, and when the pad's button is pressed (or the bot decides to) starts the scrape again;
// every scrape tells the apparatus where it hit and calls the script's OnScraping
void Struct_800EF1A8::fn_800F0D44(float dt) {
    Struct_80021F3C* o = fn_object();
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(o->unk28);
    Struct_8001DA18* anim = o->unk30;
    unk3BC.unk24 -= dt;
    Struct_80007C74 point(o->unk6C->unk10.pos);
    point.z += 10.0f;
    mover->fn_vt8C(&point);
    mover->fn_vt54(2);
    unk3B0 = unk3B0 - dt * mover->fn_vtA4();
    if (unk3B0 < 0.000001f) {
        unk3B0 = 0.0f;
    }
    if (unk148 >= 0) {
        Struct_80029550* pad = lbl_804E675C->fn_vt0C(unk148, 4);
        if (pad != 0 && fn_pressed(pad, 0x2F)) {
            unk3BC.unk24 = unk3E8[9].unk0 != 0 ? unk3E8[9].unk0->unk8 : 0.0f;
            unk3BC.unk28 = true;
        }
    } else {
        unk5C8.unkC += dt;
        float scrape = 1.0f - fn_800BF968(1, false, unk150);
        float length = unk3E8[9].unk0 != 0 ? unk3E8[9].unk0->unk8 : 0.0f;
        scrape *= length;
        if (unk5C8.unkC > scrape) {
            Struct_80021F3C* follow = fn_getObject(unk5C8.unk24);
            if (follow != 0) {
                Struct_80007C74 pos(o->unk6C->unk10.pos);
                Struct_80007C74 at(follow->unk6C->unk10.pos);
                at.x += unk5C8.unk8;
                if (fabsf(at.x - pos.x) > 0.5f * unk3BC.unk1C) {
                    fn_800EF510(0);
                } else {
                    float dy = at.y - pos.y;
                    if (dy < unk5C8.unk0 || dy > unk5C8.unk4) {
                        fn_800EF510(0);
                    }
                }
            } else {
                fn_800EF510(0);
            }
            unk3BC.unk24 = unk3E8[9].unk0 != 0 ? unk3E8[9].unk0->unk8 : 0.0f;
            unk3BC.unk28 = true;
            unk5C8.unkC = 0.0f;
        }
    }
    unk68.fn_8001CE00(anim);
    unk3E8[9].unkC = 1.0f;
    unk68.fn_8001CE54();
    if (unk3BC.unk24 < 0.0f) {
        fn_800EF510(0);
    }
    if (unk3BC.unk28) {
        unk3BC.unk28 = false;
        Struct_8002CF54* tree = o->fn_80022E30();
        point = o->unk6C->unk10.pos;
        if (tree != 0) {
            int bone = tree->fn_8002D820(unk3BC.unk20);
            if (bone >= 0 && anim != 0) {
                point = anim->fn_8002B0CC(bone, false);
            }
        }
        point.x += unk3BC.unk14;
        point.y += unk3BC.unk18;
        Struct_80021F3C* apparatus = fn_getObject(unk3BC.unk4);
        if (apparatus != 0 && apparatus->fn_vt44() == 0x34) {
            Struct_800E979C* a = static_cast<Struct_800E979C*>(apparatus->unk34);
            a->fn_800ED598(&point, o, unk3BC.unk1C, fn_800BF968(0, false, unk150));
            Struct_8004729C* script = o->unk24;
            if (script != 0 &&
                gmCallScript::BeginObject("OnScraping", &script->unk18,
                                          script->fn_8004724C(), true)) {
                gmCallScript::Thread()->m_user = (int)o;
                gmCallScript::End();
            }
        }
    }
}

// 0x800F136C
// Names the animations it plays
void Struct_800EF1A8::fn_vt58() {
    unk3E8[0].unk14 = 2;
    unk3E8[0].unk28 = "Idle";
    unk3E8[1].unk14 = 2;
    unk3E8[1].unk28 = "Walk";
    unk3E8[2].unk14 = 2;
    unk3E8[2].unk28 = "Run";
    unk3E8[3].unk14 = 2;
    unk3E8[3].unk28 = "Turn";
    unk3E8[4].unk14 = 2;
    unk3E8[4].unk28 = "Jump";
    unk3E8[5].unk14 = 2;
    unk3E8[5].unk28 = "PulleyLeftUp";
    unk3E8[6].unk14 = 6;
    unk3E8[6].unk28 = "PulleyLeftDown";
    unk3E8[7].unk14 = 2;
    unk3E8[7].unk28 = "PulleyRightUp";
    unk3E8[8].unk14 = 6;
    unk3E8[8].unk28 = "PulleyRightDown";
    unk3E8[9].unk14 = 2;
    unk3E8[9].unk28 = "Scrape";
}

// 0x800F14AC
// Steps the bot on when it's walking: one way when the apparatus's other character is steered by a
// pad, another when that's a bot too
void Struct_800EF1A8::fn_800F14AC(float dt) {
    Struct_80021F3C* apparatus = fn_getObject(unk3BC.unk4);
    bool otherHasPad = false;
    if (apparatus != 0 && apparatus->fn_vt44() == 0x34) {
        Struct_800E979C* a = static_cast<Struct_800E979C*>(apparatus->unk34);
        Struct_80021F3C* other = fn_handleObject(a->unk28.unk24[0]);
        if (other == fn_object()) {
            other = fn_handleObject(a->unk28.unk24[1]);
        }
        if (other != 0 && static_cast<Struct_800BE874*>(other->unk34)->unk148 >= 0) {
            otherHasPad = true;
        }
    }
    if (otherHasPad) {
        fn_800F23F4(dt);
    } else {
        fn_800F1600(dt);
    }
}

// 0x800F1600
// Steps the bot on when it's walking and the other character is a bot too: goes to the barnacle
// it's after (or looks for the nearest one in reach that the other isn't nearer to), and when there
// are none, or the apparatus tilts too far, goes to its plate and pulls it
void Struct_800EF1A8::fn_800F1600(float dt) {
    Struct_80021F3C* barnacle = fn_getObject(unk5C8.unk24);
    Struct_80021F3C* o = fn_object();
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(o->unk28);
    mover->fn_vt64(0x400);
    mover->fn_vt98(unk3E8[2].unk0 != 0 ? unk3E8[2].unk0->unk14 : 0.0f);
    unk5C8.unk14 -= dt;
    Struct_80021F3C* apparatus = fn_getObject(unk3BC.unk4);
    if (barnacle != 0) {
        if (apparatus != 0 && apparatus->fn_vt44() == 0x34) {
            Struct_800E979C* a = static_cast<Struct_800E979C*>(apparatus->unk34);
            if (!a->fn_800EDD5C(barnacle, 0.1f + unk5C8.unk0, unk5C8.unk4)) {
                // It's out of reach now
                unk5C8.unk24 = 0;
                return;
            }
        }
        // Goes to the barnacle it's after, and scrapes when it's there
        unk5C8.unk10 = 0.0f;
        Struct_80007C74 pos(o->unk6C->unk10.pos);
        Struct_80007C74 target;
        fn_worldPos(barnacle, &target);
        target.x += unk5C8.unk8;
        if (fabsf(target.x - pos.x) > 0.5f * unk3BC.unk1C && !unk3B8) {
            target.z = pos.z;
            target.y = pos.y;
            mover->fn_vt8C(&target);
            mover->fn_vt54(2);
            fn_speedUp(mover, unk144, dt);
        } else {
            fn_800EF510(2);
        }
        return;
    }
    // Whether there's nothing to scrape, and whether the other character is in the way of something
    bool idle = false;
    bool blocked = false;
    if (apparatus != 0 && apparatus->fn_vt44() == 0x34) {
        Struct_800E979C* a = static_cast<Struct_800E979C*>(apparatus->unk34);
        a->fn_800EDAF0(0.1f + unk5C8.unk0, unk5C8.unk4);
        int count = a->unk164.unk4;
        if (count > 0) {
            Struct_80007C74 pos(o->unk6C->unk10.pos);
            pos.x -= unk5C8.unk8;
            Struct_80021F3C* other = fn_handleObject(a->unk28.unk24[0]);
            Struct_800EF1A8* otherPart = 0;
            if (other == o) {
                other = fn_handleObject(a->unk28.unk24[1]);
            }
            Struct_80007C74 otherPos;
            if (other != 0) {
                otherPart = static_cast<Struct_800EF1A8*>(other->unk34);
                otherPos = other->unk6C->unk10.pos;
                otherPos.x -= otherPart->unk5C8.unk8;
            }
            Struct_80021F3C* nearest = 0;
            float best = 1000.0f;
            for (int i = 0; i < count; i++) {
                Struct_80021F3C* b = fn_handleObject(a->unk164[i]);
                if (b == 0) {
                    continue;
                }
                Struct_80007C74 at;
                fn_worldPos(b, &at);
                Struct_80007C74 d;
                fn_subtract(d, pos, at);
                Struct_80007C74 otherD;
                fn_subtract(otherD, otherPos, at);
                float dist = sqrtf(d.fn_lengthSq());
                if (other != 0) {
                    // Not past the other one
                    if (otherPos.x > pos.x) {
                        if (at.x > otherPos.x - 1.0f) {
                            blocked = true;
                            continue;
                        }
                    } else if (at.x < 1.0f + otherPos.x) {
                        blocked = true;
                        continue;
                    }
                    // Nor one the other is after, or is nearer to
                    if (otherPart != 0) {
                        Struct_80021F3C* taken = fn_getObject(otherPart->unk5C8.unk24);
                        if (taken == b || (taken == 0 && fn_length(otherD) < dist)) {
                            continue;
                        }
                    }
                }
                if (dist < best) {
                    best = dist;
                    nearest = b;
                }
            }
            if (nearest != 0) {
                unk5C8.unk24 = nearest;
            } else {
                unk5C8.unk24 = 0;
                idle = true;
            }
        } else {
            unk5C8.unk24 = 0;
            idle = true;
        }
    }
    // (how much tilt it lets be, which only the bot that's with a player uses)
    fn_800BF968(2, false, unk150);
    if (apparatus != 0 && apparatus->fn_vt44() == 0x34) {
        // The apparatus tilts too far: levels it
        Struct_800E979C* a = static_cast<Struct_800E979C*>(apparatus->unk34);
        float tilt = fn_tiltOf(a);
        if (fabsf(tilt) > 0.25f) {
            Struct_80021F3C* other = fn_handleObject(a->unk28.unk24[0]);
            if (other == o) {
                other = fn_handleObject(a->unk28.unk24[1]);
            }
            if (other != 0) {
                idle = false;
                unk5C8.unk24 = 0;
                Struct_80007C74 pos(o->unk6C->unk10.pos);
                float otherX = other->unk6C->unk10.pos.x;
                if (!unk3A0) {
                    // Walks on, away from the other one
                    Struct_80007C74 target(pos);
                    if (otherX < pos.x) {
                        target.x += 1.0f;
                    } else {
                        target.x -= 1.0f;
                    }
                    mover->fn_vt8C(&target);
                    mover->fn_vt54(2);
                    fn_speedUp(mover, unk144, dt);
                } else {
                    Struct_80007C74 dir;
                    fn_faceAway(o, mover, pos, otherX, dt, &dir);
                    float amount = fabsf(tilt);
                    float pull = amount;
                    if (amount > 1.0f) {
                        pull = 1.0f;
                    }
                    if (tilt > 0.0f) {
                        if (dir.x > 0.0f) {
                            unk3A2 = true;
                            unk3A4 = -pull;
                        } else {
                            unk3A3 = true;
                            unk3A4 = pull;
                        }
                    } else if (dir.x < 0.0f) {
                        unk3A2 = true;
                        unk3A4 = -pull;
                    } else {
                        unk3A3 = true;
                        unk3A4 = pull;
                    }
                }
            }
        }
    }
    if (idle && apparatus != 0 && apparatus->fn_vt44() == 0x34) {
        // Nothing to scrape: pulls the plate to where more barnacles are
        Struct_800E979C* a = static_cast<Struct_800E979C*>(apparatus->unk34);
        Struct_80021F3C* other = fn_handleObject(a->unk28.unk24[0]);
        Struct_80007C74 pos(o->unk6C->unk10.pos);
        if (other == o) {
            other = fn_handleObject(a->unk28.unk24[1]);
        }
        if (other != 0) {
            float otherX = other->unk6C->unk10.pos.x;
            if (!unk3A0) {
                // Walks on, away from the other one
                Struct_80007C74 target(pos);
                if (otherX < pos.x) {
                    target.x += 1.0f;
                } else {
                    target.x -= 1.0f;
                }
                mover->fn_vt8C(&target);
                mover->fn_vt54(2);
                fn_speedUp(mover, unk144, dt);
            } else {
                Struct_80007C74 dir;
                fn_faceAway(o, mover, pos, otherX, dt, &dir);
                fn_lean(a->unk174, a->unk178);
                if (fabsf(unk5C8.unk10) > 0.5f) {
                    if (unk5C8.unk10 > 0.0f) {
                        if (!blocked) {
                            unk3A2 = true;
                            unk3A4 = -1.0f;
                        }
                    } else if (!blocked) {
                        unk3A3 = true;
                        unk3A4 = 1.0f;
                    }
                } else {
                    unk3A2 = true;
                    unk3A4 = 0.0f;
                }
            }
        }
    }
}

// 0x800F23F4
// Steps the bot on when it's walking and the other character is steered by a pad: as the other one
// does, but it goes along with the player (it pulls its plate the way the player pulls theirs, a
// little later), and tells the script which way it would like to go (OnBotWantToGoUp,
// OnBotWantToGoDown) instead of just going there
void Struct_800EF1A8::fn_800F23F4(float dt) {
    Struct_80021F3C* barnacle = fn_getObject(unk5C8.unk24);
    Struct_80021F3C* o = fn_object();
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(o->unk28);
    mover->fn_vt64(0x400);
    mover->fn_vt98(unk3E8[2].unk0 != 0 ? unk3E8[2].unk0->unk14 : 0.0f);
    unk5C8.unk14 -= dt;
    Struct_80021F3C* apparatus = fn_findObject(unk3BC.unk4);
    bool blocked = false;
    unk5C8.unk1C += dt;
    if (apparatus != 0 && apparatus->fn_vt44() == 0x34) {
        // Takes in what the player does, every so often (the more skilled, the more often)
        Struct_800E979C* a = static_cast<Struct_800E979C*>(apparatus->unk34);
        Struct_80021F3C* other = fn_handleObject(a->unk28.unk24[0]);
        if (other == o) {
            other = fn_handleObject(a->unk28.unk24[1]);
        }
        if (other != 0) {
            Struct_800EF1A8* otherPart = static_cast<Struct_800EF1A8*>(other->unk34);
            if (unk5C8.unk1C > fn_800BF968(3, false, unk150)) {
                unk5C8.unk1C = 0.0f;
                unk5C8.unk28 = otherPart->unk3A2;
                unk5C8.unk29 = otherPart->unk3A3;
                unk5C8.unk18 = otherPart->unk3A8;
            }
            if ((unk5C8.unk28 || unk5C8.unk29) && fabsf(otherPart->unk3A4) > 0.000001f) {
                barnacle = 0;
                unk5C8.unk24 = 0;
            }
        }
    }
    if (barnacle != 0) {
        if (apparatus != 0 && apparatus->fn_vt44() == 0x34) {
            Struct_800E979C* a = static_cast<Struct_800E979C*>(apparatus->unk34);
            if (!a->fn_800EDD5C(barnacle, 0.1f + unk5C8.unk0, unk5C8.unk4)) {
                // It's out of reach now
                unk5C8.unk24 = 0;
                return;
            }
        }
        // Goes to the barnacle it's after, and scrapes when it's there
        unk5C8.unk10 = 0.0f;
        Struct_80007C74 pos(o->unk6C->unk10.pos);
        Struct_80007C74 target;
        fn_worldPos(barnacle, &target);
        target.x += unk5C8.unk8;
        if (fabsf(target.x - pos.x) > 0.5f * unk3BC.unk1C && !unk3B8) {
            target.z = pos.z;
            target.y = pos.y;
            mover->fn_vt8C(&target);
            mover->fn_vt54(2);
            fn_speedUp(mover, unk144, dt);
        } else {
            fn_800EF510(2);
        }
        return;
    }
    // Whether there's nothing to scrape
    bool idle = false;
    if (apparatus != 0 && apparatus->fn_vt44() == 0x34) {
        Struct_800E979C* a = static_cast<Struct_800E979C*>(apparatus->unk34);
        a->fn_800EDAF0(0.1f + unk5C8.unk0, unk5C8.unk4);
        int count = a->unk164.unk4;
        if (count > 0) {
            Struct_80007C74 pos(o->unk6C->unk10.pos);
            pos.x -= unk5C8.unk8;
            Struct_80021F3C* other = fn_handleObject(a->unk28.unk24[0]);
            if (other == o) {
                other = fn_handleObject(a->unk28.unk24[1]);
            }
            Struct_80007C74 otherPos;
            if (other != 0) {
                otherPos = other->unk6C->unk10.pos;
                otherPos.x -= static_cast<Struct_800EF1A8*>(other->unk34)->unk5C8.unk8;
            }
            Struct_80021F3C* nearest = 0;
            float best = 1000.0f;
            for (int i = 0; i < count; i++) {
                Struct_80021F3C* b = fn_handleObject(a->unk164[i]);
                if (b == 0) {
                    continue;
                }
                Struct_80007C74 at;
                fn_worldPos(b, &at);
                float dist = fn_length(pos - at);
                if (other != 0) {
                    // Not past the player
                    if (otherPos.x > pos.x) {
                        if (at.x > otherPos.x - 1.0f) {
                            blocked = true;
                            continue;
                        }
                    } else if (at.x < 1.0f + otherPos.x) {
                        blocked = true;
                        continue;
                    }
                }
                if (dist < best) {
                    best = dist;
                    nearest = b;
                }
            }
            if (nearest != 0) {
                unk5C8.unk24 = nearest;
            } else {
                unk5C8.unk24 = 0;
                idle = true;
            }
        } else {
            unk5C8.unk24 = 0;
            idle = true;
        }
    }
    // How much tilt it lets be
    float allowed = fn_800BF968(2, false, unk150);
    // Whether it pulls because the player does
    bool following = false;
    if (apparatus != 0 && apparatus->fn_vt44() == 0x34) {
        Struct_800E979C* a = static_cast<Struct_800E979C*>(apparatus->unk34);
        Struct_80021F3C* other = fn_handleObject(a->unk28.unk24[0]);
        if (other == o) {
            other = fn_handleObject(a->unk28.unk24[1]);
        }
        if (other != 0) {
            if (unk5C8.unk28 && fabsf(unk5C8.unk18) > 0.000001f) {
                unk5C8.unk24 = 0;
                idle = true;
                following = true;
                unk5C8.unk14 = 0.0f;
                if (fabsf(unk5C8.unk18) > 0.0f) {
                    unk5C8.unk10 = 1.0f;
                } else {
                    unk5C8.unk10 = 0.0f;
                }
            } else if (unk5C8.unk29 && fabsf(unk5C8.unk18) > 0.000001f) {
                unk5C8.unk24 = 0;
                following = true;
                idle = true;
                unk5C8.unk14 = 0.0f;
                if (fabsf(unk5C8.unk18) > 0.0f) {
                    unk5C8.unk10 = -1.0f;
                } else {
                    unk5C8.unk10 = 0.0f;
                }
            }
        }
    }
    // How hard it pulls: less when the bucket swings
    float pull = 1.0f;
    if (apparatus != 0 && apparatus->fn_vt44() == 0x34) {
        // The apparatus tilts too far: levels it
        Struct_800E979C* a = static_cast<Struct_800E979C*>(apparatus->unk34);
        float tilt = fn_tiltOf(a);
        float swing = fabsf(5.0f * a->fn_800EB7B0()) / allowed;
        if (swing > 1.0f) {
            swing = 1.0f;
        }
        pull = 1.0f - swing;
        if (fabsf(tilt) > allowed) {
            Struct_80021F3C* other = fn_handleObject(a->unk28.unk24[0]);
            if (other == o) {
                other = fn_handleObject(a->unk28.unk24[1]);
            }
            if (other != 0) {
                idle = false;
                unk5C8.unk24 = 0;
                Struct_80007C74 pos(o->unk6C->unk10.pos);
                float otherX = other->unk6C->unk10.pos.x;
                if (!unk3A0) {
                    // Walks on, away from the other one
                    Struct_80007C74 target(pos);
                    if (otherX < pos.x) {
                        target.x += 1.0f;
                    } else {
                        target.x -= 1.0f;
                    }
                    mover->fn_vt8C(&target);
                    mover->fn_vt54(2);
                    fn_speedUp(mover, unk144, dt);
                } else {
                    Struct_80007C74 dir;
                    fn_faceAway(o, mover, pos, otherX, dt, &dir);
                    float amount = fabsf(tilt);
                    float pull = amount;
                    if (amount > 1.0f) {
                        pull = 1.0f;
                    }
                    if (tilt > 0.0f) {
                        if (dir.x > 0.0f) {
                            unk3A2 = true;
                            unk3A4 = -pull;
                        } else {
                            unk3A3 = true;
                            unk3A4 = pull;
                        }
                    } else if (dir.x < 0.0f) {
                        unk3A2 = true;
                        unk3A4 = -pull;
                    } else {
                        unk3A3 = true;
                        unk3A4 = pull;
                    }
                }
            }
        }
    }
    if (idle) {
        if (following) {
            pull = unk5C8.unk18;
        }
        if (apparatus != 0 && apparatus->fn_vt44() == 0x34) {
            // Nothing to scrape: pulls the plate to where more barnacles are
            Struct_800E979C* a = static_cast<Struct_800E979C*>(apparatus->unk34);
            Struct_80021F3C* other = fn_handleObject(a->unk28.unk24[0]);
            Struct_80007C74 pos(o->unk6C->unk10.pos);
            if (other == o) {
                other = fn_handleObject(a->unk28.unk24[1]);
            }
            if (other != 0) {
                float otherX = other->unk6C->unk10.pos.x;
                float otherY = other->unk6C->unk10.pos.y;
                if (!unk3A0) {
                    // Walks on, away from the other one
                    Struct_80007C74 target(pos);
                    if (otherX < pos.x) {
                        target.x += 1.0f;
                    } else {
                        target.x -= 1.0f;
                    }
                    mover->fn_vt8C(&target);
                    mover->fn_vt54(2);
                    fn_speedUp(mover, unk144, dt);
                } else {
                    Struct_80007C74 dir;
                    fn_faceAway(o, mover, pos, otherX, dt, &dir);
                    int above = a->unk174;
                    int below = a->unk178;
                    fn_lean(above, below);
                    if (!blocked && !following && (above != 0 || below != 0) && unk5C8.unk14 < 0.0f) {
                        unk5C8.unk14 = 0.5f;
                        if (above != 0) {
                            Struct_8004729C* script = fn_scriptOf(o);
                            if (script != 0 &&
                                gmCallScript::BeginObject("OnBotWantToGoUp", &script->unk18,
                                                          script->fn_8004724C(), true)) {
                                gmCallScript::Thread()->m_user = (int)o;
                                gmCallScript::End();
                            }
                        } else {
                            Struct_8004729C* script = fn_scriptOf(o);
                            if (script != 0 &&
                                gmCallScript::BeginObject("OnBotWantToGoDown", &script->unk18,
                                                          script->fn_8004724C(), true)) {
                                gmCallScript::Thread()->m_user = (int)o;
                                gmCallScript::End();
                            }
                        }
                    }
                    // It pulls as hard as it can to catch up with the player
                    if (fabsf(unk5C8.unk10) > 0.5f) {
                        if (unk5C8.unk10 > 0.0f) {
                            if (pos.y < otherY) {
                                pull = 1.0f;
                            }
                            unk3A2 = true;
                            unk3A4 = -pull;
                        } else {
                            if (pos.y > otherY) {
                                pull = 1.0f;
                            }
                            unk3A3 = true;
                            unk3A4 = pull;
                        }
                    } else {
                        unk3A2 = true;
                        unk3A4 = 0.0f;
                    }
                }
            }
        }
    }
}

// 0x800F37B4
// Blends the walk animations by how fast it goes, and starts the pulley animations
void Struct_800EF1A8::fn_800F37B4(Struct_80031DC8* mover, Struct_8001DA18* anim) {
    if (unk3A2) {
        if (unk3A4 < 0.000001f) {
            if (unk3A1) {
                if (unk3E8[8].unk10 > 0.0f) {
                    unk3A2 = false;
                    unk3A3 = true;
                }
            } else if (unk3E8[6].unk10 > 0.0f) {
                unk3A2 = false;
                unk3A3 = true;
            }
        }
        if (unk3A2) {
            Struct_8001C9D4& up = unk3A1 ? unk3E8[7] : unk3E8[5];
            up.unkC = 1.0f;
            anim->fn_vt68(unk3A4, 0x40);
            return;
        }
    }
    if (unk3A3) {
        Struct_8001C9D4& down = unk3A1 ? unk3E8[8] : unk3E8[6];
        down.unkC = 1.0f;
        anim->fn_vt68(unk3A4, 0x40);
        return;
    }
    float speed = unk3B0;
    if (unk3B8) {
        speed = 0.0f;
    }
    if (unk68.fn_8001CF74(speed, &unk3E8[0], &unk3E8[1])) {
        if (speed > 0.001f) {
            unk3E8[1].unkC = 1.0f;
            unk3E8[0].unkC = -1.0f;
            anim->fn_vt64(speed, 8);
        }
    } else if (!unk68.fn_8001CF74(speed, &unk3E8[1], &unk3E8[2]) &&
               unk68.fn_8001CF74(speed, &unk3E8[2], 0)) {
        anim->fn_vt64(speed, 0x10);
    }
}

// d = v
static inline void fn_copy(Struct_80007C74& d, const RwV3d& v) {
    float z, y, x;
    x = v.x;
    y = v.y;
    z = v.z;
    fn_set(d, x, y, z);
}

// d = v * s
static inline void fn_scale(Struct_80007C74& d, const Struct_80007C74& v, float s) {
    fn_set(d, v.x * s, v.y * s, v.z * s);
}

// v * s
static inline Struct_80007C74 fn_scaled(Struct_80007C74 v, float s) {
    v *= s;
    return v;
}

// 0x800F39BC
// Moves the object on by its speed (keeping it on its line), between the end of its side of the
// apparatus and the other character, and works out whether it's at one of the plates' ropes (it's
// kept a little way off the rope, and right next to it while it pulls)
void Struct_800EF1A8::fn_800F39BC(float dt) {
    Struct_80021F3C* o = fn_object();
    Struct_80031DC8* mover = o->unk28;
    Struct_80007C74 v; // the way it faces, then the left plate's rope
    Struct_80007C74 offset; // back to its line, then from the left plate's rope
    Struct_80007C74 move; // back between the ends, then from the right plate's rope
    Struct_80007C74 dir; // from a rope to where it's kept
    unk3A0 = false;
    unk3B8 = false;
    if (mover == 0) {
        return;
    }
    v = Struct_80007C74(o->unk6C->unk10.at);
    v *= unk3B0 * dt;
    fn_moveBy(v);
    fn_set(offset, 0.0f, 0.0f, unk5FC - o->unk6C->unk10.pos.z);
    fn_moveBy(offset);
    Struct_80007C74 pos;
    fn_copy(pos, o->unk6C->unk10.pos);
    Struct_80021F3C* apparatus = fn_getObject(unk3BC.unk4);
    // Which side it's on
    if (unk3B4 < 0) {
        if (pos.x < apparatus->unk6C->unk10.pos.x) {  //! @bug: apparatus is only checked for 0 below
            unk3B4 = 0;
        } else {
            unk3B4 = 1;
        }
    }
    if (apparatus != 0 && apparatus->fn_vt44() == 0x34) {
        Struct_800E979C* a = static_cast<Struct_800E979C*>(apparatus->unk34);
        Struct_80021F3C* other = a->fn_800EA2DC(o);
        if (other != 0) {
            float otherX = other->unk6C->unk10.pos.x;
            float hi;
            float lo;
            if (unk3B4 == 0) {
                hi = otherX - 0.4f;
                Struct_80007C74 end = fn_placed(a->unk28.unk38, apparatus->unk6C->unk10);
                lo = end.x;
                lo += 0.1f;
            } else {
                float gap = 0.4f;
                lo = otherX + gap;
                Struct_80007C74 end = fn_placed(a->unk28.unk2C, apparatus->unk6C->unk10);
                hi = end.x;
                hi -= 0.1f;
            }
            if (pos.x > hi) {
                move.y = move.z = 0.0f;
                move.x = hi - pos.x;
                fn_moveBy(move);
                if (fabsf(unk3B0) > 0.000001f) {
                    unk3B8 = true;
                }
            } else if (pos.x < lo) {
                move.y = move.z = 0.0f;
                move.x = lo - pos.x;
                fn_moveBy(move);
                if (fabsf(unk3B0) > 0.000001f) {
                    unk3B8 = true;
                }
            }
        }
        float dist;
        // The left plate's rope
        {
            v = fn_placed(a->unk28.unk2C, apparatus->unk6C->unk10);
            fn_set(offset, pos.x - v.x, 0.0f, 0.0f);
            dist = sqrtf(offset.fn_lengthSq());
            if (dist < unk3BC.unk8) {
                bool loose = true;
                if ((unk3A2 || unk3A3) && !unk3A1) {
                    dist = 0.9f * unk3BC.unk8;
                    dir = offset;
                    dir.y = 0.0f;
                    dir.z = 0.0f;
                    fn_normalize(dir);
                    Struct_80031DC8_Matrix m = apparatus->unk6C->unk10;
                    m.pos.x = 0.0f;
                    m.pos.y = 0.0f;
                    m.pos.z = 0.0f;
                    fn_place(dir, dir, m);
                    fn_scale(dir, dir, 1.0f / fabsf(dir.x));
                    dir = fn_scaled(dir, dist);
                    Struct_80007C74 at = v;
                    at += dir;
                    fn_subtract(offset, at, pos);
                    fn_moveBy(offset);
                    if (fabsf(unk3B0) > 0.000001f) {
                        unk3B8 = true;
                    }
                    loose = false;
                }
                unk3A0 = true;
                unk3A1 = false;
                if (loose) {
                    float least = 0.9f * unk3BC.unk8;
                    if (dist < least) {
                        float gap = least - dist;
                        fn_normalize(offset);
                        offset *= gap;
                        fn_moveBy(offset);
                        if (fabsf(unk3B0) > 0.000001f) {
                            unk3B8 = true;
                        }
                    }
                }
            }
        }
        // The right plate's rope
        {
            Struct_80031DC8_Matrix frame = apparatus->unk6C->unk10;
            Struct_80007C74 rope = fn_placed(a->unk28.unk38, frame);
            fn_set(move, pos.x - rope.x, 0.0f, 0.0f);
            dist = sqrtf(move.fn_lengthSq());
            if (dist < unk3BC.unk8) {
                bool loose = true;
                if ((unk3A2 || unk3A3) && unk3A1) {
                    dist = 0.9f * unk3BC.unk8;
                    dir = move;
                    dir.y = 0.0f;
                    dir.z = 0.0f;
                    fn_normalize(dir);
                    Struct_80031DC8_Matrix m = apparatus->unk6C->unk10;
                    m.pos.x = 0.0f;
                    m.pos.y = 0.0f;
                    m.pos.z = 0.0f;
                    fn_place(dir, dir, m);
                    fn_scale(dir, dir, 1.0f / fabsf(dir.x));
                    dir = fn_scaled(dir, dist);
                    Struct_80007C74 at = rope;
                    at += dir;
                    fn_subtract(move, at, pos);
                    fn_moveBy(move);
                    loose = false;
                }
                unk3A0 = true;
                unk3A1 = true;
                if (loose) {
                    float least = 0.9f * unk3BC.unk8;
                    if (dist < least) {
                        float gap = least - dist;
                        fn_normalize(move);
                        move *= gap;
                        fn_moveBy(move);
                    }
                }
            }
        }
    }
}

// The character's part o has (0 if it isn't the player's object)
static inline Struct_800EF1A8* fn_part(Struct_80021F3C* o) {
    if (o == 0) {
        return 0;
    }
    if (o->fn_vt44() != 0x35) {
        return 0;
    }
    return static_cast<Struct_800EF1A8*>(o->unk34);
}

// 0x800F4D78
// Sets the state of the player's part from the script (1 or 0)
int fn_800F4D78(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(on, 0);
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    Struct_800EF1A8* part = fn_part(o);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    if (on != 0) {
        part->fn_800EF510(1);
    } else {
        part->fn_800EF510(0);
    }
    return GM_OK;
}

gmFunctionEntry lbl_804E5858[] = {
    {"BlisteringBarnaclesPlayer_SetScriptedState", fn_800F4D78},
};

// 0x800F4E5C
// Registers the scripts' function for the player
void fn_800F4E5C(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(lbl_804E6800, lbl_804E5858, 1);
}
