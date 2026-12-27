// The file name is made up (the original's isn't known).
// An object's animation part: a blender playing the object's animations (two on each set of bones,
// the newer fading in over the older), blending them into the hierarchy at most 30 times a second
// when it's asked to, keeping the frames attached to bones with them, and passing the animations'
// events on (to the object's UV animations and its script's OnAnimEvent). Then the scripts'
// functions for playing animations on objects and for the AnimInstances they get back. The names
// are made up.
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/animation/unk_8001C9D4.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/files/unk_80063AFC.h"
#include "game/rendering/unk_800AB6D8.h"
#include "gmCallScript.h"
#include "gmThread.h"
#include "gmMachine.h"
#include <math.h>
#include <stdio.h>
#include <new>
#include <stdlib.h>
#include <string.h>

// The object's UV animations: plays (looping or not), stops, pauses, resumes and sets the time of
// the one with the given name
// The limits an animation's weight is kept to
#pragma explicit_zero_data on
float lbl_804E54A0 = 0.0f;
#pragma explicit_zero_data off
float lbl_804E54A4 = 1.0f;

// The scripts' type for the animations
gmType lbl_804E67A8;

// 0x8002A758
Struct_8001DA18::~Struct_8001DA18() {}

// 0x8002A7D8
void Struct_8001DA18::fn_vt0C() {
    fn_8001C704();
    this->~Struct_8001DA18();
    fn_80095A24(this);
}

// 0x8002A828
Struct_8001DA18* fn_8002A828() {
    Struct_8001DA18* p = (Struct_8001DA18*)fn_800959F4(sizeof(Struct_8001DA18), 0);
    new (p) Struct_8001DA18;
    return p;
}

// 0x8002A8C0
void Struct_8001DA18::fn_8002A8C0(Struct_80021F3C* o, RpHAnimHierarchy* h, RpSkin* skin,
                                  bool modelling) {
    fn_vt10(o);
    fn_8001C01C(h, skin, modelling);
    for (int i = 0; i < 8; i++) {
        unk70[0][i] = 0;
        unk70[1][i] = 0;
    }
}

// 0x8002A978
int Struct_8001DA18::fn_vt58(Struct_8001E37C** out, int mask, int max) {
    int n = 0;
    for (int i = 0; mask != 0; mask >>= 1, i++) {
        if ((mask & 1) && unk70[0][i] != 0) {
            out[n++] = unk70[0][i];
            if (n == max) {
                return n;
            }
            if (unk70[1][i] != 0) {
                out[n++] = unk70[1][i];
                if (n == max) {
                    return n;
                }
            }
        }
    }
    return n;
}

// 0x8002A9F4
void Struct_8001DA18::fn_vt5C(float time, int mask) {
    for (int i = 0; i < 8; i++) {
        for (int j = 0; j < 2; j++) {
            Struct_8001E37C* a = unk70[j][i];
            if (a == 0) {
                break;
            }
            a->unk28 = 0.001f + time;
            if (!(a->unk14 & 2)) {
                a->fn_setPhase(1.0f);
            }
        }
    }
    if (time < 0.01f) {
        fn_vt2C(1.0f);
    }
}

// The set of bones an animation moves (the lowest bit of its mask)
static inline int fn_set(unsigned int mask) {
    int i = 0;
    while (mask >>= 1) {
        i++;
    }
    return i;
}

// 0x8002AAB8
Struct_8001E37C* Struct_8001DA18::fn_vt60(Struct_8001BDBC* anim, int x, bool keepPhase) {
    int set = fn_set(anim->unk0);
    // Which slot to play it in: an empty one, or the one fading out soonest
    float best = 3.4028235e38f;
    int slot = -1;
    for (int i = 0; i < 2; i++) {
        Struct_8001E37C* cur = unk70[i][set];
        if (cur == 0) {
            slot = i;
            break;
        }
        if (cur->unk28 > 0.0f && (slot < 0 || cur->unk30 < best)) {
            slot = i;
            best = cur->unk30;
        }
    }
    if (slot >= 0) {
        Struct_8001E37C* a = fn_8001C56C(anim, x);
        if (a == 0) {
            return 0;
        }
        float phase;
        if (slot > 0) {
            phase = unk70[0][set]->fn_phase();
        } else {
            phase = -1.0f;
        }
        if (unk70[slot][set] != 0) {
            fn_8001C6A0(unk70[slot][set]);
            slot = -1;
            for (int i = 0; i < 2; i++) {
                if (unk70[i][set] == 0) {
                    slot = i;
                    break;
                }
            }
        }
        if (keepPhase && phase >= 0.0f) {
            a->fn_setPhase(phase);
        }
        unk70[slot][set] = a;
        unkB4 = 1.033335f;
        return a;
    }
    return 0;
}

// 0x8002AC78
void Struct_8001DA18::fn_vt64(float time, int mask) {
    for (int i = 0; mask != 0; mask >>= 1, i++) {
        if (mask & 1) {
            for (int j = 0; j < 2; j++) {
                if (unk70[j][i] == 0) {
                    break;
                }
                unk70[j][i]->fn_8001E928(time);
            }
        }
    }
}

// 0x8002AD10
void Struct_8001DA18::fn_vt68(float speed, int mask) {
    for (int i = 0; mask != 0; mask >>= 1, i++) {
        if ((mask & 1) && unk70[0][i] != 0) {
            unk70[0][i]->unk2C = speed;
            if (unk70[1][i] != 0) {
                unk70[1][i]->unk2C = speed;
            }
        }
    }
}

// 0x8002AD50
bool Struct_8001DA18::fn_vt78() {
    if (unkB0 != 0) {
        if (!unkB0->unkCC && Struct_80023F8C::unk4 != 0 && !Struct_80023F8C::unk4->unk10) {
            return false;
        }
        return unkB0->fn_8001D6A8();
    }
    return true;
}

// 0x8002ADB4
void Struct_8001DA18::fn_vt2C(float dt) {
    Struct_8001BF64::fn_8001C124(dt);
    if (unkB8) {
        const float step = 0.033335f;
        unkB4 += dt;
        if (unkB4 >= step) {
            unkB4 = fmod(unkB4, step);
            unkB9 = false;
        }
    } else {
        unkB9 = false;
    }
}

// 0x8002AE48
bool Struct_8001DA18::fn_8001C1EC() {
    if (!unkB9) {
        bool ok = Struct_8001BF64::fn_8001C1EC();
        unkB9 = true;
        // Moves the frames attached to bones to them
        Struct_8002CF54* children = Struct_80023F8C::unk4->unk3C;
        if (children != 0) {
            for (Struct_8002CF54* c = children->fn_80023FC0(); c != 0; c = c->fn_80023FAC()) {
                if (c->unk24 != 0 && Struct_8001BF64::unk4->unk4 >= c->unk1E) {
                    int index = c->unk1E;
                    Struct_8002B0CC_M bone = *(Struct_8002B0CC_M*)&fn_8032C22C(Struct_8001BF64::unk4)[index];
                    Struct_8002B0CC_M m = *(Struct_8002B0CC_M*)RwFrameGetLTM(Struct_80023F8C::unk4->unk6C);
                    RwMatrixTransform((RwMatrixTag*)&m, (RwMatrixTag*)&bone, 1);
                    c->unk24->unk10 = *(RwMatrixTag*)&m;
                    RwFrameUpdateObjects(c->unk24);
                }
            }
        }
        return ok;
    }
    return true;
}

// 0x8002B0CC
Struct_80007C74 Struct_8001DA18::fn_8002B0CC(int bone, bool local) {
    fn_8001C1EC();
    if (Struct_8001BF64::unk4->unk4 >= bone) {
        Struct_8002B0CC_M b = *(Struct_8002B0CC_M*)&fn_8032C22C(Struct_8001BF64::unk4)[bone];
        if (local) {
            return Struct_80007C74(b.unk30);
        }
        Struct_8002B0CC_M m = *(Struct_8002B0CC_M*)RwFrameGetLTM(Struct_80023F8C::unk4->unk6C);
        RwMatrixTransform((RwMatrixTag*)&m, (RwMatrixTag*)&b, 1);
        return Struct_80007C74(m.unk30);
    }
    if (local) {
        return Struct_80007C74(0.0f, 0.0f, 0.0f);
    }
    RwMatrixTag* ltm = RwFrameGetLTM(Struct_80023F8C::unk4->unk6C);
    return Struct_80007C74(ltm->pos);
}

// The vector's default constructor does nothing
inline Struct_80007C74::Struct_80007C74() {}

// 0x8002B2E4
Struct_8002B0CC_X Struct_8001DA18::fn_8002B2E4(int bone, bool local) {
    fn_8001C1EC();
    if (Struct_8001BF64::unk4->unk4 >= bone) {
        Struct_8002B0CC_M b = *(Struct_8002B0CC_M*)&fn_8032C22C(Struct_8001BF64::unk4)[bone];
        if (local) {
            return b;
        }
        Struct_8002B0CC_M m = *(Struct_8002B0CC_M*)RwFrameGetLTM(Struct_80023F8C::unk4->unk6C);
        RwMatrixTransform((RwMatrixTag*)&m, (RwMatrixTag*)&b, 1);
        return m;
    }
    if (local) {
        return Struct_8002B0CC_X(0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    }
    return *(Struct_8002B0CC_M*)RwFrameGetLTM(Struct_80023F8C::unk4->unk6C);
}

// 0x8002B66C
void Struct_8001DA18::fn_8001C9D0(Struct_8001E37C* a) {
    int set = fn_set(a->unk8->unk0);
    for (int i = 0; i < 2; i++) {
        if (unk70[i][set] == a) {
            // The ones after it move down
            for (; i < 1; i++) {
                unk70[i][set] = unk70[i + 1][set];
            }
            unk70[1][set] = 0;
            break;
        }
    }
    if (unkB0 != 0) {
        unkB0->fn_8001D1B0(a);
    }
}

// Sets the time of the UV animation with the given name to a frame's
static void fn_setUVAnimFrame(Struct_80021F3C* o, const char* name, float time) {
    time = time * 0.033333335f;
    fn_800AC244(o->unk38->fn_vt58(), name, time);
}

// 0x8002B778
void Struct_8001DA18::fn_8001C9CC(Struct_8001E37C* a, const char* event) {
    if (unkB0 != 0) {
        unkB0->fn_8001D288(a, event);
    }
    // The UV animation events (only from animations playing at full weight)
    if (strstr(event, "UVAnim") != 0 && Struct_80023F8C::unk4->unk38 != 0 && Struct_80023F8C::unk4->unk38->fn_vt58() != 0 && a != 0 &&
        a->unk28 < 1e-6f) {
        if (strncmp(event, "PlayUVAnim", strlen("PlayUVAnim")) == 0) {
            const char* args = event + strlen("PlayUVAnim");
            if (*args != '(') {
                return;
            }
            char* end = strchr(args, ',');
            if (end == 0) {
                return;
            }
            *end = '\0';
            int loop = atoi(end + 1);
            fn_800AC084(Struct_80023F8C::unk4->unk38->fn_vt58(), args + 1, loop > 0);
            *end = ',';
            return;
        }
        if (strncmp(event, "StopUVAnim", strlen("StopUVAnim")) == 0) {
            const char* args = event + strlen("StopUVAnim");
            if (*args != '(') {
                return;
            }
            char* end = strchr(args, ')');
            if (end == 0) {
                return;
            }
            *end = '\0';
            fn_800AC174(Struct_80023F8C::unk4->unk38->fn_vt58(), args + 1);
            *end = ')';
            return;
        }
        if (strncmp(event, "PauseUVAnim", strlen("PauseUVAnim")) == 0) {
            const char* args = event + strlen("PauseUVAnim");
            if (*args != '(') {
                return;
            }
            char* end = strchr(args, ')');
            if (end == 0) {
                return;
            }
            *end = '\0';
            fn_800ABF08(Struct_80023F8C::unk4->unk38->fn_vt58(), args + 1);
            *end = ')';
            return;
        }
        if (strncmp(event, "ResumeUVAnim", strlen("ResumeUVAnim")) == 0) {
            const char* args = event + strlen("ResumeUVAnim");
            if (*args != '(') {
                return;
            }
            char* end = strchr(args, ')');
            if (end == 0) {
                return;
            }
            *end = '\0';
            fn_800ABFC4(Struct_80023F8C::unk4->unk38->fn_vt58(), args + 1);
            *end = ')';
            return;
        }
        if (strncmp(event, "SetUVAnimTime", strlen("SetUVAnimTime")) == 0) {
            const char* args = event + strlen("SetUVAnimTime");
            if (*args != '(') {
                return;
            }
            char* end = strchr(args, ',');
            if (end == 0) {
                return;
            }
            *end = '\0';
            float time = atof(end + 1);
            fn_800AC244(Struct_80023F8C::unk4->unk38->fn_vt58(), args + 1, time);
            *end = ',';
            return;
        }
        if (strncmp(event, "SetUVAnimFrame", strlen("SetUVAnimFrame")) == 0) {
            const char* args = event + strlen("SetUVAnimFrame");
            if (*args != '(') {
                return;
            }
            char* end = strchr(args, ',');
            if (end == 0) {
                return;
            }
            *end = '\0';
            fn_setUVAnimFrame(Struct_80023F8C::unk4, args + 1, atof(end + 1));
            *end = ',';
            return;
        }
    }
    // The object's script hears about it
    Struct_8004729C* script = Struct_80023F8C::unk4->unk24;
    if (script != 0) {
        if (gmCallScript::BeginObject("OnAnimEvent", &script->unk18, script->fn_8004724C(), false)) {
            gmCallScript::Thread()->m_user = (int)Struct_80023F8C::unk4;
            gmCallScript::AddParamString(event);
            gmCallScript::End();
        }
    }
}

// 0x8002BE34
// Finds the hierarchy among a frame's children
static RwFrame* fn_8002BE34(RwFrame* frame, void* data) {
    RpHAnimHierarchy* h = RpHAnimFrameGetHierarchy(frame);
    if (h == 0) {
        RwFrameForAllChildren(frame, fn_8002BE34, data);
        return frame;
    }
    *(RpHAnimHierarchy**)data = h;
    return 0;
}

// 0x8002BE98
RpHAnimHierarchy* fn_8002BE98(RpClump* clump) {
    RpHAnimHierarchy* h = 0;
    RwFrameForAllChildren(static_cast<RwFrame*>(clump->object.parent), fn_8002BE34, &h);
    return h;
}

// 0x8002BED4
static RpAtomic* fn_8002BED4(RpAtomic* atomic, void* h) {
    RpSkinAtomicSetHAnimHierarchy(atomic, (RpHAnimHierarchy*)h);
    return atomic;
}

// 0x8002BF04
bool fn_8002BF04(RpClump* clump, RpHAnimHierarchy* h) {
    RpClumpForAllAtomics(clump, fn_8002BED4, h);
    return true;
}

// 0x8002BF34
// Finds the skin of the first atomic that has a geometry
static RpAtomic* fn_8002BF34(RpAtomic* atomic, void* data) {
    RpGeometry* geometry = atomic->geometry;
    if (geometry != 0) {
        *(RpSkin**)data = RpSkinGeometryGetSkin(geometry);
        return 0;
    }
    return atomic;
}

// 0x8002BF78
RpSkin* fn_8002BF78(RpClump* clump) {
    RpSkin* skin = 0;
    RpClumpForAllAtomics(clump, fn_8002BF34, &skin);
    return skin;
}

// Prints an event's time and name. The linker stripped it: only its strings are left in the
// original's data, and what it did is a guess
void fn_printAnimEvent(float time, const char* name) {
    if (name == 0) {
        name = "";
    }
    printf("%f %s\n", time, name);
}

// The scripts' functions for objects

// 0x8002BFB0
// CanAnimate(): whether the object has an animation part
int fn_8002BFB0(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o->unk30 != 0) {
        a_thread->PushInt(1);
    }
    return GM_OK;
}

// Reads a script function's on/off parameter
static inline int fn_flagParam(gmThread* a_thread, int param, int def) {
    return a_thread->ParamInt(param, def);
}

// o's animation
static inline Struct_8001DA18* fn_animOf(Struct_80021F3C* o) {
    Struct_8001DA18* anim = o->unk30;
    return anim;
}

// 0x8002C00C
// PlayAnimation(name, stopOthers = 1, cycle = 1, blendIn = 0.1, x = 0, weight = 1): plays an
// animation on the object, and returns its AnimInstance
int fn_8002C00C(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(name, 0);
    int stopOthers = fn_flagParam(a_thread, 1, 1);
    int cycle = fn_flagParam(a_thread, 2, 1);
    float blendIn = a_thread->ParamFloat(3, 0.1f);
    float x = a_thread->ParamFloat(4, 0.0f);
    float weight = a_thread->ParamFloat(5, 1.0f);
    Struct_8006784C* r = fn_8006784C(name);
    if (r != 0) {
        Struct_8001BDBC* anim = static_cast<Struct_8001BDBC*>(r->fn_80067BF0());
        Struct_8001DA18* e = fn_animOf(o);
        if (e != 0 && anim != 0) {
            if (stopOthers) {
                e->fn_vt5C(0.1f, anim->unk0);
            }
            Struct_8001E37C* a = e->fn_vt60(anim, -1, true);
            if (a != 0) {
                a->unk24 = blendIn;
                a->unk28 = x;
                a->unk34 = fn_clamp(weight, lbl_804E54A0, lbl_804E54A4);
                if (cycle) {
                    a->unk14 |= 2;
                }
                a_thread->PushUser(a->fn_8001E950());
                return GM_OK;
            }
        }
    }
    return GM_EXCEPTION;
}

// 0x8002C30C
// StopAnimations(time = 0.1): fades all the object's animations out
int fn_8002C30C(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    float time = a_thread->ParamFloat(0, 0.1f);
    Struct_8001DA18* e = o->unk30;
    if (e != 0) {
        e->fn_vt5C(time, -1);
        a_thread->PushInt(1);
    }
    return GM_OK;
}

// 0x8002C404
// SetThinkWhenVisible(on = 1)
int fn_8002C404(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    int on = a_thread->ParamInt(0, 1);
    Struct_8001DA18* e = o->unk30;
    if (e != 0) {
        if (on) {
            e->Struct_8002CE84::unk24 |= 8;
        } else {
            e->Struct_8002CE84::unk24 &= ~8;
        }
    }
    return GM_OK;
}

gmFunctionEntry lbl_803935B8[] = {
    {"CanAnimate", fn_8002BFB0},
    {"PlayAnimation", fn_8002C00C},
    {"StopAnimations", fn_8002C30C},
    {"SetThinkWhenVisible", fn_8002C404},
};

// The scripts' functions for AnimInstances

// 0x8002C48C
// An AnimInstance's animation has gone
static void fn_8002C48C(gmMachine* a_machine, gmUserObject* a_object, gmuint32 a_mark) {
    if (a_object->m_user == 0) {
        return;
    }
    static_cast<Struct_8001E37C*>(a_object->m_user)->unk38 = 0;
}

// 0x8002C4A4
// IsValid()
int fn_8002C4A4(gmThread* a_thread) {
    Struct_8001E37C* a = (Struct_8001E37C*)a_thread->ThisUserCheckType(lbl_804E67A8);
    if (a != 0) {
        a_thread->PushInt(1);
    } else {
        a_thread->PushInt(0);
    }
    return GM_OK;
}

// 0x8002C55C
// GetTime()
int fn_8002C55C(gmThread* a_thread) {
    Struct_8001E37C* a = (Struct_8001E37C*)a_thread->ThisUserCheckType(lbl_804E67A8);
    if (a != 0) {
        a_thread->PushFloat(a->unk18);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8002C5EC
// GetDuration()
int fn_8002C5EC(gmThread* a_thread) {
    Struct_8001E37C* a = (Struct_8001E37C*)a_thread->ThisUserCheckType(lbl_804E67A8);
    if (a != 0) {
        a_thread->PushFloat(a->unk8->unk8);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8002C680
// Stop()
int fn_8002C680(gmThread* a_thread) {
    Struct_8001E37C* a = (Struct_8001E37C*)a_thread->ThisUserCheckType(lbl_804E67A8);
    if (a != 0) {
        a->fn_setPhase(1.0f);
        a->unk28 = 0.0001f;
        return GM_OK;
    }
    return GM_OK;
}

// 0x8002C704
// SetSpeed(speed = 1)
int fn_8002C704(gmThread* a_thread) {
    Struct_8001E37C* a = (Struct_8001E37C*)a_thread->ThisUserCheckType(lbl_804E67A8);
    float speed = a_thread->ParamFloat(0, 1.0f);
    if (a != 0) {
        a->unk2C = speed;
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8002C7D0
// SetProgress(phase = 0)
int fn_8002C7D0(gmThread* a_thread) {
    Struct_8001E37C* a = (Struct_8001E37C*)a_thread->ThisUserCheckType(lbl_804E67A8);
    float phase = a_thread->ParamFloat(0, 0.0f);
    if (a != 0) {
        a->fn_setPhase(phase);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8002C8B0
// SetCycle(on = 1)
int fn_8002C8B0(gmThread* a_thread) {
    Struct_8001E37C* a = (Struct_8001E37C*)a_thread->ThisUserCheckType(lbl_804E67A8);
    int on = a_thread->ParamInt(0, 1);
    if (a != 0) {
        if (on) {
            a->unk14 |= 2;
        } else {
            a->unk14 &= ~2;
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8002C968
// SetReverse(on = 1)
int fn_8002C968(gmThread* a_thread) {
    Struct_8001E37C* a = (Struct_8001E37C*)a_thread->ThisUserCheckType(lbl_804E67A8);
    int on = a_thread->ParamInt(0, 1);
    if (a != 0) {
        if (on) {
            a->unk14 |= 4;
        } else {
            a->unk14 &= ~4;
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8002CA20
// SetRootRotation(on = 1)
int fn_8002CA20(gmThread* a_thread) {
    Struct_8001E37C* a = (Struct_8001E37C*)a_thread->ThisUserCheckType(lbl_804E67A8);
    int on = a_thread->ParamInt(0, 1);
    if (a != 0) {
        if (on) {
            a->unk14 &= ~0x100;
        } else {
            a->unk14 |= 0x100;
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8002CAD8
// SetBlendOutAfter(on = 1)
int fn_8002CAD8(gmThread* a_thread) {
    Struct_8001E37C* a = (Struct_8001E37C*)a_thread->ThisUserCheckType(lbl_804E67A8);
    int on = a_thread->ParamInt(0, 1);
    if (a != 0) {
        if (on) {
            a->unk14 |= 8;
        } else {
            a->unk14 &= ~8;
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8002CB90
// SetTarget(weight = 1, blendIn = 0.1, x = 0)
int fn_8002CB90(gmThread* a_thread) {
    Struct_8001E37C* a = (Struct_8001E37C*)a_thread->ThisUserCheckType(lbl_804E67A8);
    float weight = a_thread->ParamFloat(0, 1.0f);
    float blendIn = a_thread->ParamFloat(1, 0.1f);
    float x = a_thread->ParamFloat(2, 0.0f);
    if (a != 0) {
        a->unk34 = fn_clamp(weight, lbl_804E54A0, lbl_804E54A4);
        a->unk24 = blendIn;
        a->unk28 = x;
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8002CD48
// SetEvents(on = 0)
int fn_8002CD48(gmThread* a_thread) {
    Struct_8001E37C* a = (Struct_8001E37C*)a_thread->ThisUserCheckType(lbl_804E67A8);
    int on = a_thread->ParamInt(0, 0);
    if (a != 0) {
        if (!on) {
            a->unk14 |= 0x10;
        } else {
            a->unk14 &= ~0x10;
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

gmFunctionEntry lbl_803935D8[] = {
    {"IsValid", fn_8002C4A4},
    {"GetTime", fn_8002C55C},
    {"GetDuration", fn_8002C5EC},
    {"Stop", fn_8002C680},
    {"SetSpeed", fn_8002C704},
    {"SetProgress", fn_8002C7D0},
    {"SetCycle", fn_8002C8B0},
    {"SetReverse", fn_8002C968},
    {"SetRootRotation", fn_8002CA20},
    {"SetBlendOutAfter", fn_8002CAD8},
    {"SetTarget", fn_8002CB90},
    {"SetEvents", fn_8002CD48},
};

// 0x8002CE00
void fn_8002CE00(gmMachine* a_machine, int a_type) {
    a_machine->RegisterTypeLibrary(a_type, lbl_803935B8, 4);
    lbl_804E67A8 = a_machine->CreateUserType("AnimInstance");
    a_machine->RegisterUserCallbacks(lbl_804E67A8, 0, fn_8002C48C, 0);
    a_machine->RegisterTypeLibrary(lbl_804E67A8, lbl_803935D8, 12);
}
