#ifndef GAME_SBLOADINGMODULE_H
#define GAME_SBLOADINGMODULE_H

// The file name is made up (the original's isn't known).
// The loading screen module and the game's system that runs it next to the HUD. SBLoadingModule is
// a real name; the other names are made up, and unknown things keep their address names.

#include "engine/objects/GameObject.h"

#include "game/ui/SBHUDisplayModule.h"
#include "game/ui/ResourceModule.h"
#include "game/ui/widgets/TextWidget.h"
#include "game/ui/widgets/TextureWidget.h"
#include "game/system/SBGame.h"
#include "game/system/SBZone.h"
#include "game/ui/widgets/MenuTreeWidget.h"
#include "engine/sound/StringArray.h"
#include "engine/util/Clock.h"

class TextureWidget;
class gmThread;
class gmUserObject;
class gmMachine;
class SoundInstance;

extern int g_activeScreen;  // GameLoop.cpp

// A colour made from its parts
struct SBLoadingModuleColor : public RwRGBAReal {
    SBLoadingModuleColor(float a_red, float a_green, float a_blue, float a_alpha) {
        red = a_red;
        green = a_green;
        blue = a_blue;
        alpha = a_alpha;
    }
    SBLoadingModuleColor(const SBLoadingModuleColor& a_other) {
        red = a_other.red;
        green = a_other.green;
        blue = a_other.blue;
        alpha = a_other.alpha;
    }
};

// The rehearsal menu's widgets
struct SBLoadingModuleWidgets {
    SBLoadingModuleWidgets() {
        unk8 = 0;
        m_panel = 0;
        m_items[0] = 0;
        m_items[1] = 0;
    }

    /* 0x00 */ Widget* m_panel;
    /* 0x04 */ TextureWidget* m_background;
    /* 0x08 */ int unk8;           // set to 0, never read
    /* 0x0C */ Widget* m_items[2];  // normal, rehearsal
};

// The loading screen module
class SBLoadingModule : public ResourceModule, public Signal {  // real (string)
public:
    // m_mode
    enum {
        MODE_STARTING,  // waiting for the screen's resources
        MODE_LOADING,
        MODE_CONTINUE,  // waiting for the player to go on
        MODE_FINISHED,
    };
    // m_phase
    enum {
        PHASE_REHEARSAL_MENU = 1,
        PHASE_FADE_IN_WAIT,
        PHASE_FADING_IN,
        PHASE_SHOWN,
        PHASE_FADING_OUT,
        PHASE_SEND_FINISHED,
        PHASE_DONE,
    };

    SBLoadingModule();
    virtual ~SBLoadingModule();
    virtual bool Start();
    virtual bool Update(float a_dt);
    virtual bool Draw(float a_dt);
    virtual bool Stop();

    // Lets the script animate the screen (at most every a_minTime seconds)
    bool AnimateScreen(float a_minTime);
    void UpdateRehearsalMenu(float a_dt);
    void UpdateFadeIn(float a_dt);
    void UpdateLoaded(float a_dt);
    void UpdateFadeOut(float a_dt);
    // Tells the scripts it's done (true if it's then to be deleted)
    bool SendFinished();
    DisplayLayout* GetLayout();
    static SBHUDisplayModule* GetHUD();
    // Lets the script set up the screen's panes
    void SetupPanes(DisplayLayout* a_screen);
    bool HideFullBackground();
    void SetMode(int a_mode);
    void DeleteScreen();
    // Whether it has faded out
    bool IsFadedOut();
    // Finishes: fades out once it may, then is deleted if a_deleteWhenDone
    void FinishLoading(bool a_deleteWhenDone);
    void StartFadeOut();
    void ShowFullBackground(bool a_show);
    bool StartForLevel(const char* a_levelName, int a_screenId);
    void CollectTips();
    // Whether the screen is animated while files load
    void SetAnimatesWhileLoading(bool a_animates);
    int GetScreenSlot();
    // Whether the rehearsal menu or the continue prompt is up
    bool IsWaiting() const { return m_mode == MODE_CONTINUE || m_phase == PHASE_REHEARSAL_MENU; }
    // Whether the continue prompt can be answered
    bool IsSkippable() const {
        return !m_isSkipped && m_phase >= PHASE_SHOWN && m_mode == MODE_CONTINUE;
    }
    // Whether its screen is the one that's up
    bool IsShown() {
        int screen = g_activeScreen;
        return screen == GetScreenSlot();
    }
    void CreateRehearsalMenu();
    void ChooseRehearsal(int a_choice);
    void fn_801FC5F8();  // empty
    bool IsRoomLoaded();
    // Whether the loading may go on (else the rehearsal menu comes up)
    bool MayFinish();
    // Whether it has loaded (and, with a_waitForPlayer, the player has gone on)
    bool IsLoaded(bool a_waitForPlayer);

    /* 0x84 */ int m_mode;
    /* 0x88 */ int m_phase;
    /* 0x8C */ bool unk8C;  // set by the kind of level, never read
    /* 0x8D */ bool unk8D;  // set by the kind of level, never read
    /* 0x8E */ bool m_isDeletedWhenDone;
    /* 0x8F */ char unk8F[0x98 - 0x8F];  // never used
    /* 0x98 */ SBLoadingModuleColor m_fadeColor;
    /* 0xA8 */ SBLoadingModuleColor m_fadeOutColor;
    /* 0xB8 */ String m_soundName;  // played once shown
    /* 0xBC */ SoundInstance* m_sound;
    /* 0xC0 */ bool m_isFontLoaded[3];  // which of the fonts it loaded
    /* 0xC3 */ bool m_isLoadFailed;
    /* 0xC4 */ Array<ResourceSetItem> m_resources;
    /* 0xD4 */ StringArray m_pendingLayouts;  // layouts to show on the HUD after the fade
    /* 0xE4 */ int m_minigameNumber;
    /* 0xE8 */ int m_screenId;
    /* 0xEC */ String m_numberText;
    /* 0xF0 */ String m_paddedNumberText;
    /* 0xF4 */ String m_titleId;
    /* 0xF8 */ String m_stringFile;
    /* 0xFC */ String m_texturePrefix;
    /* 0x100 */ bool m_isLoadingScreenFinished;
    /* 0x101 */ bool m_isFinishing;
    /* 0x104 */ int m_resourceCount;
    /* 0x108 */ int m_teamConfiguration;  // from the mini-game's data, passed to the screen's script
    /* 0x10C */ int m_screenType;  // which look the scripts give the screen
    /* 0x110 */ bool m_isSkipped;  // the player has gone on
    /* 0x114 */ DisplayLayout* m_rehearsalMenu;
    /* 0x118 */ MenuTreeWidget* m_menuTree;
    /* 0x11C */ SBLoadingModuleWidgets m_widgets;  // the rehearsal menu's
    /* 0x130 */ bool m_isRehearsal;
    /* 0x131 */ bool m_isScreenMade;
    /* 0x132 */ bool m_isScreenShown;
    /* 0x133 */ bool m_isMenuShown;
    /* 0x134 */ bool m_isChosen;  // whether normal or rehearsal has been chosen
    /* 0x135 */ bool m_isRewardsLevel;     // mg_1004 to mg_1007
    /* 0x136 */ bool m_isMoviePlayerLevel; // mg_1008
    /* 0x137 */ bool m_isFrontEnd;
    /* 0x138 */ Stopwatch m_updateClock;
    /* 0x158 */ Array<int> m_tips;  // the tips not shown yet
    /* 0x168 */ int m_tip;
    /* 0x16C */ int m_tipCount;  // tips shown
};

// Whether the loading screen is up and not finished
bool IsLoadingScreenUp();
// Shows the boot loading screen for some frames
bool ShowBootLoadingScreen(unsigned int a_frameCount);
// Frees what the boot loading screen kept
void FreeBootLoadingScreen();

// The game's systems while it loads: the HUD and the loading screen
class LoadingScreen : public Screen {
public:
    LoadingScreen();
    // 0x800C8CCC
    virtual ~LoadingScreen() {}
    virtual void CreateModules();
    virtual bool Start();
    virtual bool Update(float a_dt);
    virtual bool Draw(float a_dt);
    virtual bool Stop();
    virtual int GetOwnSlot();

    // Starts loading the screen with the given id
    bool ShowFor(int a_screen);
    int GetSlot() const;
    // Hand the loading screen and the HUD over
    SBLoadingModule* TakeLoadingModule();
    SBHUDisplayModule* TakeHUD();

    /* 0x10 */ SBHUDisplayModule* m_hud;
    /* 0x14 */ int m_screenId;
    /* 0x18 */ SBLoadingModule* m_loading;
    /* 0x1C */ char unk1C[4];  // never used
};

// Which of the screens' slots an id goes in
int GetScreenSlotFor(int a_screenId);
// Links a menu's items up and down, wrapping round
void LinkLoadingMenuItems(MenuTreeWidget* a_menu, Widget** a_items, unsigned int a_count);
// The name of a string id ("group-index")
String TextIdToString(unsigned int a_id);

#endif
