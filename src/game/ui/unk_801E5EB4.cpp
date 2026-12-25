// The file name is made up (the original's isn't known).
// The screen manager's script object and table of screens, and the display script functions: the
// ones for the HUD module (its overlay, splits screen and error message) and the ones of the
// manager's script type (screens, layout files, resolution and the game's menu modules). The names
// are made up.
// NON-MATCHING: 3 functions
#include "game/ui/unk_801E2EF4.h"
#include "game/ui/unk_801E47AC.h"
#include "game/ui/unk_801F65A4.h"
#include "game/ui/widgets/unk_801EB138.h"
#include "game/menus/unk_8026FD28.h"
#include "game/menus/unk_80293A48.h"
#include "game/menus/unk_802991A4.h"
#include "game/rendering/unk_801786C8.h"
#include "game/menus/unk_801F8B5C.h"
#include "game/ui/unk_80260A60.h"
#include "game/ui/widgets/unk_801F377C.h"
#include "game/unk_ids.h"
#include "engine/system/unk_80020014.h"
#include "engine/sound/unk_8004C728.h"
#include "engine/memory/unk_8009597C.h"
#include "gmThread.h"
#include "gmMachine.h"
#include "gmUserObject.h"
#include "gmArrayLib.h"
#include <string.h>

extern "C" int stricmp(const char* a, const char* b);

gmType lbl_804E6A60;
gmType lbl_804E6A64;
bool lbl_804E6A58;  // whether messages are on

// the limits of the script functions' flags
int lbl_804E5DF8 = 0;
int lbl_804E5DFC = 1;
int lbl_804E5E00 = 0;
int lbl_804E5E04 = 1;
int lbl_804E5E08 = 0;
int lbl_804E5E0C = 1;

// A script function's flag, kept between lo and hi
static inline int fn_clampParam(const int& v, const int& lo, const int& hi)
{
    // NON-MATCHING: first draft
    if (v < lo) {
        return lo;
    }
    if (v > hi) {
        return hi;
    }
    return v;
}

// The game's system
static inline Struct_8017990C* fn_game()
{
    return static_cast<Struct_8017990C*>(
        reinterpret_cast<Struct_80061FC8*>(fn_800213F0(lbl_804E674C)));
}

// The HUD module (0 if there isn't one)
static inline Struct_801F65A4* fn_hud()
{
    return static_cast<Struct_801F65A4*>(fn_game()->fn_8006202C("HUD"));
}

template struct Struct_80126020<Struct_801E1A2C*>;

// 0x801E5EB4
// GetHUDisplayModule()
int fn_801E5EB4(gmThread* a_thread)
{
    Struct_801F65A4* gui = fn_hud();
    if (gui != 0) {
        a_thread->PushUser(gui->fn_801E59C4());
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801E5F54
// GetSplitsLayout()
int fn_801E5F54(gmThread* a_thread)
{
    Struct_801F65A4* gui = fn_hud();
    if (gui == 0) {
        return GM_EXCEPTION;
    }
    if (gui->unkF0 == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushUser(gui->unkF0->fn_801E2C3C());
    return GM_OK;
}

// 0x801E6008
// SetOverlayStyle(style)
int fn_801E6008(gmThread* a_thread)
{
    Struct_801F65A4* gui = fn_hud();
    if (gui == 0) {
        return GM_EXCEPTION;
    }
    Struct_80260A60* overlay = gui->unkE0;
    if (overlay == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(style, 0);
    overlay->fn_80261D30(style);
    return GM_OK;
}

// 0x801E60B0
// GetOverlayStyle()
int fn_801E60B0(gmThread* a_thread)
{
    Struct_801F65A4* gui = fn_hud();
    if (gui == 0) {
        return GM_EXCEPTION;
    }
    Struct_80260A60* overlay = gui->unkE0;
    if (overlay == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(0);
    a_thread->PushInt(overlay->unkA4);
    return GM_OK;
}

// 0x801E6160
// SetOverlayVisible(visible)
int fn_801E6160(gmThread* a_thread)
{
    Struct_801F65A4* gui = fn_hud();
    if (gui == 0) {
        return GM_EXCEPTION;
    }
    Struct_80260A60* overlay = gui->unkE0;
    if (overlay == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(v, 0);
    overlay->unk68 = v == 1;
    return GM_OK;
}

// 0x801E6214
// SetWidescreenBarsVisible(visible, [time])
int fn_801E6214(gmThread* a_thread)
{
    Struct_801F65A4* gui = fn_hud();
    if (gui == 0) {
        return GM_EXCEPTION;
    }
    Struct_80260A60* overlay = gui->unkE0;
    if (overlay == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(v, 0);
    if (a_thread->GetNumParams() == 1) {
        overlay->fn_802622BC(v >= 1, 0.0f);
    } else if (a_thread->GetNumParams() == 2) {
        GM_CHECK_FLOAT_PARAM(time, 1);
        overlay->fn_802622BC(v >= 1, time);
    }
    return GM_OK;
}

// 0x801E6350
// GetWidescreenBarsVisible()
int fn_801E6350(gmThread* a_thread)
{
    Struct_801F65A4* gui = fn_hud();
    if (gui == 0) {
        return GM_EXCEPTION;
    }
    Struct_80260A60* overlay = gui->unkE0;
    if (overlay == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(0);
    a_thread->PushInt(overlay->unkB9);
    return GM_OK;
}

// 0x801E6400
// SetHeadingVisible(visible, [time])
int fn_801E6400(gmThread* a_thread)
{
    Struct_801F65A4* gui = fn_hud();
    if (gui == 0) {
        return GM_EXCEPTION;
    }
    Struct_80260A60* overlay = gui->unkE0;
    if (overlay == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(v, 0);
    if (a_thread->GetNumParams() == 1) {
        overlay->fn_802623AC(v >= 1, 0.0f);
    } else if (a_thread->GetNumParams() == 2) {
        GM_CHECK_FLOAT_PARAM(time, 1);
        overlay->fn_802623AC(v >= 1, time);
    }
    return GM_OK;
}

// 0x801E653C
// GetHeadingVisible()
int fn_801E653C(gmThread* a_thread)
{
    Struct_801F65A4* gui = fn_hud();
    if (gui == 0) {
        return GM_EXCEPTION;
    }
    Struct_80260A60* overlay = gui->unkE0;
    if (overlay == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(0);
    a_thread->PushInt(overlay->unkB8);
    return GM_OK;
}

// 0x801E65EC
// GetHeadingTextWidget() (it pushes whether the heading is visible first)
int fn_801E65EC(gmThread* a_thread)
{
    Struct_801F65A4* gui = fn_hud();
    if (gui == 0) {
        return GM_EXCEPTION;
    }
    Struct_80260A60* overlay = gui->unkE0;
    if (overlay == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(0);
    a_thread->PushInt(overlay->unkB8);
    a_thread->PushUser(overlay->unk70->fn_801EAE0C());
    return GM_OK;
}

// 0x801E66EC
// SetOverLayPadErrorMessage(message)
int fn_801E66EC(gmThread* a_thread)
{
    // NON-MATCHING: first draft
    Struct_801F65A4* gui = fn_hud();
    if (gui == 0) {
        return GM_EXCEPTION;
    }
    Struct_80260A60* overlay = gui->unkE0;
    if (overlay == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(message, 0);
    if (message >= 0 && message <= 7) {
        if (!overlay->fn_802622A0()) {
            overlay->fn_80262194(true, message);
        }
    } else {
        return GM_EXCEPTION;
    }
    return GM_OK;
}

// 0x801E67D4
// ClearOverLayPadErrorMessage()
int fn_801E67D4(gmThread* a_thread)
{
    Struct_801F65A4* gui = fn_hud();
    if (gui == 0) {
        return GM_EXCEPTION;
    }
    Struct_80260A60* overlay = gui->unkE0;
    if (overlay == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(0);
    overlay->fn_80262194(false, 0);
    return GM_OK;
}

// 0x801E685C
// IsOverLayPadErrorMessageVisible()
int fn_801E685C(gmThread* a_thread)
{
    Struct_801F65A4* gui = fn_hud();
    if (gui == 0) {
        return GM_EXCEPTION;
    }
    Struct_80260A60* overlay = gui->unkE0;
    if (overlay == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(0);
    a_thread->PushInt(overlay->fn_802622A0() ? 1 : 0);
    return GM_OK;
}

// 0x801E691C
// ClampToScreenSafe(x, y, [margin]): the position kept in the safe area, as an array
int fn_801E691C(gmThread* a_thread)
{
    Struct_801F65A4* gui = fn_hud();
    if (gui == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(2);
    GM_CHECK_FLOAT_PARAM(x, 0);
    GM_CHECK_FLOAT_PARAM(y, 1);
    float margin = 0.0f;
    if (a_thread->GetNumParams() > 2) {
        GM_CHECK_FLOAT_PARAM(v, 2);
        margin = v;
    }
    fn_801F7518(margin, &x, &y);
    gmUserArray* array = gmUserArray_Create(a_thread->GetMachine(), 2);
    a_thread->PushNewUser(array, GM_ARRAY);
    array->SetAt(0, gmVariable(x));
    array->SetAt(1, gmVariable(y));
    return GM_OK;
}

// 0x801E6B88
// module.AddLayout(name, [back layout]): the new layout
int fn_801E6B88(gmThread* a_thread)
{
    Struct_801E47AC* gui = (Struct_801E47AC*)a_thread->ThisUserCheckType(lbl_804E6A64);
    if (gui != 0) {
        GM_CHECK_NUM_PARAMS(1);
        if (a_thread->GetNumParams() == 1) {
            GM_CHECK_STRING_PARAM(name, 0);
            Struct_801E1A2C* screen = gui->fn_vt58(name, "");
            if (screen != 0) {
                a_thread->PushUser(screen->fn_801E2C3C());
                return GM_OK;
            }
        } else if (a_thread->GetNumParams() == 2) {
            GM_CHECK_STRING_PARAM(name, 0);
            GM_CHECK_STRING_PARAM(back, 1);
            Struct_801E1A2C* screen = gui->fn_vt58(name, back);
            if (screen != 0) {
                a_thread->PushUser(screen->fn_801E2C3C());
                return GM_OK;
            }
        }
    }
    return GM_EXCEPTION;
}

// 0x801E6DF0
// module.RemoveLayout(layout)
int fn_801E6DF0(gmThread* a_thread)
{
    Struct_801E47AC* gui = (Struct_801E47AC*)a_thread->ThisUserCheckType(lbl_804E6A64);
    if (gui != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_USER_PARAM(Struct_801E1A2C*, lbl_804E6A54, screen, 0);
        if (screen != 0 && gui->fn_vt60(screen->unk18)) {
            return GM_OK;
        }
    }
    return GM_EXCEPTION;
}

// 0x801E6ECC
// module.RemoveAllLayouts()
int fn_801E6ECC(gmThread* a_thread)
{
    Struct_801E47AC* gui = (Struct_801E47AC*)a_thread->ThisUserCheckType(lbl_804E6A64);
    if (gui != 0) {
        GM_CHECK_NUM_PARAMS(0);
        if (gui->fn_vt64()) {
            return GM_OK;
        }
    }
    return GM_EXCEPTION;
}

// 0x801E6F74
// module.LoadXML(file)
int fn_801E6F74(gmThread* a_thread)
{
    Struct_801E47AC* gui = (Struct_801E47AC*)a_thread->ThisUserCheckType(lbl_804E6A64);
    if (gui != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_STRING_PARAM(file, 0);
        if (gui->fn_vt68(file)) {
            return GM_OK;
        }
    }
    return GM_EXCEPTION;
}

// 0x801E7040
// module.GetLayout(name): the layout, or null
int fn_801E7040(gmThread* a_thread)
{
    Struct_801E47AC* gui = (Struct_801E47AC*)a_thread->ThisUserCheckType(lbl_804E6A64);
    if (gui != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_STRING_PARAM(name, 0);
        Struct_801E1A2C* screen = gui->fn_vt6C(name);
        if (screen != 0) {
            a_thread->PushUser(screen->fn_801E2C3C());
        } else {
            a_thread->PushNull();
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801E71BC
// module.GetActiveLayout(): the layout, or null
int fn_801E71BC(gmThread* a_thread)
{
    Struct_801E47AC* gui = (Struct_801E47AC*)a_thread->ThisUserCheckType(lbl_804E6A64);
    if (gui != 0) {
        GM_CHECK_NUM_PARAMS(0);
        if (gui->unk54 != 0) {
            a_thread->PushUser(gui->unk54->fn_801E2C3C());
        } else {
            a_thread->PushNull();
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801E72DC
// module.SetActiveLayout(name): pushes the module if the layout changes
int fn_801E72DC(gmThread* a_thread)
{
    Struct_801E47AC* gui = (Struct_801E47AC*)a_thread->ThisUserCheckType(lbl_804E6A64);
    if (gui != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_STRING_PARAM(name, 0);
        Struct_8017990C* game = fn_game();
        if (game != 0) {
            Struct_801F8B5C* loading =
                reinterpret_cast<Struct_801F8B5C*>(game->fn_8006202C("SBLoadingModule"));
            if (loading != 0 && !loading->fn_801FB41C()) {
                loading->unkD4.fn_add(Struct_8009A2A8(name));
                return GM_OK;
            }
        }
        bool changed = false;
        if (gui->unk54 != 0 && stricmp(gui->unk54->unk18.fn_80069074(), name) != 0) {
            changed = true;
        }
        if (gui->fn_vt70(name)) {
            if (changed) {
                a_thread->PushUser(gui->fn_8006CA14());
                return GM_OK;
            }
            return GM_OK;
        }
    }
    return GM_EXCEPTION;
}

// 0x801E74F4
// module.GetExitLayout()
int fn_801E74F4(gmThread* a_thread)
{
    Struct_801E47AC* gui = (Struct_801E47AC*)a_thread->ThisUserCheckType(lbl_804E6A64);
    if (gui != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushNewString(gui->unk5C.fn_80069074());
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801E75C8
// module.SetExitLayout(name)
int fn_801E75C8(gmThread* a_thread)
{
    Struct_801E47AC* gui = (Struct_801E47AC*)a_thread->ThisUserCheckType(lbl_804E6A64);
    if (gui != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_STRING_PARAM(name, 0);
        gui->fn_vt74(name);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801E76AC
// module.GetResolution(): an array of the width and height
int fn_801E76AC(gmThread* a_thread)
{
    Struct_801E47AC* gui = (Struct_801E47AC*)a_thread->ThisUserCheckType(lbl_804E6A64);
    if (gui != 0) {
        GM_CHECK_NUM_PARAMS(0);
        gmUserArray* array = gmUserArray_Create(a_thread->GetMachine(), 2);
        a_thread->PushNewUser(array, GM_ARRAY);
        array->SetAt(0, gmVariable(gui->fn_vt80()));
        array->SetAt(1, gmVariable(gui->fn_vt84()));
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801E7818
// module.SetResolution(array)
int fn_801E7818(gmThread* a_thread)
{
    Struct_801E47AC* gui = (Struct_801E47AC*)a_thread->ThisUserCheckType(lbl_804E6A64);
    if (gui != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_USER_PARAM(gmUserArray*, GM_ARRAY, array, 0);
        gmVariable width = array->GetAt(0);
        gmVariable height = array->GetAt(1);
        Struct_801F_Size size;
        size.unk0 = width.m_value.m_float;
        size.unk4 = height.m_value.m_float;
        gui->fn_vt78(&size);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801E7938
// module.GetDefaultLayoutName()
int fn_801E7938(gmThread* a_thread)
{
    Struct_801E47AC* gui = (Struct_801E47AC*)a_thread->ThisUserCheckType(lbl_804E6A64);
    if (gui != 0) {
        a_thread->PushNewString(gui->fn_801E82D4().fn_80069074());
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801E7A10
// module.ShowDebugLevelSelect([show]): it always fails, as the debug level select isn't in the game
// any more (see fn_801E5920 in unk_801E47AC.cpp)
int fn_801E7A10(gmThread* a_thread)
{
    Struct_801E47AC* gui = (Struct_801E47AC*)a_thread->ThisUserCheckType(lbl_804E6A64);
    if (gui != 0) {
        if (a_thread->GetNumParams() == 1) {
            GM_INT_PARAM(v, 0, 0);
            if (gui->fn_801E5920(fn_clampParam(v, lbl_804E5DF8, lbl_804E5DFC) == 1)) {
                return GM_OK;
            }
        } else if (a_thread->GetNumParams() == 0) {
            if (gui->fn_801E5920(true)) {
                return GM_OK;
            }
    }
    return GM_EXCEPTION;
    }
    return GM_EXCEPTION;
}

// 0x801E7B34
// module.ShowFSMModule(layout): the module
int fn_801E7B34(gmThread* a_thread)
{
    // NON-MATCHING: first draft
    Struct_801E47AC* gui = (Struct_801E47AC*)a_thread->ThisUserCheckType(lbl_804E6A64);
    if (gui != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_STRING_PARAM(name, 0);
        Struct_801E1A2C* screen = gui->fn_vt6C(name);
        if (screen != 0) {
            fn_80299770(gui);
            fn_80299888(screen);
            Struct_8017990C* game = fn_game();
            if (game != 0 && game->fn_vt2C(5)) {
                Struct_802991A4* m =
                    static_cast<Struct_802991A4*>(game->fn_8006202C("FSMDisplayModule"));
                if (m != 0) {
                    a_thread->PushUser(m->fn_8006CA14());
                    return GM_OK;
                }
            }
        }
    }
    return GM_EXCEPTION;
}

// 0x801E7CDC
// module.ShowLevelSelectModule(): the module
int fn_801E7CDC(gmThread* a_thread)
{
    Struct_801E47AC* gui = (Struct_801E47AC*)a_thread->ThisUserCheckType(lbl_804E6A64);
    if (gui != 0) {
        GM_CHECK_NUM_PARAMS(0);
        Struct_8017990C* game = fn_game();
        if (game != 0) {
            Struct_8026FD28* m =
                static_cast<Struct_8026FD28*>(game->fn_8006202C("LevelSelectModule"));
            if (m != 0) {
                m->fn_80270580(static_cast<Struct_801F65A4*>(gui));
                game->fn_vt2C(7);
                a_thread->PushUser(m->fn_8006CA14());
                return GM_OK;
            }
        }
    }
    return GM_EXCEPTION;
}

// 0x801E7E1C
// module.ShowCharSelectModule([flag]): the module
int fn_801E7E1C(gmThread* a_thread)
{
    // NON-MATCHING: first draft
    Struct_801E47AC* gui = (Struct_801E47AC*)a_thread->ThisUserCheckType(lbl_804E6A64);
    if (gui != 0) {
        GM_CHECK_NUM_PARAMS(0);
        Struct_8017990C* game = fn_game();
        if (game != 0) {
            Struct_80293A48* m =
                static_cast<Struct_80293A48*>(game->fn_8006202C("CharSelectModule"));
            if (m != 0) {
                fn_80294A74(m, static_cast<Struct_801F65A4*>(gui));
                if (a_thread->GetNumParams() == 1) {
                    GM_INT_PARAM(v, 0, 0);
                    if (fn_clampParam(v, lbl_804E5E00, lbl_804E5E04) == 1) {
                        m->unk20D = true;
                    } else {
                        m->unk20D = false;
                    }
                } else {
                    m->unk20D = false;
                }
                game->fn_vt2C(6);
                a_thread->PushUser(m->fn_8006CA14());
                return GM_OK;
            }
        }
    }
    return GM_EXCEPTION;
}

// 0x801E7FEC
// module.InitLayouts()
int fn_801E7FEC(gmThread* a_thread)
{
    Struct_801E47AC* gui = (Struct_801E47AC*)a_thread->ThisUserCheckType(lbl_804E6A64);
    if (gui != 0) {
        GM_CHECK_NUM_PARAMS(0);
        if (gui->fn_vt54()) {
            a_thread->PushInt(1);
            return GM_OK;
        }
        a_thread->PushInt(0);
    }
    return GM_EXCEPTION;
}

// 0x801E8100
// module.SetMessagesOn([on])
int fn_801E8100(gmThread* a_thread)
{
    Struct_801E47AC* gui = (Struct_801E47AC*)a_thread->ThisUserCheckType(lbl_804E6A64);
    if (gui != 0) {
        if (a_thread->GetNumParams() == 1) {
            GM_INT_PARAM(v, 0, 0);
            lbl_804E6A58 = fn_clampParam(v, lbl_804E5E08, lbl_804E5E0C) == 1;
        } else if (a_thread->GetNumParams() == 0) {
            lbl_804E6A58 = true;
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801E81E4
// (the garbage collector's mark callback: nothing to mark)
static void GM_CDECL fn_801E81E4(gmMachine* a_machine, gmUserObject* a_object, gmuint32 a_mark)
{
}

// 0x801E81E8
// The manager's script object is collected
static void GM_CDECL fn_801E81E8(gmMachine* a_machine, gmUserObject* a_object, gmuint32 a_mark)
{
    Struct_801E47AC* gui = (Struct_801E47AC*)a_object->m_user;
    if (gui != 0) {
        gui->fn_801E5A14();
    }
}

gmFunctionEntry lbl_8039EB70[] = {
    { "GetHUDisplayModule", fn_801E5EB4 },
    { "GetSplitsLayout", fn_801E5F54 },
    { "SetOverlayStyle", fn_801E6008 },
    { "GetOverlayStyle", fn_801E60B0 },
    { "SetOverlayVisible", fn_801E6160 },
    { "SetWidescreenBarsVisible", fn_801E6214 },
    { "GetWidescreenBarsVisible", fn_801E6350 },
    { "SetHeadingVisible", fn_801E6400 },
    { "GetHeadingVisible", fn_801E653C },
    { "GetHeadingTextWidget", fn_801E65EC },
    { "ClampToScreenSafe", fn_801E691C },
    { "SetOverLayPadErrorMessage", fn_801E66EC },
    { "ClearOverLayPadErrorMessage", fn_801E67D4 },
    { "IsOverLayPadErrorMessageVisible", fn_801E685C },
};

gmFunctionEntry lbl_8039EBE0[] = {
    { "AddLayout", fn_801E6B88 },
    { "RemoveLayout", fn_801E6DF0 },
    { "RemoveAllLayouts", fn_801E6ECC },
    { "LoadXML", fn_801E6F74 },
    { "GetLayout", fn_801E7040 },
    { "GetActiveLayout", fn_801E71BC },
    { "SetActiveLayout", fn_801E72DC },
    { "GetExitLayout", fn_801E74F4 },
    { "SetExitLayout", fn_801E75C8 },
    { "InitLayouts", fn_801E7FEC },
    { "SetMessagesOn", fn_801E8100 },
    { "GetResolution", fn_801E76AC },
    { "SetResolution", fn_801E7818 },
    { "GetDefaultLayoutName", fn_801E7938 },
    { "ShowDebugLevelSelect", fn_801E7A10 },
    { "ShowFSMModule", fn_801E7B34 },
    { "ShowLevelSelectModule", fn_801E7CDC },
    { "ShowCharSelectModule", fn_801E7E1C },
};

// 0x801E8214
// Registers the display script functions and types
void fn_801E8214(gmMachine* a_machine)
{
    a_machine->RegisterLibrary(lbl_8039EB70, 14);
    a_machine->RegisterLibrary(lbl_8039EBE0, 18, "SBHUDisplayModule");
    lbl_804E6A60 = a_machine->CreateUserType("displayModule");
    lbl_804E6A64 = lbl_804E6A60;
    a_machine->RegisterTypeLibrary(lbl_804E6A60, lbl_8039EBE0, 18);
    a_machine->RegisterUserCallbacks(lbl_804E6A60, fn_801E81E4, fn_801E81E8, 0);
    fn_801E4734(a_machine);
    fn_801F2AC8(a_machine);
}
