// The file name is made up (the original's isn't known).
// The game's start-up and top level state: the tables of mini-games, characters and interface
// sounds, switching screens, loading files, saving and loading, and menu navigation from the pads.
// The names are made up; unknown things keep their address names.
#include "game/system/SBGame.h"
#include "game/system/ObjectMakers.h"
#include "game/system/GameObjectType.h"
#include "game/system/SBLevel.h"
#include "game/system/SBLevelModule.h"
#include "game/menus/MemCardFSM.h"
#include "game/system/SBGameScreen.h"
#include "game/system/SaveStreams.h"
#include "game/ui/SBScreenFxModule.h"
#include "game/system/SBScriptLib.h"
#include "game/menus/FrontEndScreen.h"
#include "game/ui/SBHUDisplayModule.h"
#include "game/menus/SBLoadingModule.h"
#include "game/menus/BootScreen.h"
#include "game/movies/OpeningMoviesScreen.h"
#include "game/menus/FastTitleScreen.h"
#include "game/system/GameMain.h"
#include "game/minigames/bonus/tetheredandweathered/FSM.h"
#include "game/system/SBGameGroup.h"
#include "game/rendering/Viewport.h"
#include "game/UnlockIds.h"
#include "engine/macros.h"
#include "engine/system/GameLoop.h"
#include "engine/objects/GameObject.h"
#include "engine/camera/Camera.h"
#include "engine/camera/CameraMode.h"
#include "engine/input/Gamepad.h"
#include "engine/objects/parts/Module.h"
#include "engine/world/World.h"
#include "engine/rendering/RenderSystem.h"
#include "engine/text/StringTable.h"
#include "engine/input/Input.h"
#include "engine/files/CodeModule.h"
#include "engine/files/Streams.h"
#include "engine/memory/EngineHeap.h"
#include "engine/util/SharedString.h"
#include <new>
#include <stdlib.h>
#include <string.h>
#if QUICK_MENU_SCROLLING
#include "game/menus/QuickMenuScrolling.h"
#endif

// The interface object, the level's and common files, the demo state, where the front end starts,
// whether the picked game group is finished, the game's data and the language
MenuFSM* g_memCardFSM;
Archive* g_levelArchive;
Archive* g_commonArchive;
CodeModule* g_commonRad;
bool g_isDemo;
bool g_isDemoCutShort;
float g_demoTime;
int g_frontEndEntryPoint;
unsigned char g_isGroupFinished;
SBGameData* g_gameData;
const char* g_language;

MenuNav g_menuNav;

// Only exists inlined into the start-up code for g_menuNav
MenuNav::MenuNav() {
    m_pressed = 0;
    m_direction = 0;
    m_repeatTime = 0.0f;
    m_debounceTime = 0.0f;
    m_inputLock = INPUT_ALL;
    m_isEnabled = true;
    m_isPadRead[0] = true;
    m_isPadRead[1] = true;
    m_isPadRead[2] = true;
    m_isPadRead[3] = true;
    m_isCameraBlendIgnored = false;
}

MiniGameInfo g_minigames[0x23] = {
    {"mg_1000", "999-14", "999-5", "999-5", "999-5", "tex_missing", 0, 1, 0.5f, 0, ""},
    {"mg_0045", "999-26", "999-5", "999-5", "999-527", "tex_hud_0045", 0, 1, 0.5f, 2, "lss_seahorses"},
    {"mg_0003", "999-31", "999-5", "999-5", "999-524", "tex_hud_0003", 0, 1, 0.5f, 4, "lss_motherpearl"},
    {"mg_0033", "999-32", "999-5", "999-5", "999-512", "tex_hud_0033", 0, 1, 0.5f, 4, "lss_shantypants"},
    {"mg_0026", "999-33", "999-5", "999-5", "999-526", "tex_hud_0026", 0, 1, 0.5f, 4, "lss_surfresgoo"},
    {"mg_0046", "999-34", "999-5", "999-5", "999-513", "tex_hud_0046", 0, 1, 0.5f, 4, "lss_lootscootin"},
    {"mg_0028", "999-27", "999-5", "999-5", "999-529", "tex_hud_0028", 1, 1, 0.5f, 4, "lss_floorit"},
    {"mg_0012", "999-28", "999-5", "999-5", "999-528", "tex_hud_0012", 1, 1, 0.0f, 4, "lss_breakinout"},
    {"mg_0036", "999-29", "999-5", "999-5", "999-514", "tex_hud_0036", 1, 1, 0.5f, 4, "lss_beatsme"},
    {"mg_0044", "999-30", "999-5", "999-5", "999-515", "tex_hud_0044", 0, 1, 0.0f, 4, "lss_highdive"},
    {"mg_0005", "999-20", "999-5", "999-5", "999-504", "tex_hud_0005", 1, 1, 0.5f, 4, "lss_inflatablep"},
    {"mg_0013", "999-21", "999-5", "999-5", "999-502", "tex_hud_0013", 1, 1, 0.0f, 4, "lss_rockbottom"},
    {"mg_0032", "999-22", "999-5", "999-5", "999-517", "tex_hud_0032", 1, 1, 0.5f, 4, "lss_pedalhonor"},
    {"mg_0035", "999-23", "999-5", "999-5", "999-518", "tex_hud_0035", 1, 1, 0.0f, 2, "lss_weightsea"},
    {"mg_0043", "999-24", "999-5", "999-5", "999-505", "tex_hud_0043", 1, 1, 0.0f, 2, "lss_bouncers"},
    {"mg_0019", "999-16", "999-5", "999-5", "999-520", "tex_hud_0019", 1, 1, 0.0f, 4, "lss_jellyjam"},
    {"mg_0042", "999-17", "999-5", "999-5", "999-506", "tex_hud_0042", 1, 1, 0.0f, 2, "lss_rabbler"},
    {"mg_0010", "999-18", "999-5", "999-5", "999-507", "tex_hud_0010", 1, 1, 0.0f, 2, "lss_flingins"},
    {"mg_0006", "999-19", "999-5", "999-5", "999-516", "tex_hud_0006", 1, 1, 0.0f, 2, "lss_ropeburn"},
    {"mg_0018", "999-15", "999-5", "999-5", "999-521", "tex_hud_0018", 1, 1, 0.5f, 2, "lss_fastfood"},
    {"mg_0002", "999-10", "999-5", "999-5", "999-508", "tex_hud_0002", 1, 1, 0.5f, 2, "lss_machinem"},
    {"mg_0008", "999-11", "999-5", "999-5", "999-509", "tex_hud_0008", 1, 1, 0.5f, 2, "lss_tetheredw"},
    {"mg_0027", "999-12", "999-5", "999-5", "999-501", "tex_hud_0027", 1, 1, 0.5f, 4, "lss_gooladiators"},
    {"mg_0017", "999-13", "999-5", "999-5", "999-510", "tex_hud_0017", 1, 1, 0.5f, 4, "lss_surfacet"},
    {"mg_0004", "999-0", "999-5", "999-5", "999-522", "tex_hud_0004", 1, 1, 0.5f, 4, "lss_charge"},
    {"mg_0011", "999-1", "999-5", "999-5", "999-500", "tex_hud_0011", 1, 1, 0.5f, 2, "lss_blistering"},
    {"mg_0015", "999-2", "999-5", "999-5", "999-523", "tex_hud_0015", 1, 1, 0.5f, 2, "lss_tidepiper"},
    {"mg_0097", "999-3", "999-5", "999-5", "999-511", "tex_hud_0007", 0, 1, 0.5f, 4, "lss_hooklinec"},
    {"mg_0001", "999-4", "999-5", "999-5", "999-503", "tex_hud_0001", 1, 1, 0.5f, 2, "lss_flippin"},
    {"mg_0098", "999-35", "999-5", "999-5", "999-525", "tex_hud_0098", 0, 1, 0.5f, 0, "lss_twoup"},
    {"mg_0099", "999-25", "999-5", "999-5", "999-519", "tex_hud_0099", 1, 1, 0.5f, 0, "lss_rockpaper"},
    {"mg_1004", "999-36", "", "", "", "tex_missing", 0, 0, 0.5f, 0, ""},
    {"mg_1005", "999-37", "", "", "", "tex_missing", 0, 0, 0.5f, 0, ""},
    {"mg_1006", "999-38", "", "", "", "tex_missing", 0, 0, 0.5f, 0, ""},
    {"mg_1008", "999-40", "", "", "", "tex_missing", 0, 0, 0.5f, 0, ""},
};

CharacterInfo g_characters[6] = {
    {"SpongeBob", "999-700", "css_spongebob"},
    {"Squidward", "999-701", "css_squidward"},
    {"Sandy", "999-702", "css_sandy"},
    {"Plankton", "999-703", "css_plankton"},
    {"Patrick", "999-704", "css_patrick"},
    {"Krabs", "999-705", "css_krabs"},
};

CutSceneCharacter g_cutSceneCharacters[8] = {
    {"waiter", "999-800", "999-820", "999-840", "CutScene05"},
    {"lookout", "999-801", "999-821", "999-841", "CutScene04"},
    {"police", "999-802", "999-822", "999-842", "CutScene02"},
    {"maestro", "999-803", "999-823", "999-843", "CutScene01"},
    {"captive", "999-804", "999-824", "999-844", "CutScene06"},
    {"hunter", "999-805", "999-825", "999-845", "CutScene07"},
    {"prison", "999-806", "999-826", "999-846", "CutScene03"},
    {"stunt", "999-807", "999-827", "999-847"},
};

// The interface's sounds
struct UISound {
    /* 0x00 */ char m_name[0x20];
    /* 0x20 */ float m_time;
    /* 0x24 */ bool m_restore;
    /* 0x25 */ bool m_pauseMusic;
};
UISound g_uiSounds[4] = {
    {"ui_accept"},
    {"ui_cancel"},
    {"ui_denied"},
    {"ui_change"},
};

// Mini-game names the game checks for, whether the menus take input, and the longest frame time
const char* g_motherPearlGame = "mg_0003";
const char* g_hookLineGame = "mg_0097";
const char* g_tetheredGame = "mg_0008";
const char* g_lootScootinGame = "mg_0046";
bool g_menuNavEnabled = true;
float g_maxFrameTime = 0.033333335f;

// 0x800C5BDC
MiniGameInfo* GetMiniGame(int a_index) {
    return &g_minigames[a_index];
}

// 0x800C5BF0
// The mini-game's index by name (-1 if none)
int GetMiniGameIndex(const char* a_name) {
    for (int i = 0; i < ARRAY_SIZE(g_minigames); i++) {
        if (stricmp(g_minigames[i].m_id, a_name) == 0) {
            return i;
        }
    }
    return -1;
}

// 0x800C5C64
// How many mini-games can be picked
int GetMiniGameCount() {
    return 0x1F;
}

// 0x800C5C6C
CharacterInfo* GetCharacter(int a_index) {
    return &g_characters[a_index];
}

// 0x800C5C80
int GetCharacterCount() {
    return ARRAY_SIZE(g_characters);
}

// 0x800C5C88
// The character's index by name (-1 if none)
int GetCharacterIndex(const char* a_name) {
    for (int i = 0; i < ARRAY_SIZE(g_characters); i++) {
        if (stricmp(g_characters[i].m_name, a_name) == 0) {
            return i;
        }
    }
    return -1;
}

// 0x800C5CFC
CutSceneCharacter* GetCutSceneCharacter(int a_index) {
    return &g_cutSceneCharacters[a_index];
}

// 0x800C5D10
int GetCutSceneCharacterCount() {
    return ARRAY_SIZE(g_cutSceneCharacters);
}

inline int FindUISound(const char* a_name) {
    for (int i = 0; i < ARRAY_SIZE(g_uiSounds); i++) {
        if (stricmp(g_uiSounds[i].m_name, a_name) == 0) {
            return i;
        }
    }
    return -1;
}

// 0x800C5D18
void PlayUISound(const char* a_name) {
    PlayUISoundByIndex(FindUISound(a_name));
}

// 0x800C5D90
void PlayUISoundByIndex(int a_index) {
    if (g_world != 0 && a_index >= 0 && a_index < ARRAY_SIZE(g_uiSounds)) {
        UISound* sound = &g_uiSounds[a_index];
        if (sound != 0) {
            SBLevel* level = static_cast<SBLevel*>(g_world);
            level->PlaySound(sound->m_time, sound->m_name, sound->m_restore, sound->m_pauseMusic);
        }
    }
}

// The game's settings for how speed changes a sound's pitch and how near sounds are panned
static inline void SetUpSound(SoundSystem* a_soundSystem) {
    a_soundSystem->SetDopplerFactor(1.0f);
    a_soundSystem->SetPanDistance(6.0f);
}

// 0x800C5DF0
// Makes the game data, reads the save, registers each object type's maker and the screens
bool InitGameData() {
    g_memCardFSM = 0;
    g_gameData = new SBGameData;
    g_gameData->ResetAll();
    g_gameData->m_unlocks.UnlockStartingGames();
    SaveStreams* save = GetSaveStreams();
    MemoryStream* stream = &save->m_current;
    unsigned int size = stream->GetSize();
    if (size != 0) {
        stream->Seek(0, 0);
        StreamBuffer buf(stream, false, 0, 0);
        g_gameData->SerializeAll(&buf);
    }
    RegisterGameObjectType(GOT_GENERIC_PLAYER, new GenericPlayerMaker);
    RegisterGameObjectType(GOT_HANGING_ROPE, new HangingRopeMaker);
    RegisterGameObjectType(GOT_GOALIE, new GoalieMaker);
    RegisterGameObjectType(GOT_WIND, new WindMaker);
    RegisterGameObjectType(GOT_WIND_FOLLOWER, new WindFollowerMaker);
    RegisterGameObjectType(GOT_LINE, new LineMaker);
    RegisterGameObjectType(GOT_TEXT_OBJECT, new TextObjectMaker);
    RegisterGameObjectType(GOT_MINIGAME_EXAMPLE, new MinigameExampleMaker);
    RegisterGameObjectType(GOT_JELLYFISH, new JellyfishMaker);
    RegisterGameObjectType(GOT_ANIM_CONTROL_OBJECT, new AnimControlObjectMaker);
    RegisterGameObjectType(GOT_CHARGE_PLAYER, new ChargePlayerMaker);
    RegisterGameObjectType(GOT_CHARGE_WIG, new ChargeWigMaker);
    RegisterGameObjectType(GOT_CHARGE_TURNTABLE, new ChargeTurntableMaker);
    RegisterGameObjectType(GOT_CHARGE_CHECKPOINT, new ChargeCheckpointMaker);
    RegisterGameObjectType(GOT_CHARGE_FLOOR_TILE, new ChargeFloorTileMaker);
    RegisterGameObjectType(GOT_FS_CLIMBING_HOLD, new FSClimbingHoldMaker);
    RegisterGameObjectType(GOT_FS_CLIMBING_HOLD_MANAGER, new FSClimbingHoldManagerMaker);
    RegisterGameObjectType(GOT_FS_PLAYER, new FSPlayerMaker);
    RegisterGameObjectType(GOT_FS_PLAYER_CONNECTION, new FSPlayerConnectionMaker);
    RegisterGameObjectType(GOT_TB_OBJECT, new TBObjectMaker);
    RegisterGameObjectType(GOT_TB_OBJECT_MANAGER, new TBObjectManagerMaker);
    RegisterGameObjectType(GOT_TB_PLAYER, new TBPlayerMaker);
    RegisterGameObjectType(GOT_TB_TEAM_MANAGER, new TBTeamManagerMaker);
    RegisterGameObjectType(GOT_RPS_MANAGER, new RPSManagerMaker);
    RegisterGameObjectType(GOT_RPS_PLAYER, new RPSPlayerMaker);
    RegisterGameObjectType(GOT_TU_MANAGER, new TUManagerMaker);
    RegisterGameObjectType(GOT_TU_PLAYER, new TUPlayerMaker);
    RegisterGameObjectType(GOT_HLC_MANAGER, new HLCManagerMaker);
    RegisterGameObjectType(GOT_HLC_PLAYER, new HLCPlayerMaker);
    RegisterGameObjectType(GOT_HLC_PLAYER_PANTS, new HLCPlayerPantsMaker);
    RegisterGameObjectType(GOT_HLC_LINE, new HLCLineMaker);
    RegisterGameObjectType(GOT_ST_PLAYER, new STPlayerMaker);
    RegisterGameObjectType(GOT_ST_BUBBLE_MANAGER, new STBubbleManagerMaker);
    RegisterGameObjectType(GOT_PM_PLAYER, new PMPlayerMaker);
    RegisterGameObjectType(GOT_PM_BURGER_MANAGER, new PMBurgerManagerMaker);
    RegisterGameObjectType(GOT_TP_PLAYER, new TPPlayerMaker);
    RegisterGameObjectType(GOT_TP_KING_JELLYFISH, new TPKingJellyfishMaker);
    RegisterGameObjectType(GOT_TW_GROUND_PLAYER, new TWGroundPlayerMaker);
    RegisterGameObjectType(GOT_TW_KITE_PLAYER, new TWKitePlayerMaker);
    RegisterGameObjectType(GOT_TW_MANAGER, new TWManagerMaker);
    RegisterGameObjectType(GOT_TW_SCENERY, new TWSceneryMaker);
    RegisterGameObjectType(GOT_BB_PLANK, new BBPlankMaker);
    RegisterGameObjectType(GOT_BLISTERING_BARNACLES_PLAYER_OBJECT, new BlisteringBarnaclesPlayerObjectMaker);
    RegisterGameObjectType(GOT_RR_PLAYER, new RRPlayerMaker);
    RegisterGameObjectType(GOT_RR_CONVEYER, new RRConveyerMaker);
    RegisterGameObjectType(GOT_MM_PLAYER, new MMPlayerMaker);
    RegisterGameObjectType(GOT_MM_MACHINE, new MMMachineMaker);
    RegisterGameObjectType(GOT_MM_MANAGER, new MMManagerMaker);
    RegisterGameObjectType(GOT_GL_PLAYER, new GLPlayerMaker);
    RegisterGameObjectType(GOT_GL_MANAGER, new GLManagerMaker);
    RegisterGameObjectType(GOT_GL_LINE, new GLLineMaker);
    RegisterGameObjectType(GOT_GL_LAUNCHER, new GLLauncherMaker);
    RegisterGameObjectType(GOT_GL_STREAM, new GLStreamMaker);
    RegisterGameObjectType(GOT_FF_KITCHEN_HAND, new FFKitchenHandMaker);
    RegisterGameObjectType(GOT_FF_WAITER, new FFWaiterMaker);
    RegisterGameObjectType(GOT_FF_MANAGER, new FFManagerMaker);
    RegisterGameObjectType(GOT_FF_CUSTOMER, new FFCustomerMaker);
    RegisterGameObjectType(GOT_JJ_PLAYER, new JJPlayerMaker);
    RegisterGameObjectType(GOT_JJ_MANAGER, new JJManagerMaker);
    RegisterGameObjectType(GOT_JJ_EXTRACTOR, new JJExtractorMaker);
    RegisterGameObjectType(GOT_JJ_JELLYFISH, new JJJellyfishMaker);
    RegisterGameObjectType(GOT_JJ_WHIRLPOOL, new JJWhirlpoolMaker);
    RegisterGameObjectType(GOT_RB_CLIMBER, new RBClimberMaker);
    RegisterGameObjectType(GOT_RB_WINCHER, new RBWincherMaker);
    RegisterGameObjectType(GOT_RB_WINCH, new RBWinchMaker);
    RegisterGameObjectType(GOT_RB_MANAGER, new RBManagerMaker);
    RegisterGameObjectType(GOT_RS_PLAYER, new RSPlayerMaker);
    RegisterGameObjectType(GOT_RS_MANAGER, new RSManagerMaker);
    RegisterGameObjectType(GOT_WS_PLAYER, new WSPlayerMaker);
    RegisterGameObjectType(GOT_WS_LIFTER, new WSLifterMaker);
    RegisterGameObjectType(GOT_WS_MANAGER, new WSManagerMaker);
    RegisterGameObjectType(GOT_PH_PLAYER, new PHPlayerMaker);
    RegisterGameObjectType(GOT_PH_MANAGER, new PHManagerMaker);
    RegisterGameObjectType(GOT_IP_PLAYER, new IPPlayerMaker);
    RegisterGameObjectType(GOT_IP_MANAGER, new IPManagerMaker);
    RegisterGameObjectType(GOT_BM_PLAYER, new BMPlayerMaker);
    RegisterGameObjectType(GOT_BM_MANAGER, new BMManagerMaker);
    RegisterGameObjectType(GOT_BO_PLAYER, new BOPlayerMaker);
    RegisterGameObjectType(GOT_BO_MANAGER, new BOManagerMaker);
    RegisterGameObjectType(GOT_BO_JAILFISH, new BOJailfishMaker);
    RegisterGameObjectType(GOT_BO_WATCHLIGHT, new BOWatchlightMaker);
    RegisterGameObjectType(GOT_BO_SPRINGPAD, new BOSpringpadMaker);
    RegisterGameObjectType(GOT_BO_POLICE_ARM, new BOPoliceArmMaker);
    RegisterGameObjectType(GOT_SR_PLAYER, new SRPlayerMaker);
    RegisterGameObjectType(GOT_SR_MANAGER, new SRManagerMaker);
    RegisterGameObjectType(GOT_SD_PLAYER, new SDPlayerMaker);
    RegisterGameObjectType(GOT_SD_MANAGER, new SDManagerMaker);
    RegisterGameObjectType(GOT_WORLD_DISPLAY, new WorldDisplayMaker);
    RegisterGameObjectType(GOT_PROGRESS_MAP_MANAGER, new ProgressMapManagerMaker);
    RegisterGameObjectType(GOT_PLAYER_SHADOW, new PlayerShadowMaker);
    RegisterGameObjectType(GOT_FI_CAR, new FICarMaker);
    RegisterGameObjectType(GOT_FI_MANAGER, new FIManagerMaker);
    RegisterGameObjectType(GOT_MOP_PLAYER, new MOPPlayerMaker);
    RegisterGameObjectType(GOT_MOP_CLAMU, new MOPClamuMaker);
    RegisterGameObjectType(GOT_BROWSER_MANAGER, new BrowserManagerMaker);
    RegisterGameObjectType(GOT_CREDITS_MANAGER, new CreditsManagerMaker);
    RegisterGameObjectType(GOT_MINI_MAP, new MiniMapMaker);
    RegisterGameObjectType(GOT_YOINK_PLAYER_OBJECT, new YoinkPlayerObjectMaker);
    RegisterGameObjectType(GOT_YOINK_MANAGER, new YoinkManagerMaker);
    RegisterGameObjectType(GOT_LS_PLAYER, new LSPlayerMaker);
    RegisterGameObjectType(GOT_LS_MANAGER, new LSManagerMaker);
    RegisterGameObjectType(GOT_LS_DUTCHMAN, new LSDutchmanMaker);
    RegisterGameObjectType(GOT_SEA_HORSE_STAMPEDE_PLAYER, new SeaHorseStampedePlayerMaker);
    RegisterGameObjectType(GOT_SEA_HORSE_STAMPEDE_BALL, new SeaHorseStampedeBallMaker);
    RegisterFlashFileType();
    SetScreen(3, 0);
    SetScreen(4, 0);
    SetScreen(5, 0);
    SetScreen(1, 0);
    SetScreen(2, 0);
    g_memCardFSM = CreateMemCardFSM();
    SetUpSound(g_soundSystem);
    SetScriptPadMask();
    CreateFSMTable();
    g_menuNavEnabled = true;
    return true;
}

// 0x800C746C
void StepGame(float a_dt) {
    if (g_world != 0 && static_cast<SBLevel*>(g_world)->m_framesSinceLoad != 2) {
        a_dt = g_maxFrameTime < a_dt ? g_maxFrameTime : a_dt;
    }
    if (IsDemoRunning(false)) {
        bool pressed = false;
        g_demoTime += a_dt;
        for (int i = 0; i < 4; i++) {
            Gamepad* pad = g_input->GetPad(i, INPUT_ALL);
            if (pad != 0) {
                bool changed = false;
                if (pad->m_buttons != 0 && pad->m_buttons != pad->m_prevButtons) {
                    changed = true;
                }
                if (changed) {
                    pressed = true;
                    break;
                }
            }
        }
        if (g_demoTime > 30.0f || pressed || g_isDemoCutShort) {
            g_isDemo = false;
            g_isDemoCutShort = false;
            g_demoTime = 0.0f;
            SetNextLevel(0);
        }
    }
    UpdateMenuNav(&g_menuNav, a_dt);
    g_gameData->m_settings.ApplyPending();
    UpdateGame(a_dt);
}

// 0x800C75C4
void ShutdownGameData() {
    ModuleList* screen = GetScreen(g_activeScreen);
    if (screen != 0) {
        screen->Stop();
        delete screen;
        SetScreen(g_activeScreen, 0);
    }
    UnloadLevelFiles();
    g_gameData->RemoveAllGroups();
    if (g_gameData != 0) {
        delete g_gameData;
        g_gameData = 0;
    }
    g_memCardFSM->Release();
    DestroyFSMTable();
}

// 0x800C76C8
// Switches to the screen in the slot, making it first
bool SwitchScreen(int a_slot) {
    bool isStarted = false;
    if (a_slot == g_activeScreen) {
        return true;
    }
    switch (a_slot) {
    case 3: {
        BootScreen* screen = new BootScreen;
        isStarted = screen->Start();
        if (!isStarted) {
            delete screen;
            return false;
        }
        SetScreen(3, screen);
        break;
    }
    case 4: {
        OpeningMoviesScreen* screen = new OpeningMoviesScreen;
        isStarted = screen->Start();
        if (!isStarted) {
            delete screen;
            return false;
        }
        SetScreen(4, screen);
        break;
    }
    case 5:
        UnloadLevelFiles();
        isStarted = true;
        break;
    case 2: {
        LoadingScreen* loading = static_cast<LoadingScreen*>(GetScreen(6));
        SBHUDisplayModule* hud = loading->TakeHUD();
        g_pendingHUD = hud;
        FrontEndScreen* screen = new FrontEndScreen(hud);
        isStarted = screen->Start();
        if (!isStarted) {
            delete screen;
            g_pendingHUD = 0;
            return false;
        }
        if (loading != 0) {
            Module* system = loading->TakeLoadingModule();
            screen->AddModule(system, String("SBLoadingModule"));
            loading->Stop();
            delete loading;
            SetScreen(6, 0);
        }
        screen->m_isActive = true;
        SetScreen(2, screen);
        g_input->PushMask(INPUT_GAME);
        g_pendingHUD = 0;
        break;
    }
    case 1: {
        LoadingScreen* loading = static_cast<LoadingScreen*>(GetScreen(6));
        SBHUDisplayModule* hud = 0;
        if (loading != 0) {
            hud = loading->TakeHUD();
        }
        g_pendingHUD = hud;
        SBGameScreen* screen = new SBGameScreen(hud);
        isStarted = screen->Start();
        if (!isStarted) {
            delete screen;
            g_pendingHUD = 0;
            return false;
        }
        if (loading != 0) {
            Module* system = loading->TakeLoadingModule();
            if (system != 0 && screen != 0) {
                screen->AddModule(system, String("SBLoadingModule"));
            }
            loading->Stop();
            delete loading;
            SetScreen(6, 0);
        }
        screen->m_isActive = true;
        SetScreen(1, screen);
        g_input->PushMask(INPUT_GAME);
        g_pendingHUD = 0;
        break;
    }
    case 6: {
        LoadingScreen* screen = new LoadingScreen;
        if (!screen->Start()) {
            delete screen;
            return false;
        }
        SetScreen(6, screen);
        g_input->PushMask(INPUT_LOADING);
        isStarted = true;
        break;
    }
    case 8: {
        FastTitleScreen* screen = new FastTitleScreen;
        isStarted = screen->Start();
        if (!isStarted) {
            delete screen;
            return false;
        }
        SetScreen(8, screen);
        break;
    }
    case 9:
        break;
    }
    SetActiveScreen(a_slot);
    return isStarted;
}

// 0x800C7B8C
// Loads the common files and the level's (-1 = no level)
bool LoadLevelFiles(int a_level) {
    UnloadLevelFiles();
    g_commonArchive = OpenArchive("Data\\common.pak");
    if (g_commonArchive == 0) {
        return false;
    }
    LoadStringTable("common.str");
    {
        ArchiveFile file;
        if (!file.Open("Data\\common.rad", ARCHIVE_OPEN_READ)) {
            return false;
        }
        g_commonRad = LoadModule(&file, "Data\\common.rad");
        if (g_commonRad == 0) {
            return false;
        }
        file.Close();
    }
    FreeModuleSections(g_commonRad);
    if (a_level >= 0) {
        String path;
        path.Format("data\\%s.pak", g_minigames[a_level].m_id);
        g_levelArchive = OpenArchive(path.CStr());
        if (g_levelArchive == 0) {
            return false;
        }
    }
    return true;
}

// 0x800C7CF4
bool UnloadLevelFiles() {
    if (g_levelArchive != 0) {
        CloseArchive(g_levelArchive);
        g_levelArchive = 0;
    }
    if (g_commonRad != 0) {
        UnloadModule(g_commonRad);
        g_commonRad = 0;
    }
    if (g_commonArchive != 0) {
        UnloadStringTable("common.str");
        CloseArchive(g_commonArchive);
        g_commonArchive = 0;
    }
    return true;
}

// 0x800C7D70
// Has the current screen load the level's data; in a demo, unassigns the players' pads
bool LoadLevelData(int a_level) {
    LevelScreenBase* screen = static_cast<LevelScreenBase*>(GetScreen(g_activeScreen));
    if (screen != 0) {
        String path;
        path.Format("data\\%s.rad", g_minigames[a_level].m_id);
        if (!screen->LoadLevel(path.CStr(), a_level)) {
            return false;
        }
        if (g_isDemo) {
            g_demoTime = 0.0f;
            for (int i = 0; i < 4; i++) {
                PlayerRecord* player = g_gameData->GetProfile()->GetPlayer(i);
                player->m_padIndex = -1;
            }
        }
        return true;
    }
    return false;
}

// Whether the button bit went down this frame. Gamepad.h's IsNewlyPressed changes the code here.
inline unsigned char IsNewlyDown(Gamepad* a_pad, unsigned int a_bit) {
    return (a_pad->m_buttons & a_bit) != 0 && (a_pad->m_prevButtons & a_bit) == 0;
}

// The same for a button, through the pad's button map
inline unsigned char IsNewlyPressed(Gamepad* a_pad, unsigned char a_button) {
    unsigned char mapped = a_pad->m_buttonMap != 0 ? a_pad->m_buttonMap[a_button] : a_button;
    bool down = (a_pad->m_buttons & (1 << mapped)) != 0;
    if (down) {
        down = (a_pad->m_prevButtons & (1 << mapped)) == 0;
    }
    return down;
}

// 0x800C7EFC
// Reads the pads' sticks and buttons into the pressed bits; a held direction repeats
bool UpdateMenuNav(MenuNav* a_nav, float a_dt) {
    a_nav->m_pressed = 0;
    float stickX = 0.0f;
    float stickY = 0.0f;
    bool accept = false;
    bool cancel = false;
    bool start = false;
    bool other = false;
    bool cameraBlending = false;
    Viewport* view = g_viewportManager->m_current;
    if (view != 0) {
        Camera* camera = view->GetCamera();
        if (camera != 0) {
            cameraBlending = camera->GetMode()->m_blend < 1.0f;
        }
    }
    if ((!cameraBlending || a_nav->m_isCameraBlendIgnored) && g_menuNavEnabled) {
        for (int i = 0; i < ARRAY_SIZE(a_nav->m_isPadRead); i++) {
            if (a_nav->m_isPadRead[i]) {
                Gamepad* pad = g_input->GetPad(i, a_nav->m_inputLock);
                if (pad != 0) {
                    float padX = pad->GetAxis(0) / 127.0f;
                    float padY = pad->GetAxis(1) / 127.0f;
                    if (padY >= 0.0f && stickY >= 0.0f) {
                        if (padY > stickY) {
                            stickY = padY;
                        }
                    } else if (padY < 0.0f) {
                        if (stickY <= 0.0f && padY < stickY) {
                            stickY = padY;
                        }
                    }
                    if (padX >= 0.0f && stickX >= 0.0f) {
                        if (padX > stickX) {
                            stickX = padX;
                        }
                    } else if (padX < 0.0f) {
                        if (stickX <= 0.0f && padX < stickX) {
                            stickX = padX;
                        }
                    }
                    if ((a_nav->m_debounceTime += a_dt) >= 0.02f) {
                        accept |= IsNewlyPressed(pad, MENU_SELECT);
                        cancel |= IsNewlyPressed(pad, MENU_BACK);
                        start |= IsNewlyDown(pad, 1 << GAMEPAD_START);
                        other |= IsNewlyPressed(pad, MENU_SCOUT);
                    }
                    if (accept || cancel || start || other) {
                        a_nav->m_debounceTime = 0.0f;
                    }
                }
            }
        }
        switch (a_nav->m_direction) {
        case 0:
            if (stickY <= -0.2f) {
                a_nav->m_pressed |= 1 << MENU_UP;
                a_nav->m_direction = 1;
                a_nav->m_repeatTime = 0.0f;
            } else if (stickY >= 0.2f) {
                a_nav->m_pressed |= 1 << MENU_DOWN;
                a_nav->m_direction = 2;
                a_nav->m_repeatTime = 0.0f;
            }
            if (stickX <= -0.2f) {
                a_nav->m_pressed |= 1 << MENU_LEFT;
                a_nav->m_direction = 3;
                a_nav->m_repeatTime = 0.0f;
            } else if (stickX >= 0.2f) {
                a_nav->m_pressed |= 1 << MENU_RIGHT;
                a_nav->m_direction = 4;
                a_nav->m_repeatTime = 0.0f;
            } else if (accept) {
                a_nav->m_pressed |= 1 << MENU_SELECT;
            } else if (cancel) {
                a_nav->m_pressed |= 1 << MENU_BACK;
            } else if (start) {
                a_nav->m_pressed |= 1 << MENU_START;
            } else if (other) {
                a_nav->m_pressed |= 1 << MENU_SCOUT;
            }
            break;
        case 1:
            if (stickY <= -0.2f) {
#if QUICK_MENU_SCROLLING
                if (IsMenuRepeatDue(a_nav->m_repeatTime, a_dt)) {
                    a_nav->m_pressed |= 1 << MENU_UP;
                }
#else
                if ((a_nav->m_repeatTime += a_dt) >= 0.25f) {
                    a_nav->m_pressed |= 1 << MENU_UP;
                    a_nav->m_repeatTime = 0.0f;
                }
#endif
            } else {
                a_nav->m_direction = 0;
            }
            break;
        case 2:
            if (stickY >= 0.2f) {
#if QUICK_MENU_SCROLLING
                if (IsMenuRepeatDue(a_nav->m_repeatTime, a_dt)) {
                    a_nav->m_pressed |= 1 << MENU_DOWN;
                }
#else
                if ((a_nav->m_repeatTime += a_dt) >= 0.25f) {
                    a_nav->m_pressed |= 1 << MENU_DOWN;
                    a_nav->m_repeatTime = 0.0f;
                }
#endif
            } else {
                a_nav->m_direction = 0;
            }
            break;
        case 3:
            if (stickX <= -0.2f) {
#if QUICK_MENU_SCROLLING
                if (IsMenuRepeatDue(a_nav->m_repeatTime, a_dt)) {
                    a_nav->m_pressed |= 1 << MENU_LEFT;
                }
#else
                if ((a_nav->m_repeatTime += a_dt) >= 0.25f) {
                    a_nav->m_pressed |= 1 << MENU_LEFT;
                    a_nav->m_repeatTime = 0.0f;
                }
#endif
            } else {
                a_nav->m_direction = 0;
            }
            break;
        case 4:
            if (stickX >= 0.2f) {
#if QUICK_MENU_SCROLLING
                if (IsMenuRepeatDue(a_nav->m_repeatTime, a_dt)) {
                    a_nav->m_pressed |= 1 << MENU_RIGHT;
                }
#else
                if ((a_nav->m_repeatTime += a_dt) >= 0.25f) {
                    a_nav->m_pressed |= 1 << MENU_RIGHT;
                    a_nav->m_repeatTime = 0.0f;
                }
#endif
            } else {
                a_nav->m_direction = 0;
            }
            break;
        }
    }
    return true;
}

// 0x800C8548
// Resets the unlocks and saves the game data
bool NewGame() {
    SaveStreams* save = GetSaveStreams();
    MemoryStream* stream = &save->m_current;
    stream->m_pos = 0;
    stream->m_size = 0;
    StreamBuffer buf(stream, true, 0, 0);
    g_gameData->m_unlocks.ResetUnlocks();
    g_gameData->m_unlocks.UnlockStartingGames();
    g_gameData->SerializeAll(&buf);
    buf.Flush();
    return true;
}

// 0x800C85C8
bool LoadGame() {
    SaveStreams* save = GetSaveStreams();
    MemoryStream* stream = &save->m_current;
    stream->Seek(0, 0);
    StreamBuffer buf(stream, false, 0, 0);
    g_gameData->m_isLoading = 1;
    g_gameData->SerializeAll(&buf);
    g_gameData->m_isLoading = 0;
    g_gameData->m_settings.ApplyDeviceProfile();
    return true;
}

// 0x800C8668
bool SaveGame() {
    SaveStreams* save = GetSaveStreams();
    MemoryStream* stream = &save->m_current;
    stream->m_pos = 0;
    stream->m_size = 0;
    StreamBuffer buf(stream, true, 0, 0);
    g_gameData->SerializeAll(&buf);
    buf.Flush();
    return true;
}

static inline SBProfile* GetFirstProfile() {
    return &g_gameData->m_profiles[0];
}

// 0x800C86D0
// Sets the save screen's message: each player's character, the mini-game's name (-1 = none) and
// the play-through type
void SetSaveMessage(int a_game) {
    String message;
    if (a_game >= 0) {
        char codes[6] = {'#', '_', '%', '~', '<', '>'};
        char names[5] = {'^', '^', '^', '^', 0};
        SBProfile* profile = GetFirstProfile();
        if (profile->HasPadAssigned()) {
            for (unsigned int i = 0; i < 4; i++) {
                PlayerRecord* const player = profile->GetPlayer(i);
                if (player != 0 && player->m_name != 0) {
                    for (unsigned int j = 0; j < GetCharacterCount(); j++) {
                        if (stricmp(GetCharacter(j)->m_name, player->m_name) == 0) {
                            names[i] = codes[j];
                        }
                    }
                }
            }
        }
        String title = "";
        title = GetTableString8(g_minigames[a_game].m_nameTextId);
        message.Format("%s%s", names, title.CStr());
    } else {
        String title = GetTableString8("999-316");
        message.Format("%s", title.CStr());
    }
    switch (g_gameData->m_unlocks.m_playThruType) {
    case 0:
        message += " " + GetTableString8("999-317");
        break;
    case 1:
        message += " " + GetTableString8("999-318");
        break;
    case 2:
        message += " " + GetTableString8("999-319");
        break;
    }
    g_memCardFSM->m_saveName = message.CStr();
}

// 0x800C89F4
// Shows the save screen
void ShowSaveMenu(int a_game) {
    SetSaveMessage(a_game);
    g_memCardFSM->SetState("S_SAVEGAME");
}

// 0x800C8A34
// Whether a demo is running. Without a_all, only on the level screen once loading is done
bool IsDemoRunning(bool a_all) {
    if (a_all) {
        return g_isDemo;
    }
    if (g_activeScreen == 0) {
        return false;
    }
    if (GetScreen(g_activeScreen)->GetModule("SBLoadingModule")) {
        return false;
    }
    return g_activeScreen == 1 ? g_isDemo : false;
}

// 0x800C8AB4
// Copies the character's localized name into a_out, one byte per character
void GetLocalizedPlayerName(const char* a_name, char* a_out) {
    int found = -1;
    for (int i = 0; i < ARRAY_SIZE(g_characters); i++) {
        if (stricmp(a_name, g_characters[i].m_name) == 0) {
            found = i;
        }
    }
    const unsigned short* text = 0;
    if (found == -1 || !GetTableString(g_characters[found].m_nameTextId, &text, 0)) {
        *a_out = 0;
        return;
    }
    int length = 0;
    while (text[length] != 0) {
        a_out[length] = (char)text[length];
        length++;
    }
    a_out[length] = 0;
}

// 0x800C8B94
const char* GetLanguage() {
    return g_language;
}

// 0x800C8B9C
void SetLanguage(const char* a_code) {
    g_language = a_code;
}

// 0x800C8BA4
// Whether the mini-game is one of Mother Pearl, Hook Line, Tethered or Loot Scootin'
bool IsBonusGame(const char* a_name) {
    if (stricmp(a_name, g_motherPearlGame) == 0 || stricmp(a_name, g_hookLineGame) == 0 ||
        stricmp(a_name, g_tetheredGame) == 0 || stricmp(a_name, g_lootScootinGame) == 0) {
        return true;
    }
    return false;
}

// 0x800C8C24
// Whether the mini-game is a tie breaker (mg_0098, mg_0099)
bool IsTieBreaker(const char* a_name) {
    if (stricmp(a_name, "mg_0098") == 0 || stricmp(a_name, "mg_0099") == 0) {
        return true;
    }
    return false;
}
