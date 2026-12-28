#ifndef GAME_ITHINK_PROGRESSMAPMANAGER_H
#define GAME_ITHINK_PROGRESSMAPMANAGER_H

// The file name is made up (the original's isn't known).
// The progress map's mode part and data. The names are made up, but for the script part of
// gmfPMM_Start; unknown things keep their address names.

#include "engine/objects/GameObject.h"
#include "engine/files/ResourceSystem.h"
#include "engine/macros.h"

struct PartData;
class gmMachine;
class DisplayLayout;
class TextureWidget;
class Widget;

// A location on the progress map
struct IThink_ProgressMapManagerLocation {
    IThink_ProgressMapManagerLocation();

    /* 0x00 */ const char* m_objectName;
    /* 0x04 */ const char* m_iconTexture;
    /* 0x08 */ GameObjectHandle m_object;
    /* 0x0C */ RwV3d m_position;
    /* 0x18 */ TextureWidget* m_icon;
    /* 0x1C */ TextureWidget* m_roleBackground;
    /* 0x20 */ TextureWidget* m_winner;  // the icon of who won the role
};

struct IThink_ProgressMapManagerNames {
    /* 0x00 */ const char* m_objectName;
    /* 0x04 */ const char* m_iconTexture;
};

struct IThink_ProgressMapManagerTimes {
    /* 0x00 */ float m_moveTime;    // between locations
    /* 0x04 */ float m_appearTime;  // the clapperboard's
    /* 0x08 */ float m_closeDelay;
    /* 0x0C */ float m_scoreDelay;  // between scores
};

struct IThink_ProgressMapManagerData : public ObjectData {
    /* 0x60 */ PartData* m_script;
    /* 0x64 */ const char* m_cameraName;
    /* 0x68 */ IThink_ProgressMapManagerTimes m_times;
    /* 0x78 */ IThink_ProgressMapManagerNames m_locations[9];
    /* 0xC0 */ const char* m_backgroundTexture;  // behind a winner's icon
    /* 0xC4 */ const char* m_winnerTextures[6];  // one per character
    /* 0xDC */ const char* m_clapperTexture;
    /* 0xE0 */ const char* m_clapperUpperTexture;
    // If in range, shown instead of the save's progress and role winners
    /* 0xE4 */ int m_previewProgress;
    /* 0xE8 */ int m_previewWinner;
};

// Flies the camera along the locations to the player's progress, shows that location's clapperboard
// and then the leaders
class IThink_ProgressMapManager : public IThink, public Signal {
public:
    enum {
        STATE_IDLE,
        STATE_FLY,
        STATE_CLAPPER_APPEAR,
        STATE_CLAPPER_CLOSE,
        STATE_FLY_TO_END,
        STATE_SCORES,
        STATE_WINNER,
        STATE_END,
    };
    enum { HERMIT_LOCATION = 8 };  // the last location

    IThink_ProgressMapManager() : IThink(0, UPDATE_IN_SHOWN_ZONE, 0) {
        m_stateTime = 0.0f;
        ClearWidgets();
    }
    virtual ~IThink_ProgressMapManager();
    virtual void Update(float a_dt);
    virtual bool Activate();
    virtual void Release();

    GameObject* GetMapObject() const { return IComponent::m_owner; }

    void ClearWidgets() {
        m_clapper = 0;
        m_clapperUpper = 0;
        m_roleName = 0;
        m_hostName = 0;
        m_roleText = 0;
        m_hostText = 0;
        for (int i = 0; i < ARRAY_SIZE(m_leaders); i++) {
            for (int j = 0; j < ARRAY_SIZE(m_leaders[i]); j++) {
                m_leaders[i][j] = 0;
            }
        }
    }

    void CreateLocationWidgets(int a_location, DisplayLayout* a_screen);
    void CreateScoreboard(DisplayLayout* a_screen);
    void SetState(int a_state);
    void UpdateFlight(float a_dt);
    void UpdateClapperAppear(float a_dt);
    void UpdateClapperClose(float a_dt);
    void UpdateFlyToEnd(float a_dt);
    void UpdateScores(float a_dt);
    void UpdateWinner(float a_dt);
    void UpdateEnd(float a_dt);
    void Finish();
    void ShowLeader(int a_index, bool a_visible);
    void Restart();  // from the first location
    void RebuildWidgets();
    void PlaySound(const char* a_name);

    /* 0x38 */ int m_state;  // STATE_...
    /* 0x3C */ float m_stateTime;
    /* 0x40 */ int m_step;  // within the state
    /* 0x44 */ int m_location;  // the camera's
    /* 0x48 */ int m_target;
    /* 0x4C */ IThink_ProgressMapManagerTimes m_times;
    /* 0x5C */ const char* m_cameraName;
    /* 0x60 */ GameObjectHandle m_camera;
    /* 0x64 */ IThink_ProgressMapManagerLocation m_locations[9];
    /* 0x1A8 */ const char* m_backgroundTexture;
    /* 0x1AC */ const char* m_winnerTextures[6];
    /* 0x1C4 */ const char* m_clapperTexture;
    /* 0x1C8 */ const char* m_clapperUpperTexture;
    /* 0x1CC */ Widget* m_clapper;
    /* 0x1D0 */ Widget* m_clapperUpper;  // the arm that closes
    /* 0x1D4 */ Widget* m_roleName;
    /* 0x1D8 */ Widget* m_hostName;
    /* 0x1DC */ Widget* m_roleText;
    /* 0x1E0 */ Widget* m_hostText;
    /* 0x1E4 */ Widget* m_leaders[4][3];  // each leader's background, icon and score
    /* 0x214 */ int m_previewProgress;
    /* 0x218 */ int m_previewWinner;
};

IThink_ProgressMapManager* CreateIThink_ProgressMapManager(GameObject* a_object,
                                                           IThink_ProgressMapManagerData* a_data);
void BindPMMLib(gmMachine* a_machine);

#endif
