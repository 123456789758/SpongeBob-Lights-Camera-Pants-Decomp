// Rubble Rabble: The conveyer: the part of the objects of type 0x3E. Rocks come down a belt, fly
// off its end and land, and the two players pick them up and hit them, getting score, jamming the
// belt or being knocked down, and telling the script when it happens; then the scripts' functions
// for the conveyer (RR_Conveyer_*), which let the scripts add a rock, take it off, push it, ask how
// fast it goes and speed the belt up. Also the end of the model part's code (unloading its model
// and putting its frame back). The file name and the names in it are made up.
// NON-MATCHING: 12 functions
#include "game/minigames/jail/rubblerabble/unk_8011BED4.h"
#include "game/util/unk_80104D88_Matrix.h"
#include "game/minigames/jail/rubblerabble/unk_80117940.h"
#include "engine/physics/unk_80013D40.h"
#include "engine/physics/unk_80009DAC.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/math/unk_80093884.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "gmCallScript.h"
#include "gmThread.h"
#include "gmMachine.h"
#include "gmVector3Lib.h"
#include <math.h>
#include <new>
#include <stdlib.h>

// The table of the conveyer's scripts' functions
extern gmFunctionEntry lbl_8039BE68[];

// 0x80007C74
// The vector's default constructor, inline here (the target never calls it)
inline Struct_80007C74::Struct_80007C74() {
    // NON-MATCHING: first draft
}

// RenderWare (only the parts used)
struct RpClump;
extern "C" {
RwFrame* RwFrameAddChild(RwFrame* parent, RwFrame* child);
RwFrame* RwFrameRemoveChild(RwFrame* child);
RpClump* RpClumpDestroy(RpClump* clump);
RwMatrix* RwMatrixOptimize(RwMatrix* m, const void* tolerance);
int fn_8035D024();
void fn_8035CF28(RpClump* clump);
}

// The conveyer part of the object the script function is called on (0 if it isn't one)
static inline Struct_8011BED4* fn_belt(Struct_80021F3C* o) {
    // NON-MATCHING: first draft
    if (o == 0) {
        return 0;
    }
    if ((unsigned int)o->fn_vt44() != 0x3E) {
        return 0;
    }
    return (Struct_8011BED4*)o->unk34;
}

// Frees everything a points to, and empties it
template <class T>
static inline void fn_deleteAll(Struct_80009A94<T*>& a) {
    // NON-MATCHING: first draft
    if (a.unk4 != 0) {
        for (unsigned int i = 0; i < a.unk4; i++) {
            delete a.unk0[i];
        }
    }
    a.fn_clear();
}

// Scales the matrix's axes
static inline void fn_scaleMatrix(Struct_80104D88_Matrix& m, const Struct_80007C74& scale) {
    // NON-MATCHING: first draft
    m.unk0.unk0.x *= scale.x;
    m.unk0.unk0.y *= scale.x;
    m.unk0.unk0.z *= scale.x;
    m.unk0.unk10.x *= scale.y;
    m.unk0.unk10.y *= scale.y;
    m.unk0.unk10.z *= scale.y;
    m.unk0.unk20.x *= scale.z;
    m.unk0.unk20.y *= scale.z;
    m.unk0.unk20.z *= scale.z;
}

// The conveyer part

// 0x8011BED4
// Takes the rocks and their lists apart
Struct_8011BED4::~Struct_8011BED4() {
    // NON-MATCHING: first draft
    fn_deleteAll(unkB4);
    fn_deleteAll(unkC4);
    fn_deleteAll(unkD4);
}

// 0x8011C0A4
// Makes the conveyer part for o from its data
Struct_8011BED4* fn_8011C0A4(Struct_80021F3C* o, Struct_8011C0A4_Data* data) {
    Struct_8011BED4* p = (Struct_8011BED4*)fn_800959F4(sizeof(Struct_8011BED4), 0);
    new (p) Struct_8011BED4;
    p->fn_vt10(o);
    p->unk28.unkC = data->unk78;
    p->unk28.unk10 = data->unk7C;
    p->unk28.unk14 = data->unk80;
    p->unk28.unk18 = data->unk84;
    p->unk28.unk1C = data->unk88;
    p->unk28.unk20 = data->unk8C;
    p->unk28.unk28 = data->unk90;
    p->unk28.unk2C = data->unk94;
    p->unk28.unk30 = data->unk98;
    p->unk28.unk38 = data->unkB4;
    p->unk28.unk3C = data->unk9C;
    p->unk28.unk44 = data->unkA0;
    p->unk28.unk48 = data->unkA4;
    p->unk28.unk4C = data->unkA8;
    p->unk28.unk40 = data->unkAC;
    p->unk28.unk34 = data->unkB0;
    p->unkE4 = 0;
    fn_80120B24(lbl_804E6770);
    return p;
}

// 0x8011C27C
// Releases it
void Struct_8011BED4::fn_vt0C() {
    this->~Struct_8011BED4();
    fn_80095A24(this);
}

// 0x8011C2C0
// Switches it on: finds where the places it works with are
bool Struct_8011BED4::fn_vt14() {
    Struct_80021F3C* a = Struct_80023F8C::unk4->unk50->fn_8005E4E0(unk28.unkC);
    if (a != 0) {
        const RwV3d& p = a->unk6C->unk10.unk30;
        unk78 = p.x;
        unk7C = p.y;
        unk80 = p.z;
    }
    Struct_80021F3C* b = Struct_80023F8C::unk4->unk50->fn_8005E4E0(unk28.unk10);
    if (b != 0) {
        const RwV3d& p = b->unk6C->unk10.unk30;
        unk84 = p.x;
        unk88 = p.y;
        unk8C = p.z;
    }
    Struct_80021F3C* c = Struct_80023F8C::unk4->unk50->fn_8005E4E0(unk28.unk14);
    if (c != 0) {
        const RwV3d& p = c->unk6C->unk10.unk30;
        unk90 = p.x;
        unk94 = p.y;
        unk98 = p.z;
    }
    Struct_80021F3C* d = Struct_80023F8C::unk4->unk50->fn_8005E4E0(unk28.unk18);
    if (d != 0) {
        const RwV3d& p = d->unk6C->unk10.unk30;
        unk9C = p.x;
        unkA0 = p.y;
        unkA4 = p.z;
    }
    Struct_80021F3C* e = Struct_80023F8C::unk4->unk50->fn_8005E4E0(unk28.unk1C);
    if (e != 0) {
        const RwV3d& p = e->unk6C->unk10.unk30;
        unkA8 = p.x;
        unkAC = p.y;
        unkB0 = p.z;
    }
    return true;
}

// 0x8011C3F0
// Steps it on by dt
void Struct_8011BED4::fn_vt2C(float dt) {
    fn_8011C4FC(dt);
    fn_8011E0B8(dt);
    fn_8011E700(dt);
}

// 0x8011C440
// Adds a player (there can be two)
void Struct_8011BED4::fn_8011C440(Struct_80021F3C* o) {
    if (unk28.unk0 < 2) {
        unk28.unk4[unk28.unk0] = o;
        unk28.unk0++;
    }
}

// 0x8011C490
// The other player than o
Struct_80021F3C* Struct_8011BED4::fn_8011C490(Struct_80021F3C* o) {
    Struct_80021F3C* first = fn_getObject(unk28.unk4[0]);
    if (first != o) {
        return first;
    }
    return fn_getObject(unk28.unk4[1]);
}

// 0x8011C4FC
// The rocks the players can pick up and the belt they're on, each frame: moves the rocks along the
// belt, jams and unjams it, tells the script when a rock is smashed by the crusher, jams the belt or
// scores
void Struct_8011BED4::fn_8011C4FC(float dt) {
    // NON-MATCHING: first draft
    float fall = -12.0f * dt;
    for (int i = 0; i < (int)unkB4.unk4; i++) {
        Struct_8011FA64_Rock* r = unkB4[i];
        r->unk1D = false;
        Struct_80021F3C* obj = fn_getObject(r->unk0);
        if (obj != 0) {
            if (r != unkE4) {
                Struct_80104D88_Matrix m = fn_matrix(obj);
                fn_80094B58(reinterpret_cast<Struct_80007BC8*>(&m), 0);
                Struct_80007C74 pos(r->unk10, r->unk10, r->unk10);
                fn_scaleMatrix(m, pos);
                pos = m.unk0.unk30;
                bool landed = false;
                r->unk4.y += fall;
                if (r->unk4.y <= 0.0f) {
                    // Falling: looks for the belt under it
                    Struct_80007C74 from(pos.x, pos.y, pos.z);
                    pos += r->unk4 * dt;
                    from.y += 2.0f;
                    Struct_8000A870 hit;
                    Struct_800146B8* collision = obj->unk50->unk58;
                    if (collision != 0 &&
                        collision->fn_80015018(&from, &pos, &hit, 2, (unsigned int)obj->unk60[0])) {
                        landed = true;
                        pos = hit.unkC;
                        r->unk4.x = 0.0f;
                        r->unk4.y = 0.0f;
                        r->unk4.z = 0.0f;
                        r->unk1D = true;
                    }
                } else {
                    pos += r->unk4 * dt;
                }
                if (r->unk10 > unk28.unk2C) {
                    pos.z = unk80 + r->unk14;
                }
                if (landed) {
                    // On the belt: it's carried towards the jam's place from either side
                    if (pos.x < unk90) {
                        if (unkE4 != 0 && pos.x + r->unk10 > unk90 - unkE4->unk10) {
                            Struct_8004729C* script = static_cast<Struct_8004729C*>(obj->unk24);
                            if (script != 0) {
                                if (gmCallScript::BeginObject("OnSmashedByCrusher", &script->unk18,
                                                              script->fn_8004724C(), false)) {
                                    gmCallScript::Thread()->m_user = (int)obj;
                                    gmCallScript::End();
                                }
                            }
                            continue;
                        }
                        pos.x += dt * (unk28.unk20 * unk28.unk24);
                        if (pos.x >= unk90) {
                            if (r->unk10 > unk28.unk2C) {
                                Struct_8004729C* rockScript = static_cast<Struct_8004729C*>(obj->unk24);
                                bool jammed = r->unk1C;
                                if (rockScript != 0) {
                                    if (gmCallScript::BeginObject("OnJamming", &rockScript->unk18,
                                                                  rockScript->fn_8004724C(), false)) {
                                        gmCallScript::Thread()->m_user = (int)obj;
                                        gmCallScript::End();
                                    }
                                }
                                if (!jammed) {
                                    unkE4 = r;
                                    Struct_8004729C* script =
                                        static_cast<Struct_8004729C*>(Struct_80023F8C::unk4->unk24);
                                    if (script != 0) {
                                        if (gmCallScript::BeginObject("OnJammed", &script->unk18,
                                                                      script->fn_8004724C(), false)) {
                                            gmCallScript::Thread()->m_user = (int)Struct_80023F8C::unk4;
                                            if (rockScript != 0) {
                                                gmCallScript::AddParamUser(rockScript->fn_8004724C());
                                            } else {
                                                gmCallScript::AddParamNull();
                                            }
                                            gmCallScript::AddParamFloat(r->unk10);
                                            gmCallScript::End();
                                        }
                                    }
                                    continue;
                                }
                            } else {
                                Struct_8004729C* script =
                                    static_cast<Struct_8004729C*>(Struct_80023F8C::unk4->unk24);
                                if (script != 0) {
                                    if (gmCallScript::BeginObject("OnScore", &script->unk18,
                                                                  script->fn_8004724C(), false)) {
                                        gmCallScript::Thread()->m_user = (int)Struct_80023F8C::unk4;
                                        Struct_8004729C* rockScript =
                                            static_cast<Struct_8004729C*>(obj->unk24);
                                        if (rockScript != 0) {
                                            gmCallScript::AddParamUser(rockScript->fn_8004724C());
                                        } else {
                                            gmCallScript::AddParamNull();
                                        }
                                        gmCallScript::AddParamFloat(r->unk10);
                                        gmCallScript::End();
                                    }
                                }
                                pos.x = unk90;
                                unkB4.fn_removeAt(i);
                                i--;
                                r->unk18 = unk28.unk34;
                                unkC4.fn_80009A94(r);
                                r->unk4.x = fn_randRange(-2.0f, 2.0f);
                            }
                        }
                    } else {
                        pos.x -= dt * (unk28.unk20 * unk28.unk24);
                        if (unkE4 != 0 && pos.x - r->unk10 < unk90 + unkE4->unk10) {
                            Struct_8004729C* script = static_cast<Struct_8004729C*>(obj->unk24);
                            if (script != 0) {
                                if (gmCallScript::BeginObject("OnSmashedByCrusher", &script->unk18,
                                                              script->fn_8004724C(), false)) {
                                    gmCallScript::Thread()->m_user = (int)obj;
                                    gmCallScript::End();
                                }
                            }
                            continue;
                        }
                        if (pos.x <= unk90) {
                            if (r->unk10 > unk28.unk2C) {
                                Struct_8004729C* rockScript = static_cast<Struct_8004729C*>(obj->unk24);
                                bool jammed = r->unk1C;
                                if (rockScript != 0) {
                                    if (gmCallScript::BeginObject("OnJamming", &rockScript->unk18,
                                                                  rockScript->fn_8004724C(), false)) {
                                        gmCallScript::Thread()->m_user = (int)obj;
                                        gmCallScript::End();
                                    }
                                }
                                if (!jammed) {
                                    unkE4 = r;
                                    Struct_8004729C* script =
                                        static_cast<Struct_8004729C*>(Struct_80023F8C::unk4->unk24);
                                    if (script != 0) {
                                        if (gmCallScript::BeginObject("OnJammed", &script->unk18,
                                                                      script->fn_8004724C(), false)) {
                                            gmCallScript::Thread()->m_user = (int)Struct_80023F8C::unk4;
                                            if (rockScript != 0) {
                                                gmCallScript::AddParamUser(rockScript->fn_8004724C());
                                            } else {
                                                gmCallScript::AddParamNull();
                                            }
                                            gmCallScript::AddParamFloat(r->unk10);
                                            gmCallScript::End();
                                        }
                                    }
                                    continue;
                                }
                            } else {
                                Struct_8004729C* script =
                                    static_cast<Struct_8004729C*>(Struct_80023F8C::unk4->unk24);
                                if (script != 0) {
                                    if (gmCallScript::BeginObject("OnScore", &script->unk18,
                                                                  script->fn_8004724C(), false)) {
                                        gmCallScript::Thread()->m_user = (int)Struct_80023F8C::unk4;
                                        Struct_8004729C* rockScript =
                                            static_cast<Struct_8004729C*>(obj->unk24);
                                        if (rockScript != 0) {
                                            gmCallScript::AddParamUser(rockScript->fn_8004724C());
                                        } else {
                                            gmCallScript::AddParamNull();
                                        }
                                        gmCallScript::AddParamFloat(r->unk10);
                                        gmCallScript::End();
                                    }
                                }
                                pos.x = unk90;
                                unkB4.fn_removeAt(i);
                                i--;
                                r->unk18 = unk28.unk34;
                                unkC4.fn_80009A94(r);
                                r->unk4.x = fn_randRange(-2.0f, 2.0f);
                            }
                        }
                    }
                }
                fn_setPos(m, pos);
                fn_place(obj, m);
            } else {
                // The jammed rock shakes about where the jam is
                float x = fn_randRange(-unk28.unk44, unk28.unk44);
                float y = fn_randRange(0.0f, unk28.unk48);
                float z = fn_randRange(-unk28.unk4C, unk28.unk4C);
                Struct_80104D88_Matrix m = fn_matrix(obj);
                fn_80094B58(reinterpret_cast<Struct_80007BC8*>(&m), 0);
                fn_scaleMatrix(m, Struct_80007C74(r->unk10, r->unk10, r->unk10));
                fn_setPos(m, Struct_80007C74(unk90 + x, unk94 + y, unk98 + z));
                fn_place(obj, m);
                r->unk1D = true;
            }
        } else {
            delete r;
            unkB4.fn_removeAt(i);
            i--;
        }
    }
}

// 0x8011E0B8
// Moves the rocks that are in the air: they fall, land (and tell the script they've scored once
// their delay is up) and are taken off the world once they're past the belt's end
void Struct_8011BED4::fn_8011E0B8(float dt) {
    // NON-MATCHING: first draft
    float fall = -12.0f * dt;
    for (int i = 0; i < (int)unkC4.unk4; i++) {
        Struct_8011FA64_Rock* r = unkC4[i];
        r->unk1D = false;
        Struct_80021F3C* obj = fn_getObject(r->unk0);
        if (obj != 0) {
            Struct_80104D88_Matrix m = fn_matrix(obj);
            fn_80094B58(reinterpret_cast<Struct_80007BC8*>(&m), 0);
            fn_scaleMatrix(m, Struct_80007C74(r->unk10, r->unk10, r->unk10));
            Struct_80007C74 pos(m.unk0.unk30);
            bool landed = false;
            r->unk4.y += fall;
            pos += r->unk4 * dt;
            if (pos.y < unkA0) {
                pos.y = unkA0;
                landed = true;
                r->unk4.x = 0.0f;
                r->unk4.y = 0.0f;
                r->unk4.z = 0.0f;
            }
            if (landed) {
                r->unk1D = true;
                if (r->unk18 > 0.0f) {
                    r->unk18 -= dt;
                    if (r->unk18 <= 0.0f) {
                        Struct_8004729C* script =
                            static_cast<Struct_8004729C*>(Struct_80023F8C::unk4->unk24);
                        if (script != 0) {
                            if (gmCallScript::BeginObject("OnDelayedScore", &script->unk18,
                                                          script->fn_8004724C(), false)) {
                                gmCallScript::Thread()->m_user = (int)Struct_80023F8C::unk4;
                                Struct_8004729C* rockScript =
                                    static_cast<Struct_8004729C*>(obj->unk24);
                                if (rockScript != 0) {
                                    gmCallScript::AddParamUser(rockScript->fn_8004724C());
                                } else {
                                    gmCallScript::AddParamNull();
                                }
                                gmCallScript::AddParamFloat(r->unk10);
                                gmCallScript::End();
                            }
                        }
                    }
                }
                if (pos.z < unkB0) {
                    pos.z += dt * (unk28.unk28 * unk28.unk24);
                } else {
                    obj->fn_vt20();
                    delete r;
                    unkC4.fn_removeAt(i);
                    i--;
                    continue;
                }
            }
            fn_setPos(m, pos);
            fn_place(obj, m);
        } else {
            delete r;
            unkC4.fn_removeAt(i);
            i--;
        }
    }
}

// 0x8011E700
// Moves the rocks that are on the belt: they fall onto it (and bounce off the belt's end, telling
// the script)
void Struct_8011BED4::fn_8011E700(float dt) {
    // NON-MATCHING: first draft
    float fall = -12.0f * dt;
    for (int i = 0; i < (int)unkD4.unk4; i++) {
        Struct_8011FA64_Rock* r = unkD4[i];
        r->unk1D = false;
        Struct_80021F3C* obj = fn_getObject(r->unk0);
        if (obj != 0) {
            Struct_80104D88_Matrix m = fn_matrix(obj);
            fn_80094B58(reinterpret_cast<Struct_80007BC8*>(&m), 0);
            Struct_80007C74 pos(r->unk10, r->unk10, r->unk10);
            fn_scaleMatrix(m, pos);
            pos = m.unk0.unk30;
            r->unk4.y += fall;
            if (r->unk4.y <= 0.0f) {
                // Falling: looks for the belt under it
                Struct_80007C74 from(pos.x, pos.y, pos.z);
                pos += r->unk4 * dt;
                from.y += 2.0f;
                Struct_8000A870 hit;
                Struct_800146B8* collision = obj->unk50->unk58;
                if (collision != 0 &&
                    collision->fn_80015018(&from, &pos, &hit, 2, (unsigned int)obj->unk60[0])) {
                    pos = hit.unkC;
                    r->unk4.x = 0.0f;
                    r->unk4.y = 0.0f;
                    r->unk4.z = 0.0f;
                    Struct_8004729C* script = static_cast<Struct_8004729C*>(obj->unk24);
                    if (script != 0) {
                        if (gmCallScript::BeginObject("OnFlyOffBeltBounce", &script->unk18,
                                                      script->fn_8004724C(), false)) {
                            gmCallScript::Thread()->m_user = (int)obj;
                            gmCallScript::End();
                        }
                    }
                }
            } else {
                pos += r->unk4 * dt;
            }
            fn_setPos(m, pos);
            fn_place(obj, m);
        }
    }
}

// 0x8011EC18
// A player swinging at the rocks: every rock at rest on the belt that's near enough is hit, telling
// its script whether it was the jammed one; if there's none, the script hears the belt was hit
void Struct_8011BED4::fn_8011EC18(Struct_80021F3C* o, float dt) {
    // NON-MATCHING: first draft
    bool hit = false;
    float x = o->unk6C->unk10.unk30.x;
    for (int i = 0; i < (int)unkB4.unk4; i++) {
        Struct_8011FA64_Rock* r = unkB4[i];
        if (r->unk1D) {
            Struct_80021F3C* obj = fn_getObject(r->unk0);
            if (obj == 0) {
                continue;
            }
            float d = fn_posOf(obj).x - x;
            if (r->unk4.y < 0.000001f && fabsf(d) <= r->unk10 + unk28.unk3C) {
                hit = true;
                Struct_8004729C* script = static_cast<Struct_8004729C*>(obj->unk24);
                if (script != 0) {
                    if (r == unkE4) {
                        if (gmCallScript::BeginObject("OnPlayerHitWhenJammed", &script->unk18,
                                                      script->fn_8004724C(), false)) {
                            gmCallScript::Thread()->m_user = (int)obj;
                            Struct_8004729C* playerScript =
                                static_cast<Struct_8004729C*>(o->unk24);
                            if (playerScript != 0) {
                                gmCallScript::AddParamUser(playerScript->fn_8004724C());
                            } else {
                                gmCallScript::AddParamNull();
                            }
                            gmCallScript::AddParamFloat(dt);
                            gmCallScript::End();
                        }
                    } else {
                        if (gmCallScript::BeginObject("OnPlayerHit", &script->unk18,
                                                      script->fn_8004724C(), false)) {
                            gmCallScript::Thread()->m_user = (int)obj;
                            Struct_8004729C* playerScript =
                                static_cast<Struct_8004729C*>(o->unk24);
                            if (playerScript != 0) {
                                gmCallScript::AddParamUser(playerScript->fn_8004724C());
                            } else {
                                gmCallScript::AddParamNull();
                            }
                            gmCallScript::AddParamFloat(dt);
                            gmCallScript::End();
                        }
                    }
                }
            }
        }
    }
    if (!hit) {
        Struct_8004729C* script = static_cast<Struct_8004729C*>(Struct_80023F8C::unk4->unk24);
        if (gmCallScript::BeginObject("OnHitBelt", &script->unk18, script->fn_8004724C(), false)) {
            gmCallScript::Thread()->m_user = (int)Struct_80023F8C::unk4;
            Struct_8004729C* playerScript = static_cast<Struct_8004729C*>(o->unk24);
            if (playerScript != 0) {
                gmCallScript::AddParamUser(playerScript->fn_8004724C());
            } else {
                gmCallScript::AddParamNull();
            }
            gmCallScript::End();
        }
    }
}

// 0x8011F564
// Whether a rock is near enough to o to hit
bool Struct_8011BED4::fn_8011F564(Struct_80021F3C* o) {
    // NON-MATCHING: first draft
    float x = fn_posOf(o).x;
    for (int i = 0; i < (int)unkB4.unk4; i++) {
        Struct_8011FA64_Rock* r = unkB4[i];
        if (r->unk1C) {
            Struct_80021F3C* obj = fn_getObject(r->unk0);
            if (obj != 0) {
                if (fabsf(fn_posOf(obj).x - x) <= r->unk10 + unk28.unk3C) {
                    return true;
                }
            }
        }
    }
    return false;
}

// 0x8011F618
// Whether o is at the end of the belt and a rock is jammed
bool Struct_8011BED4::fn_8011F618(Struct_80021F3C* o) {
    // NON-MATCHING: first draft
    if (unkE4 != 0 && fabsf(o->unk6C->unk10.unk30.x - unk90) < unk28.unk38) {
        return true;
    }
    return false;
}

// 0x8011F658
// Where o is, with the x of the jam's place
void Struct_8011BED4::fn_8011F658(Struct_80021F3C* o, Struct_80007C74* out) {
    const RwV3d& p = o->unk6C->unk10.unk30;
    out->x = p.x;
    out->y = p.y;
    out->z = p.z;
    out->x = unk90;
}

// 0x8011F680
// Tells the script the jammed rock has been let go (it flies off, and is destroyed 30 frames
// later). If the conveyer's OnJammed script is still waiting for the camera shake by then, the game
// crashes: see the @bug in fn_800CFF98 (unk_800CB2A0.cpp).
void Struct_8011BED4::fn_8011F680() {
    // NON-MATCHING: first draft
    if (unkE4 != 0) {
        Struct_80021F3C* rock = fn_getObject(unkE4->unk0);
        if (rock != 0) {
            Struct_8004729C* script = static_cast<Struct_8004729C*>(rock->unk24);
            if (script != 0) {
                if (gmCallScript::BeginObject("OnEjected", &script->unk18, script->fn_8004724C(),
                                              false)) {
                    gmCallScript::Thread()->m_user = (int)rock;
                    gmCallScript::End();
                }
            }
        }
    }
}

// 0x8011F8F4
// The rock that's best for o to go to (0 if none): the biggest and nearest to the belt's end that's
// loose, and which way to go to it
Struct_80021F3C* Struct_8011BED4::fn_8011F8F4(Struct_80021F3C* o, Struct_80021F3C* other, float* out,
                                              float f) {
    // NON-MATCHING: first draft
    float left = unk78;
    float right = unk84;
    Struct_80021F3C* best = 0;
    float otherX = 0.0f;
    Struct_80117AE0* otherPart = 0;
    if (other != 0) {
        otherPart = (Struct_80117AE0*)other->unk34;
        otherX = other->unk6C->unk10.unk30.x;
    }
    float bestScore = 1000.0f;
    for (unsigned int i = 0; i < unkB4.unk4; i++) {
        Struct_8011FA64_Rock* r = unkB4.unk0[i];
        if (!r->unk1C) {
            Struct_80021F3C* obj = fn_getObject(r->unk0);
            if (obj != 0) {
                float size = r->unk10;
                float x = obj->unk6C->unk10.unk30.x;
                if (size > unk28.unk2C && x > left && x < right) {
                    float d = fabsf(x - unk90);
                    float score = d * (1.0f - f) + (d / size) * f;
                    if (other != 0 && fabsf(otherX - x) < 0.85f && !otherPart->unk5E0.unk10) {
                        score = 1000.0f;
                    }
                    if (score < bestScore) {
                        bestScore = score;
                        best = obj;
                        *out = unk28.unk20 * unk28.unk24;
                        if (x > unk90) {
                            *out *= -1.0f;
                        }
                        if (r == unkE4) {
                            *out = 0.0f;
                        }
                    }
                }
            }
        }
    }
    return best;
}

// 0x8011FA64
// RR_Conveyer_RegisterRock(rock, size, [onBelt], [jammed]): puts a rock on the conveyer
int fn_8011FA64(gmThread* a_thread) {
    // NON-MATCHING: first draft
    GM_CHECK_NUM_PARAMS(2);
    Struct_8011BED4* belt = fn_belt((Struct_80021F3C*)a_thread->ThisUser_NoChecks());
    if (belt == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_USER_PARAM(Struct_80021F3C*, lbl_804E6800, rockObject, 0);
    float size;
    switch (a_thread->ParamType(1)) {
        case GM_FLOAT:
            size = a_thread->Param(1).m_value.m_float;
            break;
        case GM_INT:
            size = (float)a_thread->Param(1).m_value.m_int;
            break;
        default:
            return GM_EXCEPTION;
    }
    GM_INT_PARAM(onBelt, 2, 0);
    GM_INT_PARAM(jammed, 3, 0);
    if (rockObject != 0) {
        Struct_8011FA64_Rock* r = new Struct_8011FA64_Rock;
        r->unk0 = rockObject;
        r->unk10 = size;
        r->unk14 = fn_randRange(-belt->unk28.unk40, belt->unk28.unk40);
        if (onBelt == 0) {
            belt->unkB4.fn_80009A94(r);
        } else {
            belt->unkD4.fn_80009A94(r);
        }
        if (jammed != 0) {
            r->unk1C = true;
        }
        Struct_80104D88_Matrix m = fn_matrix(rockObject);
        fn_80094B58(reinterpret_cast<Struct_80007BC8*>(&m), 0);
        fn_scaleMatrix(m, Struct_80007C74(size, size, size));
        RwMatrixOptimize(&m.unk0, 0);
        fn_place(rockObject, m);
    }
    return GM_OK;
}

// 0x8011FE6C
// RR_Conveyer_UnregisterRock(rock): takes a rock off the conveyer's lists
int fn_8011FE6C(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    Struct_8011BED4* belt = fn_belt((Struct_80021F3C*)a_thread->ThisUser_NoChecks());
    if (belt == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_USER_PARAM(Struct_80021F3C*, lbl_804E6800, rockObject, 0);
    unsigned int countB4 = belt->unkB4.unk4;
    unsigned int i;
    for (i = 0; i < countB4; i++) {
        Struct_8011FA64_Rock* r = belt->unkB4.unk0[i];
        if (fn_getObject(r->unk0) == rockObject) {
            if (r == belt->unkE4) {
                belt->unkE4 = 0;
                Struct_8004729C* script =
                    static_cast<Struct_8004729C*>(belt->Struct_80023F8C::unk4->unk24);
                if (script != 0) {
                    if (gmCallScript::BeginObject("OnUnjammed", &script->unk18,
                                                  script->fn_8004724C(), false)) {
                        gmCallScript::Thread()->m_user = (int)belt->Struct_80023F8C::unk4;
                        gmCallScript::End();
                    }
                }
            }
            belt->unkB4.fn_removeAt(i);
            delete r;
            return GM_OK;
        }
    }
    unsigned int countC4 = belt->unkC4.unk4;
    for (i = 0; i < countC4; i++) {
        Struct_8011FA64_Rock* r = belt->unkC4.unk0[i];
        if (fn_getObject(r->unk0) == rockObject) {
            belt->unkC4.fn_removeAt(i);
            delete r;
            return GM_OK;
        }
    }
    unsigned int countD4 = belt->unkD4.unk4;
    for (i = 0; i < countD4; i++) {
        Struct_8011FA64_Rock* r = belt->unkD4.unk0[i];
        if (fn_getObject(r->unk0) == rockObject) {
            belt->unkD4.fn_removeAt(i);
            delete r;
            return GM_OK;
        }
    }
    return GM_OK;
}

// 0x8012032C
// RR_Conveyer_ApplyImpulseToRock(rock, impulse): speeds a rock up
int fn_8012032C(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    GM_CHECK_USER_PARAM(Struct_80021F3C*, lbl_804E6800, rockObject, 0);
    GM_CHECK_USER_PARAM(Struct_80007C74*, GM_VECTOR3, impulse, 1);
    Struct_8011BED4* belt = fn_belt((Struct_80021F3C*)a_thread->ThisUser_NoChecks());
    if (belt == 0) {
        return GM_EXCEPTION;
    }
    unsigned int countB4 = belt->unkB4.unk4;
    for (unsigned int i = 0; i < countB4; i++) {
        Struct_8011FA64_Rock* r = belt->unkB4.unk0[i];
        if (fn_getObject(r->unk0) == rockObject) {
            r->unk4 += *impulse;
            return GM_OK;
        }
    }
    unsigned int countD4 = belt->unkD4.unk4;
    for (unsigned int i = 0; i < countD4; i++) {
        Struct_8011FA64_Rock* r = belt->unkD4.unk0[i];
        if (fn_getObject(r->unk0) == rockObject) {
            r->unk4 += *impulse;
            return GM_OK;
        }
    }
    return GM_OK;
}

// 0x80120544
// RR_Conveyer_GetRockVelocity(rock): the speed a rock is going at (the belt's, if it's resting on it)
int fn_80120544(gmThread* a_thread) {
    // NON-MATCHING: first draft
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_USER_PARAM(Struct_80021F3C*, lbl_804E6800, rockObject, 0);
    Struct_8011BED4* belt = fn_belt((Struct_80021F3C*)a_thread->ThisUser_NoChecks());
    if (belt == 0) {
        return GM_EXCEPTION;
    }
    float v[3];
    v[0] = 0.0f;
    v[1] = 0.0f;
    v[2] = 0.0f;
    unsigned int count = belt->unkB4.unk4;
    for (unsigned int i = 0; i < count; i++) {
        Struct_8011FA64_Rock* r = belt->unkB4.unk0[i];
        if (fn_getObject(r->unk0) == rockObject) {
            if (r->unk1D) {
                const RwV3d& p = rockObject->unk6C->unk10.unk30;
                v[0] = p.x;
                v[1] = p.y;
                v[2] = p.z;
                if (v[0] < belt->unk90) {
                    v[0] = belt->unk28.unk20 * belt->unk28.unk24;
                    v[1] = 0.0f;
                    v[2] = 0.0f;
                } else {
                    v[0] = -belt->unk28.unk20 * belt->unk28.unk24;
                    v[1] = 0.0f;
                    v[2] = 0.0f;
                }
            } else {
                v[0] = r->unk4.x;
                v[1] = r->unk4.y;
                v[2] = r->unk4.z;
            }
            break;
        }
    }
    gmVector3_Push(a_thread, v);
    return GM_OK;
}

// 0x8012072C
// RR_Conveyer_SetBeltSpeedMultiplier(multiplier): how much faster the belt goes
int fn_8012072C(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_FLOAT_PARAM(multiplier, 0);
    Struct_8011BED4* belt = fn_belt((Struct_80021F3C*)a_thread->ThisUser_NoChecks());
    if (belt == 0) {
        return GM_EXCEPTION;
    }
    belt->unk28.unk24 = multiplier;
    return GM_OK;
}

// 0x80120838
// RR_Conveyer_AppleCloud(range): puts the characters near the belt's end in their lever state
int fn_80120838(gmThread* a_thread) {
    // NON-MATCHING: first draft
    GM_CHECK_NUM_PARAMS(2);
    GM_CHECK_USER_PARAM(Struct_80021F3C*, lbl_804E6800, cloud, 0);
    GM_CHECK_FLOAT_PARAM(range, 1);
    Struct_8011BED4* belt = fn_belt((Struct_80021F3C*)a_thread->ThisUser_NoChecks());
    if (belt == 0) {
        return GM_EXCEPTION;
    }
    float x = cloud->unk6C->unk10.unk30.x;
    for (int i = 0; i < belt->unk28.unk0; i++) {
        Struct_80021F3C* player = fn_getObject(belt->unk28.unk4[i]);
        if (player != 0 && fabsf(player->unk6C->unk10.unk30.x - x) < range &&
            (unsigned int)player->fn_vt44() == 0x3D) {
            ((Struct_80117AE0*)player->unk34)->fn_80117F58(3);
        }
    }
    return GM_OK;
}

// 0x80120A18
// RR_Conveyer_SetScoreDelayTimer(time): how long a landed rock waits before it scores
int fn_80120A18(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_FLOAT_PARAM(time, 0);
    Struct_8011BED4* belt = fn_belt((Struct_80021F3C*)a_thread->ThisUser_NoChecks());
    if (belt == 0) {
        return GM_EXCEPTION;
    }
    belt->unk28.unk34 = time;
    return GM_OK;
}

// 0x80120B24
// Registers the scripts' functions for the conveyer
void fn_80120B24(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(lbl_804E6800, lbl_8039BE68, 7);
}
