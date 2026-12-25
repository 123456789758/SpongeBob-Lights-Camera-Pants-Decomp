// Charge!: The part of the object of type 0x91: it watches three flattening charge objects, and
// calls OnActivate and OnDeactivate as they come to share a checkpoint and stop. The file name and
// the names in it are made up.
// NON-MATCHING: 1 function
#include "game/minigames/chumbucket/charge/unk_802B7A3C.h"
#include "game/minigames/chumbucket/charge/unk_802B6AFC.h"
#include "game/system/unk_800CACC4.h"
#include "game/system/unk_800DA9D0.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/memory/unk_8009597C.h"
#include "game/system/unk_800DA790.h"
#include "gmCallScript.h"

// 0x802B7A3C
Struct_802B7AA4::~Struct_802B7AA4()
{
}

// 0x802B7AA4
Struct_802B7AA4* fn_802B7AA4(Struct_80021F3C* o, Struct_80022270* data)
{
    // NON-MATCHING: first draft
    Struct_802B7AA4* part = (Struct_802B7AA4*)fn_800959F4(sizeof(Struct_802B7AA4), 0);
    new (part) Struct_802B7AA4;
    part->fn_vt10(o);
    const char* const* names = (const char* const*)data;
    part->unk28[0] = names[0x78 / 4];
    part->unk28[1] = names[0x7C / 4];
    part->unk28[2] = names[0x80 / 4];
    fn_802B8338(lbl_804E6770);
    return part;
}

// 0x802B7B98
void Struct_802B7AA4::fn_vt0C()
{
    this->~Struct_802B7AA4();
    fn_80095A24(this);
}

// 0x802B7BDC
bool Struct_802B7AA4::fn_vt14()
{
    for (int i = 0; i < 3; i++) {
        Struct_80021F3C* o = Struct_80023F8C::unk4->unk50->fn_8005E4E0(unk28[i]);
        if (o->fn_vt44() == 0x90u) {
            unk34[i] = o;
            fn_802B7108(o->unk34, Struct_80023F8C::unk4);
        }
    }
    return true;
}

// 0x802B7C7C
void Struct_802B7AA4::fn_vt2C(float dt)
{
    if (unk40[0] == 0) {
        char name[0x10];
        Struct_80021F3C* a = fn_getObject(unk34[0]);
        if (a != 0) {
            Struct_8002CE84* part = a->unk34;
            if (*fn_802B7220(part) != 0) {
                strcpy(name, fn_802B7220(part));
                Struct_80021F3C* b = fn_getObject(unk34[1]);
                if (b != 0 && strcmp(name, fn_802B7220(b->unk34)) == 0) {
                    Struct_80021F3C* c = fn_getObject(unk34[2]);
                    if (c != 0 && strcmp(name, fn_802B7220(c->unk34)) == 0) {
                        strcpy(unk40, name);
                        Struct_80021F3C* o = Struct_80023F8C::unk4;
                        Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
                        if (script != 0) {
                            if (gmCallScript::BeginObject("OnActivate", &script->unk18,
                                                          script->fn_8004724C())) {
                                gmCallScript::Thread()->m_user = (int)o;
                                gmCallScript::AddParamString(unk40);
                                gmCallScript::End();
                            }
                        }
                    }
                }
            }
        }
    } else {
        char name[0x10];
        bool same = false;
        Struct_80021F3C* a = fn_getObject(unk34[0]);
        if (a != 0) {
            Struct_8002CE84* part = a->unk34;
            if (*fn_802B7220(part) != 0) {
                strcpy(name, fn_802B7220(part));
                Struct_80021F3C* b = fn_getObject(unk34[1]);
                if (b != 0 && strcmp(name, fn_802B7220(b->unk34)) == 0) {
                    Struct_80021F3C* c = fn_getObject(unk34[2]);
                    if (c != 0 && strcmp(name, fn_802B7220(c->unk34)) == 0) {
                        same = true;
                    }
                }
            }
        }
        if (!same) {
            unk40[0] = 0;
            Struct_80021F3C* o = Struct_80023F8C::unk4;
            Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
            if (script != 0) {
                if (gmCallScript::BeginObject("OnDeactivate", &script->unk18,
                                              script->fn_8004724C())) {
                    gmCallScript::Thread()->m_user = (int)o;
                    gmCallScript::End();
                }
            }
        }
    }
}

// 0x802B8338
void fn_802B8338(gmMachine* a_machine)
{
}
