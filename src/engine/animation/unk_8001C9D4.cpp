// The file name is made up (the original's isn't known).
// The animation controller: a game object's named animations, cross-faded by weight (a set of them
// can be swapped in by name), and the scripts' functions for playing one of their own over them.
// The names are made up.
// NON-MATCHING: 6 of 33 functions still differ (each has a note); several others differ only in
// their literal pools' names. The weak destructors of the custom animation and the slot array are
// extra copies (the original's linker stripped them).
#include "engine/animation/unk_8001C9D4.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "gmThread.h"
#include "gmMachine.h"
#include <extras.h>
#include <string.h>

#pragma explicit_zero_data on
float lbl_804E5438 = 0.0f;
#pragma explicit_zero_data off
float lbl_804E543C = 1.0f;

Struct_8001C9D4::Struct_8001C9D4() {
    unk0 = 0;
    unk4 = 0;
    unk8 = 0;
    unkC = -1.0f;
    unk14 = 0;
    unk18 = 0.0f;
    unk1C = -1.0f;
    unk20 = 0.0f;
    unk24 = 0;
    unk2C = -1;
    unk28 = "";
}

Struct_8001C9D4::~Struct_8001C9D4() {}

Struct_8001CAB8::Struct_8001CAB8() {
    unk14 = 0.0f;
    unk18 = 0.0f;
    unk1C = 0;
    unk20 = 0;
    unk24 = 0;
    unk28 = 0;
    unkCC = false;
    unkCD = false;
    unkD4 = 1.0f;
    unkCE = true;
    unk8C = false;
}

Struct_8001CAB8::~Struct_8001CAB8() {
    fn_8001D404();
    unk2C.fn_clear();
}

void Struct_8001CAB8::fn_8001CC78(float a, float b) {
    unk14 = a;
    unk18 = b;
}

void Struct_8001CAB8::fn_8001CC84() {
    fn_8001D404();
    fn_8001D77C(true);
    if (unk1C != 0) {
        unk1C(unk24);
    }
}

void Struct_8001CAB8::fn_8001CCD4(Struct_8001C9D4* s) {
    for (unsigned int i = 0; i < unk2C.unk4; i++) {
        if (unk2C.unk0[i] == s) {
            return;
        }
    }
    unk2C.fn_80009A94(s);
}

void Struct_8001CAB8::fn_8001CD68(Struct_8001C9D4* s) {
    unsigned int i;
    for (i = 0; i < unk2C.unk4; i++) {
        if (unk2C.unk0[i] == s) {
            break;
        }
    }
    if (i < unk2C.unk4) {
        unk2C.fn_eraseOrdered(i);
    }
}

void Struct_8001CAB8::fn_8001CE00(Struct_8001DA18* e) {
    unk28 = e;
    fn_8001D77C(false);
    fn_update();
}

void Struct_8001CAB8::fn_8001CE54() {
    if (unk3C.unk0 != 0) {
        // The scripts' animation takes over until it's nearly done
        Struct_8001E37C* a = unk3C.unk0->unk4;
        float phase = a != 0 ? a->fn_phase() : 0.0f;
        if (phase < 0.99f) {
            for (unsigned int i = 0; i < unk2C.unk4; i++) {
                unk2C.unk0[i]->unkC = -1.0f;
            }
        }
    } else if (!unkCE) {
        for (unsigned int i = 0; i < unk2C.unk4; i++) {
            unk2C.unk0[i]->unkC = -1.0f;
        }
    }
    for (unsigned int i = 0; i < unk2C.unk4; i++) {
        fn_8001D81C(unk2C.unk0[i], unk28);
    }
    unk28 = 0;
}

bool Struct_8001CAB8::fn_8001CF74(float t, Struct_8001C9D4* a, Struct_8001C9D4* b) {
    if (b != 0) {
        if (b->unk0 != 0 && a->unk0 != 0) {
            float end = b->unk0->unk14 * unkD4;
            if (t < end) {
                // Cross-fade from a to b
                float start = a->unk0->unk14 * unkD4;
                b->unkC = (t - start) / (end - start);
                a->unkC = 1.0f - b->unkC;
                if (a->unkC > 0.01f) {
                    b->unk24 = a;
                    a->fn_revive();
                } else {
                    a->unkC = -1.0f;
                }
                if (b->unkC > 0.01f) {
                    a->unk24 = b;
                    b->fn_revive();
                } else {
                    b->unkC = -1.0f;
                }
                return true;
            }
        }
    } else if (a->unk0 != 0) {
        a->unkC = 1.0f;
        return true;
    }
    return false;
}

void Struct_8001CAB8::fn_8001D09C(float t) {
    for (unsigned int i = 0; i < unk2C.unk4; i++) {
        fn_8001D14C(t, unk2C.unk0[i]);
    }
    if (t < 0.001f && unk28 != 0) {
        unk28->fn_vt5C(0.01f, -1);
    }
}

void Struct_8001CAB8::fn_8001D14C(float t, Struct_8001C9D4* s) {
    if (s->unk4 == 0) {
        return;
    }
    s->unk4->unk24 = 0.0f;
    s->unk4->unk28 = t;
    Struct_8001E37C* a = s->unk4;
    if (!(a->unk14 & 2)) {
        a->fn_setPhase(1.1f);
    }
    s->unk8 = s->unk4;
    s->unk4 = 0;
    s->unkC = -1.0f;
}

void Struct_8001CAB8::fn_8001D1B0(Struct_8001E37C* a) {
    for (unsigned int i = 0; i < unk2C.unk4; i++) {
        if (unk2C.unk0[i]->unk4 == a) {
            unk2C.unk0[i]->unk4 = 0;
        }
        if (unk2C.unk0[i]->unk8 == a) {
            unk2C.unk0[i]->unk8 = 0;
        }
    }
    if (unk3C.unk0 != 0 && a == unk3C.unk0->unk4) {
        // The scripts' animation has finished
        delete unk3C.unk0;
        unk3C.unk0 = 0;
        unk3C.unk4.fn_8006CA64("DONE");
    }
}

void Struct_8001CAB8::fn_8001D288(Struct_8001E37C* a, const char* event) {
    if (unk20 != 0) {
        for (unsigned int i = 0; i < unk2C.unk4; i++) {
            Struct_8001C9D4* s = unk2C.unk0[i];
            if ((s->unk4 == a || (unk8C && s->unk8 == a)) && unk20 != 0) {
                unk20(unk24, s, event);
            }
        }
    }
}

void Struct_8001CAB8::fn_8001D32C(const char* name) {
    if (name == 0 || *name == '\0') {
        return;
    }
    fn_8001D404();
    if (unk24 != 0 && unk24->unkC != 0 && unk24->unkC->unk50 != 0 &&
        unk24->unkC->unk50->unk14 != 0) {
        void* x = fn_8005D11C(unk24->unkC->unk50->unk14, name);
        if (x != 0) {
            unk90.fn_80064964(x);
            fn_80064490(&unk90);
            fn_80068914(true);
            fn_80064504();
            fn_80068914(false);
            unkCC = true;
            unkCD = false;
            unkD0 = name;
        }
    }
}

void Struct_8001CAB8::fn_8001D404() {
    if (unkCC) {
        unkCC = false;
        unkCD = false;
        if (unk24 != 0 && unk24->unkC != 0 && unk24->unkC->unk50 != 0) {
            // Stop the set's animations
            unkD0.fn_8009AE88();
            Struct_80097834* set = (Struct_80097834*)fn_80097834(unkD0.unk0);
            for (int i = 0; i < set->unk0; i++) {
                const char* name = ((Struct_80097834_Blend*)set->unk4)[i].unk0;
                for (unsigned int j = 0; j < unk2C.unk4; j++) {
                    if (stricmp(name, unk2C.unk0[j]->unk28.unk0) == 0) {
                        if (unk2C.unk0[j]->unk4 != 0) {
                            unk2C.unk0[j]->unk4->unk28 = unk2C.unk0[j]->unk20;
                            unk2C.unk0[j]->unk4 = 0;
                            unk2C.unk0[j]->unk8 = 0;
                        }
                        unk2C.unk0[j]->unk0 = 0;
                    }
                }
            }
        }
        unkD0 = "";
        fn_8006454C();
        fn_800644D4();
    }
}

void Struct_8001CAB8::fn_8001D548() {
    // NON-MATCHING: the axis mask is loaded into a register and and-ed, where this code gets a
    // rlwinm (MWCC always uses one for a constant mask, so the original had it in a variable)
    if (unk24 != 0 && unk24->unkC != 0 && unk24->unkC->unk50 != 0) {
        // Swap in the set's animations
        unkD0.fn_8009AE88();
        Struct_80097834* set = (Struct_80097834*)fn_80097834(unkD0.unk0);
        for (int i = 0; i < set->unk0; i++) {
            Struct_80097834_Anim* e = &((Struct_80097834_Anim*)set->unk4)[i];
            const char* name = e->unk0;
            const char* res = e->unk4;
            const char* axes = e->unk8;
            for (unsigned int j = 0; j < unk2C.unk4; j++) {
                Struct_8001C9D4* s = unk2C.unk0[j];
                if (stricmp(name, s->unk28.unk0) == 0) {
                    Struct_8006784C* r = fn_8006784C(res);
                    if (r != 0) {
                        s->unk0 = static_cast<Struct_8001BDBC*>(r->fn_80067BF0());
                    }
                    if (*axes != '\0') {
                        unsigned int flags = unk2C.unk0[j]->unk14 & ~0xE0;
                        for (const char* c = axes; *c != '\0'; c++) {
                            if (*c == 'x') {
                                flags |= 0x20;
                            } else if (*c == 'y') {
                                flags |= 0x40;
                            } else if (*c == 'z') {
                                flags |= 0x80;
                            }
                        }
                        unk2C.unk0[j]->unk14 = flags;
                    }
                    break;
                }
            }
        }
    }
    unkCD = true;
}

bool Struct_8001CAB8::fn_8001D6A8() {
    if (!unkCC) {
        return true;
    }
    fn_update();
    return unkCC && unkCD;
}

void Struct_8001CAB8::fn_8001D71C(float speed) {
    unkD4 = speed;
    for (unsigned int i = 0; i < unk2C.unk4; i++) {
        if (unk2C.unk0[i]->unk4 != 0) {
            unk2C.unk0[i]->unk4->unk2C = unkD4;
        }
        if (unk2C.unk0[i]->unk8 != 0) {
            unk2C.unk0[i]->unk8->unk2C = unkD4;
        }
    }
}

void Struct_8001CAB8::fn_8001D77C(bool reset) {
    // NON-MATCHING: register allocation (the index and the playing blend swap registers; the copy
    // inlined into fn_8001DA18 matches)
    for (unsigned int i = 0; i < unk2C.unk4; i++) {
        Struct_8001C9D4* s = unk2C.unk0[i];
        s->unk24 = 0;
        s->unk10 = s->unkC;
        if (reset) {
            s->unk0 = 0;
            s->unk4 = 0;
            s->unk8 = 0;
            s->unk18 = unk14;
            s->unk1C = -1.0f;
            s->unk20 = unk18;
            s->unk10 = -1.0f;
        }
        s->unkC = -1.0f;
        if (s->unk4 != 0) {
            s->unk4->unk2C = unkD4;
        }
        if (s->unk8 != 0) {
            s->unk8->unk2C = unkD4;
        }
    }
}

void Struct_8001CAB8::fn_8001D81C(Struct_8001C9D4* s, Struct_8001DA18* e) {
    if (s->unkC > -0.01f) {
        if (s->unk4 == 0) {
            // Start it
            if (s->unk0 == 0) {
                return;
            }
            s->unk4 = e->fn_vt60(s->unk0, -1, 1);
            if (s->unk4 != 0) {
                s->unk4->unk34 = fn_clamp(s->unkC, lbl_804E5438, lbl_804E543C);
                s->unk4->unk14 = s->unk14;
                s->unk4->unk24 = s->unk18;
                s->unk4->unk2C = unkD4;
                if (s->unk1C > 0.0f) {
                    s->unk4->unk28 = s->unk1C;
                }
                if (s->unk24 != 0) {
                    // In step with the one it's fading with
                    if (s->unk24->unk4 != 0) {
                        s->unk4->fn_setPhase(s->unk24->unk4->fn_phase());
                    }
                } else {
                    s->unk4->fn_setPhase(0.0f);
                }
            } else {
                s->unk4 = 0;
            }
        } else {
            s->unk4->unk34 = fn_clamp(s->unkC, lbl_804E5438, lbl_804E543C);
            if (s->unk24 != 0 && s->unk24->unk4 != 0) {
                s->unk4->fn_setPhase(s->unk24->unk4->fn_phase());
            }
        }
    } else {
        // Fade it out
        if (s->unk4 != 0) {
            s->unk8 = s->unk4;
            s->unk4->unk28 = s->unk20;
        }
        s->unk4 = 0;
    }
}

int fn_8001DA18(gmThread* a_thread) {
    // NON-MATCHING: register allocation (the object and the controller swap registers)
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0) {
        Struct_8001DA18* e = o->unk30;
        if (e != 0) {
            Struct_8001CAB8* c = e->unkB0;
            if (c != 0) {
                GM_CHECK_STRING_PARAM(name, 0);
                if (c->unk3C.unk0 != 0) {
                    return GM_EXCEPTION;
                }
                Struct_8006784C* r = fn_8006784C(name);
                if (r != 0) {
                    c->unk3C.unk0 = new Struct_8001C9D4;
                    c->unk3C.unk0->unk0 = static_cast<Struct_8001BDBC*>(r->fn_80067BF0());
                    c->unk3C.unk0->unkC = 1.0f;
                    c->unk3C.unk0->unk18 = 0.25f;
                    c->unk3C.unk0->unk1C = 0.25f;
                    if (c->unk3C.unk0->unk0 != 0) {
                        c->unk3C.unk0->unk0->unk0 = 0x20;
                        c->unk3C.unk0->unk14 = 8;
                        c->fn_8001D81C(c->unk3C.unk0, e);
                        c->fn_8001CE00(e);
                        c->fn_8001CE54();
                    } else {
                        return GM_EXCEPTION;
                    }
                    a_thread->PushUser(c->unk3C.unk4.fn_8006CA14());
                    return GM_OK;
                }
                return GM_EXCEPTION;
            }
            return GM_EXCEPTION;
        }
        return GM_EXCEPTION;
    }
    return GM_EXCEPTION;
}

int fn_8001DE64(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0) {
        Struct_8001DA18* e = o->unk30;
        if (e != 0) {
            Struct_8001CAB8* c = e->unkB0;
            if (c != 0) {
                if (c->unk3C.unk0 != 0 && c->unk3C.unk0->unk4 != 0) {
                    c->unk3C.unk0->unk4->fn_setPhase(1.0f);
                }
                return GM_OK;
            }
            return GM_EXCEPTION;
        }
        return GM_EXCEPTION;
    }
    return GM_EXCEPTION;
}

int fn_8001DEF4(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0) {
        Struct_8001DA18* e = o->unk30;
        if (e != 0) {
            Struct_8001CAB8* c = e->unkB0;
            if (c != 0 && c->unk3C.unk0 != 0 && c->unk3C.unk0->unk4 != 0) {
                a_thread->PushInt(1);
            }
        }
    }
    return GM_OK;
}

int fn_8001DF7C(gmThread* a_thread) {
    // NON-MATCHING: register allocation (the controller and the slot array swap registers)
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0) {
        Struct_8001DA18* e = o->unk30;
        if (e != 0) {
            Struct_8001CAB8* c = e->unkB0;
            if (c != 0) {
                GM_CHECK_FLOAT_PARAM(speed, 0);
                c->fn_8001D71C(speed);
                return GM_OK;
            }
            return GM_EXCEPTION;
        }
        return GM_EXCEPTION;
    }
    return GM_EXCEPTION;
}

int fn_8001E094(gmThread* a_thread) {
    // NON-MATCHING: register allocation (the argument count and the controller)
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0) {
        Struct_8001DA18* e = o->unk30;
        if (e != 0) {
            Struct_8001CAB8* c = e->unkB0;
            if (c != 0) {
                GM_CHECK_INT_PARAM(enable, 0);
                if (enable != 0) {
                    c->unkCE = true;
                } else {
                    c->unkCE = false;
                }
                return GM_OK;
            }
            return GM_EXCEPTION;
        }
        return GM_EXCEPTION;
    }
    return GM_EXCEPTION;
}

int fn_8001E12C(gmThread* a_thread) {
    // NON-MATCHING: register allocation (the controller, the index and the name)
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0) {
        Struct_8001DA18* e = o->unk30;
        if (e != 0) {
            Struct_8001CAB8* c = e->unkB0;
            if (c != 0) {
                GM_CHECK_STRING_PARAM(name, 0);
                float speed = 0.0f;
                for (unsigned int i = 0; i < c->unk2C.unk4; i++) {
                    Struct_8001C9D4* s = c->unk2C.unk0[i];
                    if (stricmp(name, s->unk28.unk0) == 0) {
                        if (s->unk0 != 0) {
                            speed = s->unk0->unk14;
                        }
                        break;
                    }
                }
                a_thread->PushFloat(speed);
                return GM_OK;
            }
            return GM_EXCEPTION;
        }
        return GM_EXCEPTION;
    }
    return GM_EXCEPTION;
}

gmFunctionEntry lbl_80393008[] = {
    {"AnimControllerPlayCustomAnim", fn_8001DA18},
    {"AnimControllerStopCustomAnim", fn_8001DE64},
    {"AnimControllerCustomAnimPlaying", fn_8001DEF4},
    {"AnimControllerSetPlaySpeed", fn_8001DF7C},
    {"AnimControllerEnable", fn_8001E094},
    {"AnimControllerGetMotionSpeed", fn_8001E12C},
};

void fn_8001E264(gmMachine* a_machine, gmType a_type) {
    a_machine->RegisterTypeLibrary(a_type, lbl_80393008, sizeof(lbl_80393008) / sizeof(lbl_80393008[0]));
}
