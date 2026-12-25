// The file name is made up (the original's isn't known).
// Most of the base widget's code (alpha with its parents, copying, its list of children, its
// effects), and the script functions of the widgets' type ("displayModule"): the plain widgets',
// and those of the text, sprite, slider, object, toggle, spinner and carousel widgets. The names
// are made up.
// NON-MATCHING: 11 functions
#include "game/ui/widgets/unk_801EB138.h"
#include "game/ui/unk_801E1008.h"
#include "game/ui/widgets/unk_80212DD4.h"
#include "game/minigames/goolagoon/surfrescgoo/unk_8021877C.h"
#include "game/ui/widgets/unk_8026DB58.h"
#include "game/ui/widgets/unk_8026E824.h"
#include "game/ui/widgets/unk_801F4F98.h"
#include "game/ui/widgets/unk_801F2C78.h"
#include "game/ui/widgets/unk_801F377C.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/objects/unk_80021BB0.h"
#include "gmThread.h"
#include "gmMachine.h"
#include "game/ui/widgets/unk_80262414.h"
#include "gmArrayLib.h"
#include <stdio.h>
#include <string.h>
#include <new>

// The script type of the widgets, and the copy of it their functions check against
gmType lbl_804E6A68;
gmType lbl_804E6A6C;

// The other widgets' script functions use these
// The i'th parameter as a float, or def if there isn't one (or it isn't a number)
static inline float fn_optFloat(gmThread* a_thread, int i, float def) {
    // NON-MATCHING: first draft
    if (i >= a_thread->GetNumParams()) {
        return def;
    }
    const gmVariable& v = a_thread->Param(i);
    if (v.m_type == GM_FLOAT) {
        return v.m_value.m_float;
    }
    if (v.m_type == GM_INT) {
        return (float)v.m_value.m_int;
    }
    return def;
}

// The jiggle properties' limits
#pragma push
#pragma explicit_zero_data on
float lbl_804E5E20 = 0.0f;
float lbl_804E5E24 = 1.0f;
float lbl_804E5E28 = 0.0f;
float lbl_804E5E2C = 1.0f;
#pragma pop

// 0x801EB138
// GetLayoutName: the name of its screen
int fn_801EB138(gmThread* a_thread) {
    Struct_801E8300* w = (Struct_801E8300*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(0);
        const Struct_8009A2A8& name = w->unk4 != 0 ? w->unk4->unk18 : Struct_8009A2A8::fn_empty();
        a_thread->PushNewString(name.unk0);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EB224
// GetName
int fn_801EB224(gmThread* a_thread) {
    Struct_801E8300* w = (Struct_801E8300*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushNewString(w->unk20.unk0);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EB2F8
// SetExtents: sets its size
int fn_801EB2F8(gmThread* a_thread) {
    Struct_801E8300* w = (Struct_801E8300*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(0);
        GM_CHECK_FLOAT_PARAM(x, 0);
        GM_CHECK_FLOAT_PARAM(y, 1);
        Struct_801F_Size size;
        size.unk0 = x;
        size.unk4 = y;
        w->fn_vt24(&size);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EB454
// GetExtents: its size
int fn_801EB454(gmThread* a_thread) {
    // NON-MATCHING: first draft
    Struct_801E8300* w = (Struct_801E8300*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(0);
        gmUserArray* array = gmUserArray_Create(a_thread->GetMachine(), 2);
        a_thread->PushNewUser(array, GM_ARRAY);
        float x = w->unk40.unk0;
        float y = w->unk40.unk4;
        gmVariable v;
        v.SetFloat(x);
        array->SetAt(0, v);
        v.SetFloat(y);
        array->SetAt(1, v);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EB5A0
// SetAlpha: fades to an alpha over a time
int fn_801EB5A0(gmThread* a_thread) {
    Struct_801E8300* w = (Struct_801E8300*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_FLOAT_PARAM(alpha, 0);
        w->fn_801E8CDC(alpha, fn_optFloat(a_thread, 1, 0.0f));
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EB6D4
// StopAlpha
int fn_801EB6D4(gmThread* a_thread) {
    Struct_801E8300* w = (Struct_801E8300*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(0);
        w->fn_801EACD8(0);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EB76C
// GetAlpha
int fn_801EB76C(gmThread* a_thread) {
    Struct_801E8300* w = (Struct_801E8300*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushFloat(w->unk54);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EB810
// SetFade
int fn_801EB810(gmThread* a_thread) {
    Struct_801E8300* w = (Struct_801E8300*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_FLOAT_PARAM(v, 0);
        w->unk58 = v;
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EB8E8
// GetFade
int fn_801EB8E8(gmThread* a_thread) {
    Struct_801E8300* w = (Struct_801E8300*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushFloat(w->unk58);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EB98C
// GetHierachyFade
int fn_801EB98C(gmThread* a_thread) {
    Struct_801E8300* w = (Struct_801E8300*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushFloat(w->fn_801EA3AC());
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EBA58
// SetRGB: changes its colour over a time
int fn_801EBA58(gmThread* a_thread) {
    Struct_801E8300* w = (Struct_801E8300*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(3);
        GM_CHECK_INT_PARAM(r, 0);
        GM_CHECK_INT_PARAM(g, 1);
        GM_CHECK_INT_PARAM(b, 2);
        float time = fn_optFloat(a_thread, 3, 0.0f);
        Struct_801F_Color color;
        color.unk0 = r;
        color.unk1 = g;
        color.unk2 = b;
        color.unk3 = 0;
        w->fn_801E8E20(&color, time);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EBBAC
// StopRGB
int fn_801EBBAC(gmThread* a_thread) {
    Struct_801E8300* w = (Struct_801E8300*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(0);
        w->fn_801EACD8(1);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EBC44
// SetScale: scales it over a time
int fn_801EBC44(gmThread* a_thread) {
    Struct_801E8300* w = (Struct_801E8300*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_FLOAT_PARAM(x, 0);
        float time = fn_optFloat(a_thread, 1, 0.0f);
        int mode = a_thread->ParamInt(2, 3);
        w->fn_801E96B8(x, x, time, mode);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EBDB4
// SetScaleX: scales it over a time
int fn_801EBDB4(gmThread* a_thread) {
    Struct_801E8300* w = (Struct_801E8300*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_FLOAT_PARAM(x, 0);
        float time = fn_optFloat(a_thread, 1, 0.0f);
        int mode = a_thread->ParamInt(2, 3);
        w->fn_801E9830(x, time, mode);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EBF20
// SetScaleY: scales it over a time
int fn_801EBF20(gmThread* a_thread) {
    Struct_801E8300* w = (Struct_801E8300*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_FLOAT_PARAM(x, 0);
        float time = fn_optFloat(a_thread, 1, 0.0f);
        int mode = a_thread->ParamInt(2, 3);
        w->fn_801E99A4(x, time, mode);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EC08C
// SetScaleXY: scales it over a time
int fn_801EC08C(gmThread* a_thread) {
    Struct_801E8300* w = (Struct_801E8300*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(2);
        GM_CHECK_FLOAT_PARAM(x, 0);
        GM_CHECK_FLOAT_PARAM(y, 1);
        float time = fn_optFloat(a_thread, 2, 0.0f);
        int mode = a_thread->ParamInt(3, 3);
        w->fn_801E96B8(x, y, time, mode);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EC24C
// StopScale
int fn_801EC24C(gmThread* a_thread) {
    Struct_801E8300* w = (Struct_801E8300*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(0);
        w->fn_801EACD8(2);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EC2E4
// GetScale
int fn_801EC2E4(gmThread* a_thread) {
    // NON-MATCHING: first draft
    Struct_801E8300* w = (Struct_801E8300*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(0);
        gmUserArray* array = gmUserArray_Create(a_thread->GetMachine(), 2);
        a_thread->PushNewUser(array, GM_ARRAY);
        gmVariable v;
        v.SetFloat(w->unk48);
        array->SetAt(0, v);
        v.SetFloat(w->unk4C);
        array->SetAt(1, v);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EC430
// SetThrob: makes its scale throb
int fn_801EC430(gmThread* a_thread) {
    Struct_801E8300* w = (Struct_801E8300*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_FLOAT_PARAM(min, 0);
        GM_CHECK_FLOAT_PARAM(max, 1);
        GM_CHECK_FLOAT_PARAM(period, 2);
        float time = fn_optFloat(a_thread, 3, 0.0f);
        if (period > 0.000001f) {
            w->fn_801E9B18(min, max, period, time);
            return GM_OK;
        }
    }
    return GM_EXCEPTION;
}

// 0x801EC618
// StopThrob
int fn_801EC618(gmThread* a_thread) {
    Struct_801E8300* w = (Struct_801E8300*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        w->fn_801E9C80(fn_optFloat(a_thread, 0, 0.0f));
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EC6FC
// SetWobble: makes it wobble
int fn_801EC6FC(gmThread* a_thread) {
    Struct_801E8300* w = (Struct_801E8300*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_FLOAT_PARAM(min, 0);
        GM_CHECK_FLOAT_PARAM(max, 1);
        GM_CHECK_FLOAT_PARAM(period, 2);
        float time = fn_optFloat(a_thread, 3, 0.0f);
        if (period > 0.000001f) {
            w->fn_801E9DB4(min, max, period, time);
            return GM_OK;
        }
    }
    return GM_EXCEPTION;
}

// 0x801EC8E4
// StopWobble
int fn_801EC8E4(gmThread* a_thread) {
    Struct_801E8300* w = (Struct_801E8300*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        w->fn_801E9F1C(fn_optFloat(a_thread, 0, 0.0f));
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EC9C8
// SetFlash
int fn_801EC9C8(gmThread* a_thread) {
    Struct_801E8300* w = (Struct_801E8300*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_FLOAT_PARAM(period, 0);
        if (period > 0.000001f) {
            w->fn_801EA050(period);
            return GM_OK;
        }
    }
    return GM_EXCEPTION;
}

// 0x801ECAAC
// StopFlash
int fn_801ECAAC(gmThread* a_thread) {
    Struct_801E8300* w = (Struct_801E8300*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        w->fn_801EA134(a_thread->ParamInt(0, 0) != 0);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801ECB70
// GetState: its loading state
int fn_801ECB70(gmThread* a_thread) {
    Struct_801E8300* w = (Struct_801E8300*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushInt(w->unk64);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801ECC14
// GetType
int fn_801ECC14(gmThread* a_thread) {
    Struct_801E8300* w = (Struct_801E8300*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushInt(w->fn_vt2C());
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801ECCEC
// GetPosition
int fn_801ECCEC(gmThread* a_thread) {
    // NON-MATCHING: first draft
    Struct_801E8300* w = (Struct_801E8300*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(0);
        gmUserArray* array = gmUserArray_Create(a_thread->GetMachine(), 2);
        a_thread->PushNewUser(array, GM_ARRAY);
        gmVariable v;
        v.SetFloat(w->unk24);
        array->SetAt(0, v);
        v.SetFloat(w->unk28);
        array->SetAt(1, v);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801ECE38
// SetPosition: moves it over a time
int fn_801ECE38(gmThread* a_thread) {
    Struct_801E8300* w = (Struct_801E8300*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(2);
        GM_CHECK_FLOAT_PARAM(x, 0);
        GM_CHECK_FLOAT_PARAM(y, 1);
        float time = fn_optFloat(a_thread, 2, 0.0f);
        int mode = a_thread->ParamInt(3, 3);
        w->fn_801E8F3C(x, y, time, mode);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801ECFF8
// StopPosition
int fn_801ECFF8(gmThread* a_thread) {
    Struct_801E8300* w = (Struct_801E8300*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(0);
        w->fn_801EACD8(4);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801ED090
// SetVisible: shows or hides it (and its children if asked)
int fn_801ED090(gmThread* a_thread) {
    Struct_801E8300* w = (Struct_801E8300*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_INT_PARAM(v, 0);
        w->fn_vt28(v != 0);
        if (a_thread->GetNumParams() > 1) {
            GM_CHECK_INT_PARAM(children, 1);
            if (children != 0) {
                for (int i = 0; i < (int)w->unkC.unk4; i++) {
                    w->fn_801EAB6C(i)->fn_vt28(v != 0);
                }
            }
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801ED1FC
// IsVisible
int fn_801ED1FC(gmThread* a_thread) {
    Struct_801E8300* w = (Struct_801E8300*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushInt(w->unk6D);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801ED2A0
// SetDisabled
int fn_801ED2A0(gmThread* a_thread) {
    Struct_801E8300* w = (Struct_801E8300*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_INT_PARAM(v, 0);
        if (v == 1) {
            w->unk6C = true;
        } else {
            w->unk6C = false;
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801ED350
// IsDisabled
int fn_801ED350(gmThread* a_thread) {
    Struct_801E8300* w = (Struct_801E8300*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushInt(w->unk6C);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801ED3F4
// SetUseLayout
int fn_801ED3F4(gmThread* a_thread) {
    Struct_801E8300* w = (Struct_801E8300*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_INT_PARAM(v, 0);
        if (v == 1) {
            w->unk6E = true;
        } else {
            w->unk6E = false;
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801ED4A4
// GetUseLayout
int fn_801ED4A4(gmThread* a_thread) {
    Struct_801E8300* w = (Struct_801E8300*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushInt(w->unk6E);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801ED548
// SetJustify
int fn_801ED548(gmThread* a_thread) {
    Struct_801E8300* w = (Struct_801E8300*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_INT_PARAM(v, 0);
        w->unk68 = v;
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801ED5E0
// ChangeJustify: changes the justification, keeping it in place
int fn_801ED5E0(gmThread* a_thread) {
    Struct_801E8300* w = (Struct_801E8300*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_INT_PARAM(v, 0);
        w->fn_801EA248(v);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801ED694
// GetJustify
int fn_801ED694(gmThread* a_thread) {
    Struct_801E8300* w = (Struct_801E8300*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushInt(w->unk68);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801ED738
// BringToFront
int fn_801ED738(gmThread* a_thread) {
    Struct_801E8300* w = (Struct_801E8300*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(0);
        w->fn_801EA708();
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801ED7CC
// SendToBack
int fn_801ED7CC(gmThread* a_thread) {
    Struct_801E8300* w = (Struct_801E8300*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(0);
        w->fn_801EA738();
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801ED860
// AttachChild
int fn_801ED860(gmThread* a_thread) {
    Struct_801E8300* w = (Struct_801E8300*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_USER_PARAM(Struct_801E8300*, lbl_804E6A6C, child, 0);
        w->fn_vt38(child);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801ED924
// DetachChild
int fn_801ED924(gmThread* a_thread) {
    Struct_801E8300* w = (Struct_801E8300*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_STRING_PARAM(name, 0);
        w->fn_vt3C(Struct_8009A2A8(name));
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EDA08
// DetachChildren
int fn_801EDA08(gmThread* a_thread) {
    Struct_801E8300* w = (Struct_801E8300*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(0);
        w->fn_vt44();
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EDAA8
// SetPosRelativeToParent
int fn_801EDAA8(gmThread* a_thread) {
    Struct_801E8300* w = (Struct_801E8300*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        int n = a_thread->GetNumParams();
        if (n > 2) {
            return GM_EXCEPTION;
        }
        bool x = false;
        if (n == 1 || n == 2) {
            GM_CHECK_INT_PARAM(v, 0);
            if (v == 1) {
                x = true;
            }
        }
        bool y = false;
        if (n == 2) {
            GM_CHECK_INT_PARAM(v, 1);
            if (v == 1) {
                y = true;
            }
        }
        w->fn_801EAACC(x, y);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EDBB8
// GetPosRelativeToParent
int fn_801EDBB8(gmThread* a_thread) {
    Struct_801E8300* w = (Struct_801E8300*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushInt(w->unk71);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EDC5C
// SetRotationRelativeToParent
int fn_801EDC5C(gmThread* a_thread) {
    Struct_801E8300* w = (Struct_801E8300*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        if (a_thread->GetNumParams() > 1) {
            return GM_EXCEPTION;
        }
        GM_CHECK_INT_PARAM(v, 0);
        w->unk72 = v != 0;
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EDD00
// GetRotationRelativeToParent
int fn_801EDD00(gmThread* a_thread) {
    Struct_801E8300* w = (Struct_801E8300*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushInt(w->unk72);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EDDA4
// SetParentAnchorPoint
int fn_801EDDA4(gmThread* a_thread) {
    Struct_801E8300* w = (Struct_801E8300*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(2);
        GM_CHECK_FLOAT_PARAM(x, 0);
        GM_CHECK_FLOAT_PARAM(y, 1);
        w->unk34 = x;
        w->unk38 = y;
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EDED4
// GetParentAnchorPoint
int fn_801EDED4(gmThread* a_thread) {
    // NON-MATCHING: first draft
    Struct_801E8300* w = (Struct_801E8300*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(0);
        gmUserArray* array = gmUserArray_Create(a_thread->GetMachine(), 2);
        a_thread->PushNewUser(array, GM_ARRAY);
        gmVariable v;
        v.SetFloat(w->unk34);
        array->SetAt(0, v);
        v.SetFloat(w->unk38);
        array->SetAt(1, v);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EE020
// GetChildByName
int fn_801EE020(gmThread* a_thread) {
    Struct_801E8300* w = (Struct_801E8300*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_STRING_PARAM(name, 0);
        Struct_801E8300* child = w->fn_801EAAD8(Struct_8009A2A8(name));
        if (child != 0) {
            a_thread->PushUser(child->fn_801EAE0C());
        } else {
            a_thread->PushNull();
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EE190
// GetChildByIndex
int fn_801EE190(gmThread* a_thread) {
    Struct_801E8300* w = (Struct_801E8300*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_INT_PARAM(i, 0);
        Struct_801E8300* child = w->fn_801EAB6C(i);
        if (child != 0) {
            a_thread->PushUser(child->fn_801EAE0C());
        } else {
            a_thread->PushNull();
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EE2D4
// GetChildCount
int fn_801EE2D4(gmThread* a_thread) {
    Struct_801E8300* w = (Struct_801E8300*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushInt(w->unkC.unk4);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EE378
// Destroy
int fn_801EE378(gmThread* a_thread) {
    Struct_801E8300* w = (Struct_801E8300*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        w->fn_801E8538(a_thread->ParamInt(0, 1) != 0);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EE43C
// Duplicate: does nothing but fail
int fn_801EE43C(gmThread* a_thread) {
    Struct_801E8300* w = (Struct_801E8300*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_STRING_PARAM(name, 0);
    }
    return GM_EXCEPTION;
}

// 0x801EE4AC
// DefaultOnWidgetFocus
int fn_801EE4AC(gmThread* a_thread) {
    Struct_801E8300* w = (Struct_801E8300*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        w->fn_8026377C();
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EE528
// DefaultOnWidgetLoseFocus
int fn_801EE528(gmThread* a_thread) {
    Struct_801E8300* w = (Struct_801E8300*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        w->fn_80263808();
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EE5A4
// SetText: sets its text, or its string id from two numbers
int fn_801EE5A4(gmThread* a_thread) {
    Struct_801F377C* w = (Struct_801F377C*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        if (a_thread->GetNumParams() == 2) {
            Struct_8009A2A8 id;
            GM_CHECK_INT_PARAM(a, 0);
            GM_CHECK_INT_PARAM(b, 1);
            id.fn_8009B4D8("%i-%i", a, b);
            w->fn_vt54(id);
        } else {
            GM_CHECK_STRING_PARAM(text, 0);
            w->fn_vt5C(Struct_8009A2A8(text));
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EE728
// GetText
int fn_801EE728(gmThread* a_thread) {
    Struct_801F377C* w = (Struct_801F377C*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushNewString(w->fn_vt60()->unk0);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EE810
// SetFont
int fn_801EE810(gmThread* a_thread) {
    Struct_801F377C* w = (Struct_801F377C*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_STRING_PARAM(font, 0);
        w->fn_801F4774(Struct_8009A2A8(font));
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EE8E8
// GetFont
int fn_801EE8E8(gmThread* a_thread) {
    Struct_801F377C* w = (Struct_801F377C*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushNewString(w->unk90.unk0);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EE9BC
// SetStyle
int fn_801EE9BC(gmThread* a_thread) {
    Struct_801F377C* w = (Struct_801F377C*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_INT_PARAM(v, 0);
        w->unk94 = v;
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EEA54
// GetStyle
int fn_801EEA54(gmThread* a_thread) {
    Struct_801F377C* w = (Struct_801F377C*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushInt(w->unk94);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EEAF8
// SetJiggleProperties
int fn_801EEAF8(gmThread* a_thread) {
    Struct_801F377C* w = (Struct_801F377C*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_FLOAT_PARAM(x, 0);
        GM_CHECK_FLOAT_PARAM(y, 1);
        x = fn_clamp(x, lbl_804E5E20, lbl_804E5E24);
        y = fn_clamp(y, lbl_804E5E28, lbl_804E5E2C);
        Struct_801F_Size jiggle(x, y);
        w->fn_setJiggle(jiggle);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EEC90
// GetJiggleProperties
int fn_801EEC90(gmThread* a_thread) {
    Struct_801F377C* w = (Struct_801F377C*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(0);
        gmUserArray* array = gmUserArray_Create(a_thread->GetMachine(), 2);
        a_thread->PushNewUser(array, GM_ARRAY);
        Struct_801F377C_Jiggle jiggle = w->unk98;
        gmVariable x;
        x.SetFloat(jiggle.unk0);
        array->SetAt(0, x);
        gmVariable y;
        y.SetFloat(jiggle.unk4);
        array->SetAt(1, y);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EEDEC
// SetTextWrapMultiplier
int fn_801EEDEC(gmThread* a_thread) {
    Struct_801F377C* w = (Struct_801F377C*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_FLOAT_PARAM(v, 0);
        w->unkC4 = v;
        w->unkCC = true;
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EEECC
// GetTextWrapMultiplier
int fn_801EEECC(gmThread* a_thread) {
    Struct_801F377C* w = (Struct_801F377C*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushFloat(w->unkC4);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EEF70
// SetShadowOffset
int fn_801EEF70(gmThread* a_thread) {
    Struct_801F377C* w = (Struct_801F377C*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(2);
        GM_CHECK_FLOAT_PARAM(x, 0);
        GM_CHECK_FLOAT_PARAM(y, 1);
        w->unkA0 = x;
        w->unkA4 = y;
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EF0A0
// SetShadowColor
int fn_801EF0A0(gmThread* a_thread) {
    Struct_801F377C* w = (Struct_801F377C*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_INT_PARAM(r, 0);
        GM_CHECK_INT_PARAM(g, 1);
        GM_CHECK_INT_PARAM(b, 2);
        if (a_thread->GetNumParams() == 4) {
            GM_CHECK_INT_PARAM(a, 3);
        }
        w->unkA8.unk3 = 0xFF;
        w->unkA8.unk0 = r;
        w->unkA8.unk1 = g;
        w->unkA8.unk2 = b;
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EF194
// SetCharSpacing
int fn_801EF194(gmThread* a_thread) {
    Struct_801F377C* w = (Struct_801F377C*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_INT_PARAM(v, 0);
        w->fn_801F4E00(v);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EF248
// GetLineSpacing
int fn_801EF248(gmThread* a_thread) {
    Struct_801F377C* w = (Struct_801F377C*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushFloat(w->unkC0);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EF2EC
// SetLineSpacing
int fn_801EF2EC(gmThread* a_thread) {
    Struct_801F377C* w = (Struct_801F377C*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_FLOAT_PARAM(v, 0);
        w->unkC0 = v;
        w->unkCC = true;
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EF3CC
// SetTexture
int fn_801EF3CC(gmThread* a_thread) {
    Struct_801F4F98* w = (Struct_801F4F98*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_STRING_PARAM(texture, 0);
        w->fn_801F5CB0(Struct_8009A2A8(texture));
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EF4A4
// GetTexture
int fn_801EF4A4(gmThread* a_thread) {
    Struct_801F4F98* w = (Struct_801F4F98*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushNewString(w->unk74.unk0);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EF578
// SetTextureUV: the texture coordinates, from a string or four numbers
int fn_801EF578(gmThread* a_thread) {
    Struct_801F4F98* w = (Struct_801F4F98*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(1);
        if (a_thread->GetNumParams() == 1) {
            GM_CHECK_STRING_PARAM(text, 0);
            float u0;
            float v0;
            float u1;
            float v1;
            sscanf(text, "%f,%f,%f,%f", &u0, &v0, &u1, &v1);
            w->fn_801F5DC8(u0, v0, u1, v1, 0.0f, 3);
        } else {
            GM_CHECK_FLOAT_PARAM(u0, 0);
            GM_CHECK_FLOAT_PARAM(v0, 1);
            GM_CHECK_FLOAT_PARAM(u1, 2);
            GM_CHECK_FLOAT_PARAM(v1, 3);
            w->fn_801F5DC8(u0, v0, u1, v1, 0.0f, 3);
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EF7E4
// GetTextureUV
int fn_801EF7E4(gmThread* a_thread) {
    // NON-MATCHING: first draft
    Struct_801F4F98* w = (Struct_801F4F98*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(0);
        gmUserArray* array = gmUserArray_Create(a_thread->GetMachine(), 4);
        a_thread->PushNewUser(array, GM_ARRAY);
        float uv[4];
        w->fn_801F61D8(uv);
        gmVariable v;
        v.SetFloat(uv[0]);
        array->SetAt(0, v);
        v.SetFloat(uv[1]);
        array->SetAt(1, v);
        v.SetFloat(uv[2]);
        array->SetAt(2, v);
        v.SetFloat(uv[3]);
        array->SetAt(3, v);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EF994
// SetDimensions
int fn_801EF994(gmThread* a_thread) {
    Struct_801F4F98* w = (Struct_801F4F98*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(2);
        GM_CHECK_FLOAT_PARAM(x, 0);
        GM_CHECK_FLOAT_PARAM(y, 1);
        w->fn_801F61FC(x, y);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EFAD8
// GetDimensions
int fn_801EFAD8(gmThread* a_thread) {
    // NON-MATCHING: first draft
    Struct_801F4F98* w = (Struct_801F4F98*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(0);
        gmUserArray* array = gmUserArray_Create(a_thread->GetMachine(), 2);
        a_thread->PushNewUser(array, GM_ARRAY);
        gmVariable v;
        v.SetFloat(w->unk90.unk0);
        array->SetAt(0, v);
        v.SetFloat(w->unk90.unk4);
        array->SetAt(1, v);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EFC24
// SetAddressMode
int fn_801EFC24(gmThread* a_thread) {
    Struct_801F4F98* w = (Struct_801F4F98*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_INT_PARAM(v, 0);
        w->unk9C = v;
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EFCBC
// GetAddressMode
int fn_801EFCBC(gmThread* a_thread) {
    Struct_801F4F98* w = (Struct_801F4F98*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushInt(w->unk9C);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EFD60
// SetFlipType
int fn_801EFD60(gmThread* a_thread) {
    Struct_801F4F98* w = (Struct_801F4F98*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_INT_PARAM(v, 0);
        w->unkA0 = v;
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EFDF8
// GetFlipType
int fn_801EFDF8(gmThread* a_thread) {
    Struct_801F4F98* w = (Struct_801F4F98*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushInt(w->unkA0);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EFE9C
// SetRotation: turns it to an angle (in degrees) over a time
int fn_801EFE9C(gmThread* a_thread) {
    Struct_801E8300* w = (Struct_801E8300*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_FLOAT_PARAM(angle, 0);
        float time = fn_optFloat(a_thread, 1, 0.0f);
        int mode = a_thread->ParamInt(2, 3);
        w->fn_801E9090(0.017453292f * angle, time, mode);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F0000
// StopRotation
int fn_801F0000(gmThread* a_thread) {
    Struct_801E8300* w = (Struct_801E8300*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(0);
        w->fn_801EACD8(3);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F0098
// GetRotation: in degrees
int fn_801F0098(gmThread* a_thread) {
    Struct_801E8300* w = (Struct_801E8300*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushFloat(57.29578f * w->unk3C);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F0144
// SetSpin
int fn_801F0144(gmThread* a_thread) {
    Struct_801E8300* w = (Struct_801E8300*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_FLOAT_PARAM(speed, 0);
        float time = fn_optFloat(a_thread, 1, 0.0f);
        w->fn_801E91C0(0.017453292f * speed, time);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F0280
// StopSpin
int fn_801F0280(gmThread* a_thread) {
    Struct_801E8300* w = (Struct_801E8300*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        w->fn_801E930C(fn_optFloat(a_thread, 0, 0.0f));
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F0364
// SetRock
int fn_801F0364(gmThread* a_thread) {
    Struct_801E8300* w = (Struct_801E8300*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_FLOAT_PARAM(angle, 0);
        GM_CHECK_FLOAT_PARAM(period, 1);
        float time = fn_optFloat(a_thread, 2, 0.0f);
        if (period > 0.000001f) {
            w->fn_801E9428(0.017453292f * angle, period, time);
            return GM_OK;
        }
    }
    return GM_EXCEPTION;
}

// 0x801F0500
// StopRock
int fn_801F0500(gmThread* a_thread) {
    Struct_801E8300* w = (Struct_801E8300*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        w->fn_801E9594(fn_optFloat(a_thread, 0, 0.0f));
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F05E4
// SetObject: shows the object with the given name
int fn_801F05E4(gmThread* a_thread) {
    Struct_80212DD4* w = (Struct_80212DD4*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_STRING_PARAM(name, 0);
        Struct_80021F3C* object = lbl_804E67C8->fn_8005E4E0(name);
        w->fn_8021370C(object != 0 ? object->unk58 : Struct_80026CAC());
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F06B8
// SetObjectOffset
int fn_801F06B8(gmThread* a_thread) {
    Struct_80212DD4* w = (Struct_80212DD4*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_FLOAT_PARAM(x, 0);
        GM_CHECK_FLOAT_PARAM(y, 1);
        GM_CHECK_FLOAT_PARAM(z, 2);
        w->fn_8021376C(x, y, z);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F0838
// SetObjectRot
int fn_801F0838(gmThread* a_thread) {
    Struct_80212DD4* w = (Struct_80212DD4*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_FLOAT_PARAM(x, 0);
        GM_CHECK_FLOAT_PARAM(y, 1);
        GM_CHECK_FLOAT_PARAM(z, 2);
        w->fn_8021377C(0.017453292f * x, 0.017453292f * y, 0.017453292f * z);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F09C8
// SetObjectRotSpeed
int fn_801F09C8(gmThread* a_thread) {
    Struct_80212DD4* w = (Struct_80212DD4*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_FLOAT_PARAM(x, 0);
        GM_CHECK_FLOAT_PARAM(y, 1);
        GM_CHECK_FLOAT_PARAM(z, 2);
        w->fn_8021378C(0.017453292f * x, 0.017453292f * y, 0.017453292f * z);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F0B58
// SetSliderValue: moves the slider to a value (over a time)
int fn_801F0B58(gmThread* a_thread) {
    Struct_801F2C78* w = (Struct_801F2C78*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(1);
        if (a_thread->GetNumParams() == 1) {
            GM_CHECK_FLOAT_PARAM(value, 0);
            w->fn_801F3244(value, 0.0f);
        } else {
            GM_CHECK_FLOAT_PARAM(value, 0);
            GM_CHECK_FLOAT_PARAM(time, 1);
            w->fn_801F3244(value, time);
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F0D08
// GetSliderValue
int fn_801F0D08(gmThread* a_thread) {
    Struct_801F2C78* w = (Struct_801F2C78*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushFloat(w->unkB4);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F0DAC
// SetIndicatorWidget
int fn_801F0DAC(gmThread* a_thread) {
    Struct_801F2C78* w = (Struct_801F2C78*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_STRING_PARAM(name, 0);
        w->fn_801F2F48(Struct_8009A2A8(name));
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F0E84
// GetIndicatorWidget
int fn_801F0E84(gmThread* a_thread) {
    Struct_801F2C78* w = (Struct_801F2C78*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushNewString(w->fn_801F3080().unk0);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F0F60
// SetSliderType
int fn_801F0F60(gmThread* a_thread) {
    Struct_801F2C78* w = (Struct_801F2C78*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_INT_PARAM(v, 0);
        w->fn_801F2EAC(v);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F1014
// GetSliderType
int fn_801F1014(gmThread* a_thread) {
    Struct_801F2C78* w = (Struct_801F2C78*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushInt(w->unkB0);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F10B8
// GetSliderPadding
int fn_801F10B8(gmThread* a_thread) {
    // NON-MATCHING: first draft
    Struct_801F2C78* w = (Struct_801F2C78*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(0);
        float v0 = w->unkA8;
        float v1 = w->unkAC;
        gmUserArray* array = gmUserArray_Create(a_thread->GetMachine(), 2);
        a_thread->PushNewUser(array, GM_ARRAY);
        gmVariable v;
        v.SetFloat(v0);
        array->SetAt(0, v);
        v.SetFloat(v1);
        array->SetAt(1, v);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F121C
// SetSliderPadding
int fn_801F121C(gmThread* a_thread) {
    Struct_801F2C78* w = (Struct_801F2C78*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(2);
        GM_CHECK_FLOAT_PARAM(x, 0);
        GM_CHECK_FLOAT_PARAM(y, 1);
        w->unkA8 = x;
        w->unkAC = y;
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F134C
// SetToggleState
int fn_801F134C(gmThread* a_thread) {
    Struct_8021877C* w = (Struct_8021877C*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_INT_PARAM(v, 0);
        w->fn_802188A8(v >= 1);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F1414
// GetToggleState
int fn_801F1414(gmThread* a_thread) {
    Struct_8021877C* w = (Struct_8021877C*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushInt(w->unk78);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F14B8
// SetToggleType
int fn_801F14B8(gmThread* a_thread) {
    Struct_8021877C* w = (Struct_8021877C*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_INT_PARAM(v, 0);
        w->fn_80218A38(v);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F156C
// GetToggleType
int fn_801F156C(gmThread* a_thread) {
    Struct_8021877C* w = (Struct_8021877C*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushInt(w->unk74);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F1610
// SetWidget: the widget shown for a state
int fn_801F1610(gmThread* a_thread) {
    Struct_8021877C* w = (Struct_8021877C*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        if (a_thread->GetNumParams() == 2) {
            GM_CHECK_INT_PARAM(state, 0);
            GM_CHECK_STRING_PARAM(name, 1);
            w->fn_80218AF8(state >= 1, false, Struct_8009A2A8(name));
        } else if (a_thread->GetNumParams() == 3) {
            GM_CHECK_INT_PARAM(state, 0);
            GM_CHECK_INT_PARAM(b, 1);
            GM_CHECK_STRING_PARAM(name, 2);
            w->fn_80218AF8(state >= 1, b >= 1, Struct_8009A2A8(name));
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F17C0
// GetWidget
int fn_801F17C0(gmThread* a_thread) {
    Struct_8021877C* w = (Struct_8021877C*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        if (a_thread->GetNumParams() == 1) {
            GM_CHECK_INT_PARAM(state, 0);
            a_thread->PushNewString(w->fn_80218B4C(state >= 1, false)->unk0);
        } else if (a_thread->GetNumParams() == 2) {
            GM_CHECK_INT_PARAM(state, 0);
            GM_CHECK_INT_PARAM(b, 1);
            a_thread->PushNewString(w->fn_80218B4C(state >= 1, b >= 1)->unk0);
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F1974
// SetSpinnerIndex
int fn_801F1974(gmThread* a_thread) {
    Struct_80262414* w = (Struct_80262414*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_INT_PARAM(v, 0);
        w->fn_802628E4(v, true);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F1A2C
// GetSpinnerIndex
int fn_801F1A2C(gmThread* a_thread) {
    Struct_80262414* w = (Struct_80262414*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushInt(w->unk8C);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F1AD0
// GetSpinnerCount
int fn_801F1AD0(gmThread* a_thread) {
    Struct_80262414* w = (Struct_80262414*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushInt(w->unk74.unk4);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F1B74
// AttachWidget
int fn_801F1B74(gmThread* a_thread) {
    Struct_80262414* w = (Struct_80262414*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_STRING_PARAM(name, 0);
        a_thread->PushInt(w->fn_802629BC(Struct_8009A2A8(name)));
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F1C88
// RemoveWidget
int fn_801F1C88(gmThread* a_thread) {
    Struct_80262414* w = (Struct_80262414*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_STRING_PARAM(name, 0);
        w->fn_80262A48(Struct_8009A2A8(name));
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F1D60
// GetIndexOfWidget
int fn_801F1D60(gmThread* a_thread) {
    Struct_80262414* w = (Struct_80262414*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_STRING_PARAM(name, 0);
        a_thread->PushInt(w->fn_80262B0C(Struct_8009A2A8(name)));
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F1E74
// GetWidgetAtIndex
int fn_801F1E74(gmThread* a_thread) {
    // NON-MATCHING: first draft
    Struct_80262414* w = (Struct_80262414*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_INT_PARAM(i, 0);
        a_thread->PushNewString(w->fn_80262BAC(i).unk0);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F1F80
// GetCurrentWidget
int fn_801F1F80(gmThread* a_thread) {
    // NON-MATCHING: first draft
    Struct_80262414* w = (Struct_80262414*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushNewString(w->fn_80262C00().unk0);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F206C
// SetArrowPadding
int fn_801F206C(gmThread* a_thread) {
    Struct_80262414* w = (Struct_80262414*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_FLOAT_PARAM(v, 0);
        w->unk90 = v;
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F2144
// GetArrowPadding: it pushes the current widget's name instead
int fn_801F2144(gmThread* a_thread) {
    // NON-MATCHING: first draft
    Struct_80262414* w = (Struct_80262414*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushNewString(w->fn_80262C00().unk0);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F2230
// IncrementSpinner
int fn_801F2230(gmThread* a_thread) {
    Struct_80262414* w = (Struct_80262414*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(0);
        w->fn_80262C30();
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F22C4
// DecrementSpinner
int fn_801F22C4(gmThread* a_thread) {
    Struct_80262414* w = (Struct_80262414*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(0);
        w->fn_80262CD0();
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F2358
// SetCellSize
int fn_801F2358(gmThread* a_thread) {
    Struct_8026DB58* w = (Struct_8026DB58*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_FLOAT_PARAM(v, 0);
        w->unkB8 = v;
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F2430
// SetDefaultCycleTime
int fn_801F2430(gmThread* a_thread) {
    Struct_8026DB58* w = (Struct_8026DB58*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_FLOAT_PARAM(v, 0);
        w->unkCC = v;
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F2508
// AddRenderListElement
int fn_801F2508(gmThread* a_thread) {
    Struct_8026DB58* w = (Struct_8026DB58*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(2);
        GM_CHECK_INT_PARAM(id, 0);
        GM_CHECK_FLOAT_PARAM(time, 1);
        w->fn_8026DCF0(id, time);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F2610
// RemoveRenderListElement
int fn_801F2610(gmThread* a_thread) {
    Struct_8026DB58* w = (Struct_8026DB58*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_INT_PARAM(v, 0);
        w->fn_8026DDA0(v);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F26C4
// SetEnabledState
int fn_801F26C4(gmThread* a_thread) {
    Struct_8026DB58* w = (Struct_8026DB58*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_INT_PARAM(v, 0);
        w->unkE4 = v;
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F275C
// SetPausedState
int fn_801F275C(gmThread* a_thread) {
    Struct_8026DB58* w = (Struct_8026DB58*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_INT_PARAM(v, 0);
        w->fn_8026E47C(v != 0);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F281C
// ResetCycle
int fn_801F281C(gmThread* a_thread) {
    Struct_8026DB58* w = (Struct_8026DB58*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(0);
        w->fn_8026E4A4();
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F28B0
// ScaleCellSize
int fn_801F28B0(gmThread* a_thread) {
    // NON-MATCHING: first draft
    Struct_8026DB58* w = (Struct_8026DB58*)a_thread->ThisUserCheckType(lbl_804E6A6C);
    if (w != 0) {
        GM_CHECK_NUM_PARAMS(1);
        if (a_thread->GetNumParams() == 1) {
            GM_CHECK_FLOAT_PARAM(v, 0);
            Struct_801F_Size size;
            size.unk0 = v;
            size.unk4 = v;
            w->fn_8026E564(&size);
        }
        if (a_thread->GetNumParams() == 2) {
            GM_CHECK_FLOAT_PARAM(x, 0);
            GM_CHECK_FLOAT_PARAM(y, 1);
            Struct_801F_Size size;
            size.unk0 = x;
            size.unk4 = y;
            w->fn_8026E564(&size);
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

gmFunctionEntry lbl_8039ECE0[] = {
    {"GetLayoutName", fn_801EB138},
    {"GetName", fn_801EB224},
    {"SetExtents", fn_801EB2F8},
    {"GetExtents", fn_801EB454},
    {"SetAlpha", fn_801EB5A0},
    {"StopAlpha", fn_801EB6D4},
    {"GetAlpha", fn_801EB76C},
    {"SetFade", fn_801EB810},
    {"GetFade", fn_801EB8E8},
    {"GetHierachyFade", fn_801EB98C},
    {"SetRGB", fn_801EBA58},
    {"StopRGB", fn_801EBBAC},
    {"SetScale", fn_801EBC44},
    {"SetScaleX", fn_801EBDB4},
    {"SetScaleY", fn_801EBF20},
    {"SetScaleXY", fn_801EC08C},
    {"StopScale", fn_801EC24C},
    {"GetScale", fn_801EC2E4},
    {"SetThrob", fn_801EC430},
    {"StopThrob", fn_801EC618},
    {"SetWobble", fn_801EC6FC},
    {"StopWobble", fn_801EC8E4},
    {"SetFlash", fn_801EC9C8},
    {"StopFlash", fn_801ECAAC},
    {"GetState", fn_801ECB70},
    {"GetType", fn_801ECC14},
    {"GetPosition", fn_801ECCEC},
    {"SetPosition", fn_801ECE38},
    {"StopPosition", fn_801ECFF8},
    {"SetVisible", fn_801ED090},
    {"IsVisible", fn_801ED1FC},
    {"SetDisabled", fn_801ED2A0},
    {"IsDisabled", fn_801ED350},
    {"SetUseLayout", fn_801ED3F4},
    {"GetUseLayout", fn_801ED4A4},
    {"GetJustify", fn_801ED694},
    {"SetJustify", fn_801ED548},
    {"ChangeJustify", fn_801ED5E0},
    {"BringToFront", fn_801ED738},
    {"SendToBack", fn_801ED7CC},
    {"AttachChild", fn_801ED860},
    {"DetachChild", fn_801ED924},
    {"DetachChildren", fn_801EDA08},
    {"SetPosRelativeToParent", fn_801EDAA8},
    {"GetPosRelativeToParent", fn_801EDBB8},
    {"SetRotationRelativeToParent", fn_801EDC5C},
    {"GetRotationRelativeToParent", fn_801EDD00},
    {"SetParentAnchorPoint", fn_801EDDA4},
    {"GetParentAnchorPoint", fn_801EDED4},
    {"GetChildByName", fn_801EE020},
    {"GetChildByIndex", fn_801EE190},
    {"GetChildCount", fn_801EE2D4},
    {"Destroy", fn_801EE378},
    {"Duplicate", fn_801EE43C},
    {"DefaultOnWidgetFocus", fn_801EE4AC},
    {"DefaultOnWidgetLoseFocus", fn_801EE528},
};

gmFunctionEntry lbl_8039EEA0[] = {
    {"SetText", fn_801EE5A4},
    {"GetText", fn_801EE728},
    {"SetFont", fn_801EE810},
    {"GetFont", fn_801EE8E8},
    {"SetStyle", fn_801EE9BC},
    {"GetStyle", fn_801EEA54},
    {"SetJiggleProperties", fn_801EEAF8},
    {"GetJiggleProperties", fn_801EEC90},
    {"SetTextWrapMultiplier", fn_801EEDEC},
    {"GetTextWrapMultiplier", fn_801EEECC},
    {"SetShadowOffset", fn_801EEF70},
    {"SetShadowColor", fn_801EF0A0},
    {"SetCharSpacing", fn_801EF194},
    {"GetLineSpacing", fn_801EF248},
    {"SetLineSpacing", fn_801EF2EC},
};

gmFunctionEntry lbl_8039EF18[] = {
    {"SetTexture", fn_801EF3CC},
    {"GetTexture", fn_801EF4A4},
    {"SetTextureUV", fn_801EF578},
    {"GetTextureUV", fn_801EF7E4},
    {"SetDimensions", fn_801EF994},
    {"GetDimensions", fn_801EFAD8},
    {"SetAddressMode", fn_801EFC24},
    {"GetAddressMode", fn_801EFCBC},
    {"SetFlipType", fn_801EFD60},
    {"GetFlipType", fn_801EFDF8},
    {"SetRotation", fn_801EFE9C},
    {"StopRotation", fn_801F0000},
    {"GetRotation", fn_801F0098},
    {"SetSpin", fn_801F0144},
    {"StopSpin", fn_801F0280},
    {"SetRock", fn_801F0364},
    {"StopRock", fn_801F0500},
};

gmFunctionEntry lbl_8039EFA0[] = {
    {"SetSliderValue", fn_801F0B58},
    {"GetSliderValue", fn_801F0D08},
    {"SetIndicatorWidget", fn_801F0DAC},
    {"GetIndicatorWidget", fn_801F0E84},
    {"SetSliderType", fn_801F0F60},
    {"GetSliderType", fn_801F1014},
    {"GetSliderPadding", fn_801F10B8},
    {"SetSliderPadding", fn_801F121C},
};

gmFunctionEntry lbl_8039EFE0[] = {
    {"SetObject", fn_801F05E4},
    {"SetObjectOffset", fn_801F06B8},
    {"SetObjectRot", fn_801F0838},
    {"SetObjectRotSpeed", fn_801F09C8},
};

gmFunctionEntry lbl_8039F000[] = {
    {"SetToggleState", fn_801F134C},
    {"GetToggleState", fn_801F1414},
    {"SetToggleType", fn_801F14B8},
    {"GetToggleType", fn_801F156C},
    {"SetWidget", fn_801F1610},
    {"GetWidget", fn_801F17C0},
};

gmFunctionEntry lbl_8039F030[] = {
    {"SetSpinnerIndex", fn_801F1974},
    {"GetSpinnerIndex", fn_801F1A2C},
    {"GetSpinnerCount", fn_801F1AD0},
    {"AttachWidget", fn_801F1B74},
    {"RemoveWidget", fn_801F1C88},
    {"GetIndexOfWidget", fn_801F1D60},
    {"GetWidgetAtIndex", fn_801F1E74},
    {"GetCurrentWidget", fn_801F1F80},
    {"IncrementSpinner", fn_801F2230},
    {"DecrementSpinner", fn_801F22C4},
    {"SetArrowPadding", fn_801F206C},
    {"GetArrowPadding", fn_801F2144},
};

gmFunctionEntry lbl_8039F090[] = {
    {"SetCellSize", fn_801F2358},
    {"SetDefaultCycleTime", fn_801F2430},
    {"AddRenderListElement", fn_801F2508},
    {"RemoveRenderListElement", fn_801F2610},
    {"SetEnabledState", fn_801F26C4},
    {"SetPausedState", fn_801F275C},
    {"ResetCycle", fn_801F281C},
    {"ScaleCellSize", fn_801F28B0},
};

// 0x801F2A98
// Nothing of a widget's to mark
void fn_801F2A98(gmMachine* a_machine, gmUserObject* a_object, gmuint32 a_mark) {
}

// 0x801F2A9C
// Its script object is being freed: the widget lets go of it
void fn_801F2A9C(gmMachine* a_machine, gmUserObject* a_object, gmuint32 a_mark) {
    if (a_object->m_user != 0) {
        ((Struct_801E8300*)a_object->m_user)->fn_801EAE5C();
    }
}

// 0x801F2AC8
// Registers the widgets' script type and functions
void fn_801F2AC8(gmMachine* a_machine) {
    lbl_804E6A68 = a_machine->CreateUserType("displayModule");
    lbl_804E6A6C = lbl_804E6A68;
    a_machine->RegisterTypeLibrary(lbl_804E6A68, lbl_8039ECE0, 56);
    a_machine->RegisterTypeLibrary(lbl_804E6A68, lbl_8039EEA0, 15);
    a_machine->RegisterTypeLibrary(lbl_804E6A68, lbl_8039EF18, 17);
    a_machine->RegisterTypeLibrary(lbl_804E6A68, lbl_8039EFA0, 8);
    a_machine->RegisterTypeLibrary(lbl_804E6A68, lbl_8039EFE0, 4);
    a_machine->RegisterTypeLibrary(lbl_804E6A68, lbl_8039F000, 6);
    a_machine->RegisterTypeLibrary(lbl_804E6A68, lbl_8039F030, 12);
    a_machine->RegisterTypeLibrary(lbl_804E6A68, lbl_8039F090, 8);
    a_machine->RegisterUserCallbacks(lbl_804E6A68, fn_801F2A98, fn_801F2A9C, 0);
}
