// The file name is made up (the original's isn't known).
// SBDisplayModule's script object and the display script functions: the HUD module's (overlay, splits
// layout, pad error message) and those of the script type "displayModule" (layouts, layout files,
// resolution, the game's menu modules). Named after their script functions (real); the gmf prefix
// and the other names are made up.
#include "game/ui/DisplayLayoutLib.h"
#include "game/ui/SBDisplayModule.h"
#include "game/ui/SBHUDisplayModule.h"
#include "game/ui/widgets/Widget.h"
#include "game/menus/SBLevelSelectModule.h"
#include "game/menus/SBCharSelectModule.h"
#include "game/menus/SBFSMDisplayModule.h"
#include "game/rendering/PrimitivePasses.h"
#include "game/menus/SBLoadingModule.h"
#include "game/ui/OverlayLayout.h"
#include "game/ui/widgets/TextWidget.h"
#include "game/UnlockIds.h"
#if E3_DEMO_MODE
#include "game/system/SBScriptLib.h"
#endif
#include "engine/system/GameLoop.h"
#include "engine/sound/StringArray.h"
#include "engine/memory/EngineHeap.h"
#include "gmThread.h"
#include "gmMachine.h"
#include "gmUserObject.h"
#include "gmArrayLib.h"
#include <string.h>
#include "engine/macros.h"

extern "C" int stricmp(const char* a, const char* b);

gmType s_displayModuleType;
gmType GM_DISPLAYMODULE;
extern bool g_messagesOn;  // whether messages are on (SBDisplayModule.cpp)
// OverlayLayout.cpp
extern const char* g_padErrorTextIds[8];

#pragma explicit_zero_data on
// The limits of the script functions' flags
int g_minShowFlag = 0;
int g_maxShowFlag = 1;
int g_minCharSelectFlag = 0;
int g_maxCharSelectFlag = 1;
int g_minMessagesFlag = 0;
int g_maxMessagesFlag = 1;
#pragma explicit_zero_data off

#define GAME_SCREEN()                                                                                                  \
    static_cast<LevelScreenBase*>(reinterpret_cast<ModuleList*>(GetScreen(g_activeScreen)))

// NULL if there isn't one
static inline SBHUDisplayModule* GetActiveHUD()
{
    return static_cast<SBHUDisplayModule*>(GAME_SCREEN()->GetModule("HUD"));
}

template class StringKeyTable<DisplayLayout*>;

// 0x801E5EB4
// GetHUDisplayModule()
int gmfGetHUDisplayModule(gmThread* a_thread)
{
    SBHUDisplayModule* hud = GetActiveHUD();
    if (hud != 0) {
        a_thread->PushUser(hud->GetScriptObject());
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801E5F54
// GetSplitsLayout()
int gmfGetSplitsLayout(gmThread* a_thread)
{
    SBHUDisplayModule* hud = GetActiveHUD();
    if (hud == 0) {
        return GM_EXCEPTION;
    }
    if (hud->m_splitsLayout == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushUser(hud->m_splitsLayout->GetScriptObject());
    return GM_OK;
}

// 0x801E6008
// SetOverlayStyle(style)
int gmfSetOverlayStyle(gmThread* a_thread)
{
    SBHUDisplayModule* hud = GetActiveHUD();
    if (hud == 0) {
        return GM_EXCEPTION;
    }
    OverlayLayout* overlay = hud->m_overlay;
    if (overlay == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(style, 0);
    overlay->SetOverlayStyle(style);
    return GM_OK;
}

// 0x801E60B0
// GetOverlayStyle()
int gmfGetOverlayStyle(gmThread* a_thread)
{
    SBHUDisplayModule* hud = GetActiveHUD();
    if (hud == 0) {
        return GM_EXCEPTION;
    }
    OverlayLayout* overlay = hud->m_overlay;
    if (overlay == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(0);
    a_thread->PushInt(overlay->m_overlayStyle);
    return GM_OK;
}

// 0x801E6160
// SetOverlayVisible(visible)
int gmfSetOverlayVisible(gmThread* a_thread)
{
    SBHUDisplayModule* hud = GetActiveHUD();
    if (hud == 0) {
        return GM_EXCEPTION;
    }
    OverlayLayout* overlay = hud->m_overlay;
    if (overlay == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(visible, 0);
    overlay->m_visible = visible == 1;
    return GM_OK;
}

// 0x801E6214
// SetWidescreenBarsVisible(visible, [time])
int gmfSetWidescreenBarsVisible(gmThread* a_thread)
{
    SBHUDisplayModule* hud = GetActiveHUD();
    if (hud == 0) {
        return GM_EXCEPTION;
    }
    OverlayLayout* overlay = hud->m_overlay;
    if (overlay == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(visible, 0);
    if (a_thread->GetNumParams() == 1) {
        overlay->SetWidescreenBarsVisible(visible >= 1, 0.0f);
    } else if (a_thread->GetNumParams() == 2) {
        GM_CHECK_FLOAT_PARAM(time, 1);
        overlay->SetWidescreenBarsVisible(visible >= 1, time);
    }
    return GM_OK;
}

// 0x801E6350
// GetWidescreenBarsVisible()
int gmfGetWidescreenBarsVisible(gmThread* a_thread)
{
    SBHUDisplayModule* hud = GetActiveHUD();
    if (hud == 0) {
        return GM_EXCEPTION;
    }
    OverlayLayout* overlay = hud->m_overlay;
    if (overlay == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(0);
    a_thread->PushInt(overlay->m_areBarsVisible);
    return GM_OK;
}

// 0x801E6400
// SetHeadingVisible(visible, [time])
int gmfSetHeadingVisible(gmThread* a_thread)
{
    SBHUDisplayModule* hud = GetActiveHUD();
    if (hud == 0) {
        return GM_EXCEPTION;
    }
    OverlayLayout* overlay = hud->m_overlay;
    if (overlay == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(visible, 0);
    if (a_thread->GetNumParams() == 1) {
        overlay->SetHeadingVisible(visible >= 1, 0.0f);
    } else if (a_thread->GetNumParams() == 2) {
        GM_CHECK_FLOAT_PARAM(time, 1);
        overlay->SetHeadingVisible(visible >= 1, time);
    }
    return GM_OK;
}

// 0x801E653C
// GetHeadingVisible()
int gmfGetHeadingVisible(gmThread* a_thread)
{
    SBHUDisplayModule* hud = GetActiveHUD();
    if (hud == 0) {
        return GM_EXCEPTION;
    }
    OverlayLayout* overlay = hud->m_overlay;
    if (overlay == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(0);
    a_thread->PushInt(overlay->m_isHeadingVisible);
    return GM_OK;
}

// 0x801E65EC
// GetHeadingTextWidget() (it pushes whether the heading is visible first)
int gmfGetHeadingTextWidget(gmThread* a_thread)
{
    SBHUDisplayModule* hud = GetActiveHUD();
    if (hud == 0) {
        return GM_EXCEPTION;
    }
    OverlayLayout* overlay = hud->m_overlay;
    if (overlay == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(0);
    a_thread->PushInt(overlay->m_isHeadingVisible);
    a_thread->PushUser(overlay->m_headingText->GetScriptObject());
    return GM_OK;
}

// 0x801E66EC
// SetOverLayPadErrorMessage(message)
int gmfSetOverLayPadErrorMessage(gmThread* a_thread)
{
    SBHUDisplayModule* hud = GetActiveHUD();
    if (hud == 0) {
        return GM_EXCEPTION;
    }
    OverlayLayout* overlay = hud->GetOverlay();
    if (overlay == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(message, 0);
    if (message >= 0 && message <= ARRAY_SIZE(g_padErrorTextIds) - 1) {
        if (!overlay->IsOverLayPadErrorMessageVisible()) {
            overlay->SetOverLayPadErrorMessage(true, message);
        }
    } else {
        return GM_EXCEPTION;
    }
    return GM_OK;
}

// 0x801E67D4
// ClearOverLayPadErrorMessage()
int gmfClearOverLayPadErrorMessage(gmThread* a_thread)
{
    SBHUDisplayModule* hud = GetActiveHUD();
    if (hud == 0) {
        return GM_EXCEPTION;
    }
    OverlayLayout* overlay = hud->m_overlay;
    if (overlay == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(0);
    overlay->SetOverLayPadErrorMessage(false, 0);
    return GM_OK;
}

// 0x801E685C
// IsOverLayPadErrorMessageVisible()
int gmfIsOverLayPadErrorMessageVisible(gmThread* a_thread)
{
    SBHUDisplayModule* hud = GetActiveHUD();
    if (hud == 0) {
        return GM_EXCEPTION;
    }
    OverlayLayout* overlay = hud->m_overlay;
    if (overlay == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(0);
    a_thread->PushInt(overlay->IsOverLayPadErrorMessageVisible() ? 1 : 0);
    return GM_OK;
}

// 0x801E691C
// ClampToScreenSafe(x, y, [margin]): the position kept in the safe area, as an array
int gmfClampToScreenSafe(gmThread* a_thread)
{
    SBHUDisplayModule* hud = GetActiveHUD();
    if (hud == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(2);
    GM_CHECK_FLOAT_PARAM(posX, 0);
    GM_CHECK_FLOAT_PARAM(posY, 1);
    float margin = 0.0f;
    if (a_thread->GetNumParams() > 2) {
        GM_CHECK_FLOAT_PARAM(value, 2);
        margin = value;
    }
    ClampToScreenSafe(margin, &posX, &posY);
    gmUserArray* array = gmUserArray_Create(a_thread->GetMachine(), 2);
    a_thread->PushNewUser(array, GM_ARRAY);
    array->SetAt(0, gmVariable(posX));
    array->SetAt(1, gmVariable(posY));
    return GM_OK;
}

// 0x801E6B88
// module.AddLayout(name, [back layout]): the new layout
int gmfSBHUDisplayModuleAddLayout(gmThread* a_thread)
{
    SBDisplayModule* display = (SBDisplayModule*)a_thread->ThisUserCheckType(GM_DISPLAYMODULE);
    if (display != 0) {
        GM_CHECK_NUM_PARAMS(1);
        if (a_thread->GetNumParams() == 1) {
            GM_CHECK_STRING_PARAM(name, 0);
            DisplayLayout* layout = display->AddLayout(name, "");
            if (layout != 0) {
                a_thread->PushUser(layout->GetScriptObject());
                return GM_OK;
            }
        } else if (a_thread->GetNumParams() == 2) {
            GM_CHECK_STRING_PARAM(name, 0);
            GM_CHECK_STRING_PARAM(back, 1);
            DisplayLayout* layout = display->AddLayout(name, back);
            if (layout != 0) {
                a_thread->PushUser(layout->GetScriptObject());
                return GM_OK;
            }
        }
    }
    return GM_EXCEPTION;
}

// 0x801E6DF0
// module.RemoveLayout(layout)
int gmfSBHUDisplayModuleRemoveLayout(gmThread* a_thread)
{
    SBDisplayModule* display = (SBDisplayModule*)a_thread->ThisUserCheckType(GM_DISPLAYMODULE);
    if (display != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_USER_PARAM(DisplayLayout*, GM_DISPLAYLAYOUT, layout, 0);
        if (layout != 0 && display->RemoveLayout(layout->m_name)) {
            return GM_OK;
        }
    }
    return GM_EXCEPTION;
}

// 0x801E6ECC
// module.RemoveAllLayouts()
int gmfSBHUDisplayModuleRemoveAllLayouts(gmThread* a_thread)
{
    SBDisplayModule* display = (SBDisplayModule*)a_thread->ThisUserCheckType(GM_DISPLAYMODULE);
    if (display != 0) {
        GM_CHECK_NUM_PARAMS(0);
        if (display->RemoveAllLayouts()) {
            return GM_OK;
        }
    }
    return GM_EXCEPTION;
}

// 0x801E6F74
// module.LoadXML(file)
int gmfSBHUDisplayModuleLoadXML(gmThread* a_thread)
{
    SBDisplayModule* display = (SBDisplayModule*)a_thread->ThisUserCheckType(GM_DISPLAYMODULE);
    if (display != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_STRING_PARAM(file, 0);
        if (display->LoadXML(file)) {
            return GM_OK;
        }
    }
    return GM_EXCEPTION;
}

// 0x801E7040
// module.GetLayout(name): the layout, or NULL
int gmfSBHUDisplayModuleGetLayout(gmThread* a_thread)
{
    SBDisplayModule* display = (SBDisplayModule*)a_thread->ThisUserCheckType(GM_DISPLAYMODULE);
    if (display != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_STRING_PARAM(name, 0);
        DisplayLayout* layout = display->GetLayout(name);
        if (layout != 0) {
            a_thread->PushUser(layout->GetScriptObject());
        } else {
            a_thread->PushNull();
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801E71BC
// module.GetActiveLayout(): the layout, or NULL
int gmfSBHUDisplayModuleGetActiveLayout(gmThread* a_thread)
{
    SBDisplayModule* display = (SBDisplayModule*)a_thread->ThisUserCheckType(GM_DISPLAYMODULE);
    if (display != 0) {
        GM_CHECK_NUM_PARAMS(0);
        if (display->m_activeLayout != 0) {
            a_thread->PushUser(display->m_activeLayout->GetScriptObject());
        } else {
            a_thread->PushNull();
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801E72DC
// module.SetActiveLayout(name): pushes the module if the layout changes
int gmfSBHUDisplayModuleSetActiveLayout(gmThread* a_thread)
{
    SBDisplayModule* display = (SBDisplayModule*)a_thread->ThisUserCheckType(GM_DISPLAYMODULE);
    if (display != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_STRING_PARAM(name, 0);
        LevelScreenBase* game = GAME_SCREEN();
        if (game != 0) {
            SBLoadingModule* loading =
                reinterpret_cast<SBLoadingModule*>(game->GetModule("SBLoadingModule"));
            if (loading != 0 && !loading->IsFadedOut()) {
                loading->m_pendingLayouts.Add(String(name));
                return GM_OK;
            }
        }
        bool changed = false;
        if (display->m_activeLayout != 0 && stricmp(display->m_activeLayout->m_name.CStr(), name) != 0) {
            changed = true;
        }
        if (display->SetActiveLayout(name)) {
            if (changed) {
                a_thread->PushUser(display->GetUserObject());
                return GM_OK;
            }
            return GM_OK;
        }
    }
    return GM_EXCEPTION;
}

// 0x801E74F4
// module.GetExitLayout()
int gmfSBHUDisplayModuleGetExitLayout(gmThread* a_thread)
{
    SBDisplayModule* display = (SBDisplayModule*)a_thread->ThisUserCheckType(GM_DISPLAYMODULE);
    if (display != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushNewString(display->m_exitLayoutName.CStr());
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801E75C8
// module.SetExitLayout(name)
int gmfSBHUDisplayModuleSetExitLayout(gmThread* a_thread)
{
    SBDisplayModule* display = (SBDisplayModule*)a_thread->ThisUserCheckType(GM_DISPLAYMODULE);
    if (display != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_STRING_PARAM(name, 0);
        display->SetExitLayout(name);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801E76AC
// module.GetResolution(): an array of the width and height
int gmfSBHUDisplayModuleGetResolution(gmThread* a_thread)
{
    SBDisplayModule* display = (SBDisplayModule*)a_thread->ThisUserCheckType(GM_DISPLAYMODULE);
    if (display != 0) {
        GM_CHECK_NUM_PARAMS(0);
        gmUserArray* array = gmUserArray_Create(a_thread->GetMachine(), 2);
        a_thread->PushNewUser(array, GM_ARRAY);
        array->SetAt(0, gmVariable(display->GetWidth()));
        array->SetAt(1, gmVariable(display->GetHeight()));
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801E7818
// module.SetResolution(array)
int gmfSBHUDisplayModuleSetResolution(gmThread* a_thread)
{
    SBDisplayModule* display = (SBDisplayModule*)a_thread->ThisUserCheckType(GM_DISPLAYMODULE);
    if (display != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_USER_PARAM(gmUserArray*, GM_ARRAY, array, 0);
        gmVariable width = array->GetAt(0);
        gmVariable height = array->GetAt(1);
        Vector2 size;
        size.x = width.m_value.m_float;
        size.y = height.m_value.m_float;
        display->SetResolution(&size);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801E7938
// module.GetDefaultLayoutName()
int gmfSBHUDisplayModuleGetDefaultLayoutName(gmThread* a_thread)
{
    SBDisplayModule* display = (SBDisplayModule*)a_thread->ThisUserCheckType(GM_DISPLAYMODULE);
    if (display != 0) {
        a_thread->PushNewString(display->GetDefaultLayoutName().CStr());
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801E7A10
// module.ShowDebugLevelSelect([show]): always fails (see SBDisplayModule::ShowDebugLevelSelect)
int gmfSBHUDisplayModuleShowDebugLevelSelect(gmThread* a_thread)
{
    SBDisplayModule* display = (SBDisplayModule*)a_thread->ThisUserCheckType(GM_DISPLAYMODULE);
    if (display != 0) {
        if (a_thread->GetNumParams() == 1) {
            GM_INT_PARAM(show, 0, 0);
            if (display->ShowDebugLevelSelect(Clamp(show, g_minShowFlag, g_maxShowFlag) == 1)) {
                return GM_OK;
            }
        } else if (a_thread->GetNumParams() == 0) {
            if (display->ShowDebugLevelSelect(true)) {
                return GM_OK;
            }
        }
        return GM_EXCEPTION;
    }
    return GM_EXCEPTION;
}

// 0x801E7B34
// module.ShowFSMModule(layout): the module
int gmfSBHUDisplayModuleShowFSMModule(gmThread* a_thread)
{
    SBDisplayModule* display = (SBDisplayModule*)a_thread->ThisUserCheckType(GM_DISPLAYMODULE);
    if (display != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_STRING_PARAM(name, 0);
        DisplayLayout* layout = display->GetLayout(name);
        if (layout != 0) {
            SetFSMDisplayGUI(display);
            SetFSMDisplayLayout(layout);
            LevelScreenBase* game = GAME_SCREEN();
            if (game != 0 && game->SetState(5)) {
                SBFSMDisplayModule* module =
                    static_cast<SBFSMDisplayModule*>(game->GetModule("FSMDisplayModule"));
                if (module != 0) {
                    a_thread->PushUser(module->GetUserObject());
                    return GM_OK;
                }
            }
        }
    }
    return GM_EXCEPTION;
}

// 0x801E7CDC
// module.ShowLevelSelectModule(): the module
int gmfSBHUDisplayModuleShowLevelSelectModule(gmThread* a_thread)
{
    SBDisplayModule* display = (SBDisplayModule*)a_thread->ThisUserCheckType(GM_DISPLAYMODULE);
    if (display != 0) {
        GM_CHECK_NUM_PARAMS(0);
        LevelScreenBase* game = GAME_SCREEN();
        if (game != 0) {
            SBLevelSelectModule* module =
                static_cast<SBLevelSelectModule*>(game->GetModule("LevelSelectModule"));
            if (module != 0) {
                module->ShowLevelSelectModule(static_cast<SBHUDisplayModule*>(display));
                game->SetState(7);
                a_thread->PushUser(module->GetUserObject());
                return GM_OK;
            }
        }
    }
    return GM_EXCEPTION;
}

// 0x801E7E1C
// module.ShowCharSelectModule([flag]): the module
int gmfSBHUDisplayModuleShowCharSelectModule(gmThread* a_thread)
{
    SBDisplayModule* display = (SBDisplayModule*)a_thread->ThisUserCheckType(GM_DISPLAYMODULE);
    if (display != 0) {
        GM_CHECK_NUM_PARAMS(0);
        LevelScreenBase* game = GAME_SCREEN();
        if (game != 0) {
            SBCharSelectModule* module =
                static_cast<SBCharSelectModule*>(game->GetModule("CharSelectModule"));
            if (module != 0) {
                ShowCharSelectModule(module, static_cast<SBHUDisplayModule*>(display));
                if (a_thread->GetNumParams() == 1) {
                    GM_INT_PARAM(flag, 0, 0);
                    if (Clamp(flag, g_minCharSelectFlag, g_maxCharSelectFlag) == 1) {
                        module->m_isSetFromProfile = true;
                    } else {
                        module->m_isSetFromProfile = false;
                    }
                } else {
#if E3_DEMO_MODE
                    // E3 mode's menu never passes the flag: after Another Audition, go straight on to
                    // the selector with the same characters, once
                    const int titleEntry = 0;
                    const int levelSelectEntry = 1;
                    module->m_isSetFromProfile = g_frontEndEntryPoint == levelSelectEntry;
                    g_frontEndEntryPoint = titleEntry;
#else
                    module->m_isSetFromProfile = false;
#endif
                }
                game->SetState(6);
                a_thread->PushUser(module->GetUserObject());
                return GM_OK;
            }
        }
    }
    return GM_EXCEPTION;
}

// 0x801E7FEC
// module.InitLayouts()
int gmfSBHUDisplayModuleInitLayouts(gmThread* a_thread)
{
    SBDisplayModule* display = (SBDisplayModule*)a_thread->ThisUserCheckType(GM_DISPLAYMODULE);
    if (display != 0) {
        GM_CHECK_NUM_PARAMS(0);
        if (display->InitLayouts()) {
            a_thread->PushInt(1);
            return GM_OK;
        }
        a_thread->PushInt(0);
    }
    return GM_EXCEPTION;
}

// 0x801E8100
// module.SetMessagesOn([on])
int gmfSBHUDisplayModuleSetMessagesOn(gmThread* a_thread)
{
    SBDisplayModule* display = (SBDisplayModule*)a_thread->ThisUserCheckType(GM_DISPLAYMODULE);
    if (display != 0) {
        if (a_thread->GetNumParams() == 1) {
            GM_INT_PARAM(on, 0, 0);
            g_messagesOn = Clamp(on, g_minMessagesFlag, g_maxMessagesFlag) == 1;
        } else if (a_thread->GetNumParams() == 0) {
            g_messagesOn = true;
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801E81E4
// Nothing to mark
static void GM_CDECL DisplayModuleGCTrace(gmMachine* a_machine, gmUserObject* a_object, gmuint32 a_mark)
{
}

// 0x801E81E8
static void GM_CDECL DisplayModuleGCDestruct(gmMachine* a_machine, gmUserObject* a_object, gmuint32 a_mark)
{
    SBDisplayModule* display = (SBDisplayModule*)a_object->m_user;
    if (display != 0) {
        display->ClearScriptObject();
    }
}

gmFunctionEntry s_displayLib[] = {
    { "GetHUDisplayModule", gmfGetHUDisplayModule },
    { "GetSplitsLayout", gmfGetSplitsLayout },
    { "SetOverlayStyle", gmfSetOverlayStyle },
    { "GetOverlayStyle", gmfGetOverlayStyle },
    { "SetOverlayVisible", gmfSetOverlayVisible },
    { "SetWidescreenBarsVisible", gmfSetWidescreenBarsVisible },
    { "GetWidescreenBarsVisible", gmfGetWidescreenBarsVisible },
    { "SetHeadingVisible", gmfSetHeadingVisible },
    { "GetHeadingVisible", gmfGetHeadingVisible },
    { "GetHeadingTextWidget", gmfGetHeadingTextWidget },
    { "ClampToScreenSafe", gmfClampToScreenSafe },
    { "SetOverLayPadErrorMessage", gmfSetOverLayPadErrorMessage },
    { "ClearOverLayPadErrorMessage", gmfClearOverLayPadErrorMessage },
    { "IsOverLayPadErrorMessageVisible", gmfIsOverLayPadErrorMessageVisible },
};

gmFunctionEntry s_SBHUDisplayModuleLib[] = {
    { "AddLayout", gmfSBHUDisplayModuleAddLayout },
    { "RemoveLayout", gmfSBHUDisplayModuleRemoveLayout },
    { "RemoveAllLayouts", gmfSBHUDisplayModuleRemoveAllLayouts },
    { "LoadXML", gmfSBHUDisplayModuleLoadXML },
    { "GetLayout", gmfSBHUDisplayModuleGetLayout },
    { "GetActiveLayout", gmfSBHUDisplayModuleGetActiveLayout },
    { "SetActiveLayout", gmfSBHUDisplayModuleSetActiveLayout },
    { "GetExitLayout", gmfSBHUDisplayModuleGetExitLayout },
    { "SetExitLayout", gmfSBHUDisplayModuleSetExitLayout },
    { "InitLayouts", gmfSBHUDisplayModuleInitLayouts },
    { "SetMessagesOn", gmfSBHUDisplayModuleSetMessagesOn },
    { "GetResolution", gmfSBHUDisplayModuleGetResolution },
    { "SetResolution", gmfSBHUDisplayModuleSetResolution },
    { "GetDefaultLayoutName", gmfSBHUDisplayModuleGetDefaultLayoutName },
    { "ShowDebugLevelSelect", gmfSBHUDisplayModuleShowDebugLevelSelect },
    { "ShowFSMModule", gmfSBHUDisplayModuleShowFSMModule },
    { "ShowLevelSelectModule", gmfSBHUDisplayModuleShowLevelSelectModule },
    { "ShowCharSelectModule", gmfSBHUDisplayModuleShowCharSelectModule },
};

// 0x801E8214
void BindDisplayModuleLib(gmMachine* a_machine)
{
    a_machine->RegisterLibrary(s_displayLib, ARRAY_SIZE(s_displayLib));
    a_machine->RegisterLibrary(s_SBHUDisplayModuleLib, ARRAY_SIZE(s_SBHUDisplayModuleLib), "SBHUDisplayModule");
    GM_DISPLAYMODULE = a_machine->CreateUserType("displayModule");
    s_displayModuleType = GM_DISPLAYMODULE;
    a_machine->RegisterTypeLibrary(s_displayModuleType, s_SBHUDisplayModuleLib,
                                   ARRAY_SIZE(s_SBHUDisplayModuleLib));
    a_machine->RegisterUserCallbacks(s_displayModuleType, DisplayModuleGCTrace, DisplayModuleGCDestruct, 0);
    BindDisplayLayoutLib(a_machine);
    BindWidgetLib(a_machine);
}
