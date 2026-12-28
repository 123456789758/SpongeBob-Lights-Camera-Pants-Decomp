// The file name is made up (the original's isn't known).
// main: starts everything, then loads and runs the game's states (a level or a menu screen) one
// after another; and which state runs next. The names are made up; unknown things keep their address
// names.
#include "engine/input/Gamepad.h"
#include "game/system/SBZone.h"
#include "game/system/GameMain.h"
#include "engine/text/FontCache.h"
#include "engine/system/GameLoop.h"
#include "engine/math/MatrixUtil.h"
#include "engine/memory/EngineHeap.h"
#include "engine/util/Clock.h"
#include "engine/text/StringTable.h"
#include "engine/text/TextRenderer.h"
#include "game/system/CookieJar.h"
#include "game/system/SaveStreams.h"
#include "game/system/ResetAndDisc.h"
#include "game/system/SBGame.h"
#include "game/system/SBGameGroup.h"
#include "game/menus/SBLoadingModule.h"
#include "game/UnlockIds.h"
#include "game/system/SBScriptLib.h"
#include "gmMachine.h"
#include "dolphin/os.h"
#include <stdlib.h>
#include <string.h>

// Engine start-up and per-frame functions (EngineSystems.cpp, CutScenePlayer.cpp, ResourceSystem.cpp)
void InitSystems();
void ShutdownSystems();
void SetCutSceneBuffer(void* a_mem, int a_size);
void ClearCutSceneBuffer();
void CancelLoading();
bool IsLoadingResources();

// RenderWare (only the parts used)
extern "C" {
RwMatrixTag* RwMatrixOptimize(RwMatrixTag* a_matrix, const void* a_tolerance);
RwCamera* RwCameraClear(RwCamera* a_camera, RwRGBA* a_color, int a_clearMode);
RwCamera* RwCameraShowRaster(RwCamera* a_camera, void* a_dev, unsigned int a_flags);
}
// The camera (GameLoop.cpp)
extern RwCamera* g_rwCamera;

// Registers the libraries (ScriptSystem.cpp)
extern void (*g_bindGameLibs)(gmMachine*);

// The last frame's seconds, whether a new state was asked for, the level to run and the kind of
// state (0 a level, 1 and 2 menus, 5 the boot movie)
float g_stateFrameTime;
bool g_isStateChanged;
int g_currentLevel;
int g_bootMode;

// The button assignments for the four pads: the button (GAMEPAD_) each of the game's actions is on.
// The actions come in blocks: the menus' first, then a block for each minigame
const unsigned char g_padButtonMap[0x7C] = {
    // 0x00 to 0x11: the menus' and the scripts' buttons (MENU_, ACTION_B_; 0x08, 0x09, 0x0B and 0x0E are not read)
    GAMEPAD_UP, GAMEPAD_DOWN, GAMEPAD_LEFT, GAMEPAD_RIGHT, GAMEPAD_A, GAMEPAD_Y, GAMEPAD_B, GAMEPAD_X, GAMEPAD_L,
    GAMEPAD_R, GAMEPAD_START, GAMEPAD_Z, GAMEPAD_START, GAMEPAD_A, GAMEPAD_Y, GAMEPAD_START, GAMEPAD_B, GAMEPAD_X,
    // 0x12: Charge!
    GAMEPAD_A,
    // 0x13 to 0x15: not read
    GAMEPAD_B, GAMEPAD_Y, GAMEPAD_X,
    // 0x16 to 0x19: Surface Tension (0x17 is not read)
    GAMEPAD_X, GAMEPAD_Y, GAMEPAD_B, GAMEPAD_A,
    // 0x1A to 0x1B: not read
    GAMEPAD_L, GAMEPAD_R,
    // 0x1C to 0x1F: The Tide Piper (0x1D and 0x1E are not read)
    GAMEPAD_A, GAMEPAD_B, GAMEPAD_X, GAMEPAD_A,
    // 0x20 to 0x22: Flingin' & Swingin'
    GAMEPAD_A, GAMEPAD_B, GAMEPAD_X,
    // 0x23 to 0x25: not read
    GAMEPAD_L, GAMEPAD_R, GAMEPAD_A,
    // 0x26 to 0x2A: Rock, Paper, Scissors
    GAMEPAD_Y, GAMEPAD_B, GAMEPAD_A, GAMEPAD_A, GAMEPAD_X,
    // 0x2B to 0x2C: Two Up
    GAMEPAD_A, GAMEPAD_X,
    // 0x2D: Hook, Line & Cheddar
    GAMEPAD_A,
    // 0x2E: not read
    GAMEPAD_A,
    // 0x2F: Blistering Barnacles
    GAMEPAD_A,
    // 0x30 to 0x33: not read
    GAMEPAD_L, GAMEPAD_L, GAMEPAD_R, GAMEPAD_R,
    // 0x34 to 0x36: Flippin' Out
    GAMEPAD_A, GAMEPAD_B, GAMEPAD_X,
    // 0x37 to 0x3B: Tethered & Weathered (0x38 is not read)
    GAMEPAD_A, GAMEPAD_B, GAMEPAD_A, GAMEPAD_B, GAMEPAD_X,
    // 0x3C to 0x3F: Machine Meltdown
    GAMEPAD_X, GAMEPAD_Y, GAMEPAD_A, GAMEPAD_B,
    // 0x40 to 0x42: Goo-ladiators
    GAMEPAD_A, GAMEPAD_B, GAMEPAD_X,
    // 0x43 to 0x48: Order Up (0x44 and 0x46 are not read)
    GAMEPAD_A, GAMEPAD_B, GAMEPAD_B, GAMEPAD_X, GAMEPAD_X, GAMEPAD_Y,
    // 0x49 to 0x4C: Rubble Rabble
    GAMEPAD_A, GAMEPAD_B, GAMEPAD_X, GAMEPAD_Y,
    // 0x4D: Weight & Sea
    GAMEPAD_A,
    // 0x4E to 0x50: Jellyfish Jamboree
    GAMEPAD_A, GAMEPAD_B, GAMEPAD_X,
    // 0x51 to 0x53: Inflatable Pants
    GAMEPAD_A, GAMEPAD_B, GAMEPAD_X,
    // 0x54 to 0x57: Rope Burn (0x55 and 0x56 are not read)
    GAMEPAD_A, GAMEPAD_X, GAMEPAD_B, GAMEPAD_A,
    // 0x58 to 0x5B: Pedal of Honor
    GAMEPAD_A, GAMEPAD_B, GAMEPAD_X, GAMEPAD_Y,
    // 0x5C to 0x5F: Rock Bottom
    GAMEPAD_B, GAMEPAD_A, GAMEPAD_X, GAMEPAD_Y,
    // 0x60 to 0x62: Floor It
    GAMEPAD_A, GAMEPAD_B, GAMEPAD_X,
    // 0x63 to 0x64: Beats Me
    GAMEPAD_A, GAMEPAD_B,
    // 0x65: not read
    GAMEPAD_X,
    // 0x66: Surf Resc-Goo
    GAMEPAD_A,
    // 0x67: not read
    GAMEPAD_A,
    // 0x68 to 0x6A: Breakin' Out
    GAMEPAD_A, GAMEPAD_B, GAMEPAD_X,
    // 0x6B: Jellyfish Swish
    GAMEPAD_A,
    // 0x6C to 0x6D: not read
    GAMEPAD_B, GAMEPAD_X,
    // 0x6E to 0x75: Jig on the Brig (only the face buttons, from 0x72, are read)
    GAMEPAD_UP, GAMEPAD_DOWN, GAMEPAD_LEFT, GAMEPAD_RIGHT, GAMEPAD_A, GAMEPAD_B, GAMEPAD_X, GAMEPAD_Y,
    // 0x76: Loot Scootin'
    GAMEPAD_A,
    // 0x77 to 0x78: not read
    GAMEPAD_X, GAMEPAD_B,
    // 0x79 to 0x7B: Seahorse Stampede
    GAMEPAD_A, GAMEPAD_X, GAMEPAD_B,
};

// 0x800DAB78
// The level to run
int GetCurrentLevel() {
    return g_currentLevel;
}

// 0x800DAB80
// Runs a level next
void SetNextLevel(int a_level) {
    g_bootMode = 0;
    g_currentLevel = a_level;
    g_isStateChanged = true;
}

// 0x800DAB98
// Runs another kind of state next
void ResetAndSetBootMode(int a_state) {
    g_currentLevel = 0;
    g_isStateChanged = true;
    g_bootMode = a_state;
}

// The PlayStation 2's IOP modules and their arguments. Nothing uses the table, but its strings are
// still in the game; writing them as a table is a guess
struct IopModule {
    /* 0x00 */ const char* m_file;
    /* 0x04 */ const char* m_args;
};
static const IopModule s_iopModules[] = {
    {"libsd.irx", ""},
    {"his.irx", ""},
    {"sio2man.irx", ""},
    {"mtapman.irx", ""},
    {"padman.irx", "thpri=50,56"},
    {"mcman.irx", ""},
    {"mcserv.irx", ""},
};

// A random seed: the sum of the date's six fields
static inline unsigned int SumDateTime(const DateTime& a_dateTime) {
#if AVOID_UB
    // the fields are separate members, not an array
    return a_dateTime.m_year + a_dateTime.m_month + a_dateTime.m_day + a_dateTime.m_hour + a_dateTime.m_minute
           + a_dateTime.m_second;
#else
    const int* fields = (const int*)&a_dateTime;
    unsigned int seed = 0;
    for (int i = 0; i < 6; i++) {
        seed += fields[i];
    }
    return seed;
#endif
}

// Clears all the frame buffers to black
static inline void ClearScreen() {
    if (g_rwCamera != 0) {
        RwCamera* camera = g_rwCamera;
        RwRGBA clear = {0, 0, 0, 0};
        clear.alpha = 0xFF;
        for (unsigned int i = 0; i < 3; i++) {
            // RenderWare's clear flags: the picture
            RwCameraClear(camera, &clear, 1);
            RwCameraShowRaster(camera, 0, 0);
        }
    }
}

// 0x800DABB0
int main() {
    char language[16] = "";
    InitConsole();
    g_bindGameLibs = BindSBLib;
    bool first = true;
    g_currentLevel = 0;
    int bytes = g_bestPlayerCount * 4 + g_groupCount * ((g_groupGameCount << 5) + 0x24);
    // Each save stream's size: three times the above plus 0x2C0, and 0xAE00 more, rounded up to
    // whole ints below
    bytes = (bytes + 0x2C0) * 3 + 0xAE00 + sizeof(int) - 1;
    GetSaveStreams()->AllocateStreams((bytes / 4 + 1) * 4 + 0xF00);
    InitFontCache();

    while (true) {
        if (!first && g_currentLevel == -1) {
            break;
        }
        InitSystems();
        InitGame();
        ShowBootLoadingScreen(3);
        if (first) {
            first = false;
            g_bootMode = 1;
            OSCalendarTime calendarTime;
            OSTicksToCalendarTime(OSGetTime(), &calendarTime);
            DateTime now(calendarTime.year, calendarTime.mon, calendarTime.mday, calendarTime.hour, calendarTime.min,
                         calendarTime.sec);
            srand(SumDateTime(now));
            g_bootMode = 1;
        }
        // mg_1008 gets a block of memory of its own
        void* block = 0;
        if (g_currentLevel >= 0) {
            if (strcmp(GetMiniGame(g_currentLevel)->m_id, "mg_1008") == 0) {
                block = malloc(0x300020);
                if (block != 0) {
                    SetCutSceneBuffer((void*)(((unsigned int)block + 0x1F) & ~0x1F), 0x300000);
                }
            }
        }
        g_input->SetButtonMap(0, g_padButtonMap, 0);
        g_input->SetButtonMap(1, g_padButtonMap, 0);
        g_input->SetButtonMap(2, g_padButtonMap, 0);
        g_input->SetButtonMap(3, g_padButtonMap, 0);
        g_input->SetEnabled(0, true);
        g_input->SetEnabled(1, true);
        g_input->SetEnabled(2, true);
        g_input->SetEnabled(3, true);
        Stopwatch timer;
        timer.Restart();
        if (OpenArchive("Data\\boot.pak") != 0) {
            LoadStringTable("boot.str");
            if (GetLanguage() == 0) {
                String name = GetTableString8("997-1");
                if (name.Length() > 0 && name.Length() < 16 &&
                    strcmp(name.CStr(), "997-1") != 0) {
                    strcpy(language, name.CStr());
                    SetLanguage(language);
                }
            }
            ShowBootLoadingScreen(3);
        }
        InitGameData();

        // Loads the state, then runs its frames until it's over
        bool started = false;
        bool waiting = true;
        while (true) {
            if (!waiting) {
                g_stateFrameTime = timer.Lap();
                StepGame(g_stateFrameTime);
                if (g_isStateChanged) {
                    g_isStateChanged = false;
                    if (!started) {
                        started = true;
                        CancelLoading();
                    }
                }
                if (started) {
                    waiting = !IsLoadingResources();
                }
            } else if (!started) {
                bool failed = true;
                if (g_bootMode != 0) {
                    switch (g_bootMode) {
                    case 2:
                        if (LoadLevelFiles(-1) && SwitchScreen(4)) {
                            waiting = false;
                        }
                        break;
                    case 1:
                        if (LoadLevelFiles(-1) && SwitchScreen(3)) {
                            waiting = false;
                        }
                        break;
                    case 5:
                        if (LoadLevelFiles(-1) && SwitchScreen(8)) {
                            waiting = false;
                        }
                        break;
                    }
                } else {
                    if (LoadLevelFiles(g_currentLevel) && SwitchScreen(6)) {
                        LoadingScreen* loadingScreen = (LoadingScreen*)GetScreen(6);
                        if (loadingScreen->ShowFor(g_currentLevel)) {
                            failed = false;
                            waiting = false;
                        }
                    }
                    if (failed) {
                        // The load failed: go to level 0, or quit if it was level 0
                        started = true;
                        g_currentLevel = (g_currentLevel == 0) ? -1 : 0;
                    }
                }
            } else {
                break;
            }
        }

        if (block != 0) {
            ClearCutSceneBuffer();
            free(block);
        }
        ClearScreen();
        GetCookieJar().ClearCookies();
        ShutdownGameData();
        UnloadStringTable("boot.str");
        MemCheck();
        g_scriptMachine->fn_8007CD1C();
        ReleaseAllFonts();
        ShutdownGame();
        ShutdownSystems();
    }
    GetSaveStreams()->FreeStreams();
    FreeBootLoadingScreen();
    FreeFontCache();
    ShutdownConsole();
    return 0;
}
