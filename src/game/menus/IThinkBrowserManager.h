#ifndef GAME_ITHINKBROWSERMANAGER_H
#define GAME_ITHINKBROWSERMANAGER_H

// The file name is made up (the original's isn't known).
// The collection browser's mode part (trading cards, figurines and the cross-save "csFig"
// figurines). The script parts of the gmf names are real; the other names are made up (the class
// and PerformInit follow a script function). Unknown things keep their address names.

#include "engine/objects/ScriptedObject.h"
#include "game/ui/widgets/Widget.h"

class gmThread;
class gmMachine;
class DisplayLayout;
class TextWidget;
class SBHUDisplayModule;
class SoundInstance;

enum {
    COLLECTION_CARDS,
    COLLECTION_FIGURINES,
    COLLECTION_CS_FIGURINES,
};

enum {
    AWARD_BRONZE,
    AWARD_SILVER,
    AWARD_GOLD,
};

// The sizes GetZoomSize gives
enum {
    ZOOM_TINY = 1,
    ZOOM_SMALL,
    ZOOM_MEDIUM,
    ZOOM_LARGE,
};

struct BrowserManagerData : public ScriptedObjectData {
    /* 0x78 */ int m_collection;  // COLLECTION_...
};

struct BrowserEntry {
    /* 0x00 */ GameObjectHandle m_object;
    /* 0x04 */ bool m_isUnlocked;
};

// The award that unlocks an entry
struct BrowserAward {
    /* 0x00 */ const char* m_game;  // mini game id
    /* 0x04 */ int m_award;         // AWARD_...
};

// Moves along the shelf of entries, zooms on an unlocked one and turns it
class IThinkBrowserManager : public IThink {
public:
    IThinkBrowserManager();
    virtual ~IThinkBrowserManager();
    virtual void Release();
    virtual bool Activate();
    virtual void Update(float a_dt);

    void PerformInit();
    void CreateEntries();
    void DeleteEntries();
    BrowserEntry* CreateEntry(int a_index);
    // How far up and down move the selection among the figurines
    int GetStepUp();
    int GetStepDown();
    void ShowNearbyEntries(const Vector3* a_position);  // hides the far ones
    void FillCardAwards();
    void FillFigurineAwards();
    void Leave();
    int GetZoomSize(int a_index);  // ZOOM_...
    bool UsesSCCamera(int a_index);
    void ComputeTurnBackStep();
    int GetEntryCount() const { return m_entries.m_size; }

    /* 0x28 */ int m_collection;  // COLLECTION_...
    /* 0x2C */ Array<BrowserEntry*> m_entries;
    /* 0x3C */ BrowserAward m_cardAwards[28];
    /* 0x11C */ BrowserAward m_figurineAwards[27];
    /* 0x1F4 */ int m_selected;
    /* 0x1F8 */ int m_firstUnlocked;
    /* 0x1FC */ float m_moveTime;  // how long a move takes
    /* 0x200 */ bool m_isMoving;
    /* 0x204 */ float m_moveTimer;
    /* 0x208 */ bool m_isZoomedIn;
    /* 0x209 */ bool m_canLeave;
    /* 0x20A */ bool m_isZoomingIn;
    /* 0x20B */ bool m_isZoomingOut;
    /* 0x20C */ float unk20C;  // set to 0, never read
    /* 0x210 */ float unk210;  // set to 0, never read
    /* 0x214 */ float unk214;  // set to 0, never read
    /* 0x218 */ float unk218;  // set to 0, never read
    /* 0x21C */ float unk21C;  // set to 0, never read
    /* 0x220 */ float unk220;  // set to 0, never read
    /* 0x224 */ float m_zoomTimer;
    /* 0x228 */ float m_zoomFraction;
    /* 0x22C */ TextWidget* m_header;
    /* 0x230 */ TextWidget* m_numberText;
    /* 0x234 */ GameObject* m_turnedObject;
    /* 0x238 */ bool m_isPadTurning;
    /* 0x23C */ int m_firstNumber;  // the collection's first number less one
    /* 0x240 */ GameObject* m_spotlight;
    /* 0x244 */ bool unk244;  // set to false, never read
    /* 0x248 */ DisplayLayout* m_screen;
    /* 0x24C */ SBHUDisplayModule* m_hud;
    /* 0x250 */ SoundInstance* m_turnSound;
    /* 0x254 */ bool m_isAutoTurning;
    /* 0x258 */ WidgetColor m_unlockedColor;
    /* 0x25C */ WidgetColor m_lockedColor;
    /* 0x260 */ float m_turnAngle;
    /* 0x264 */ float m_turnBackStep;  // per frame while zooming out
    /* 0x268 */ bool m_isInputEnabled;
    /* 0x269 */ bool unk269;  // set to false, never read
};

// Also registers the script functions
IThinkBrowserManager* CreateIThinkBrowserManager(GameObject* a_object, BrowserManagerData* a_data);
// Named after their script functions (real); the gmf prefix is made up
int gmfIThinkBrowserManager_PerformInit(gmThread* a_thread);
int gmfIThinkBrowserManager_PerformOverlayShow(gmThread* a_thread);
int gmfIThinkBrowserManager_EnableInput(gmThread* a_thread);
void BindIThinkBrowserManagerLib(gmMachine* a_machine);

#endif
