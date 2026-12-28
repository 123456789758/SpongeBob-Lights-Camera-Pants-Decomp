#ifndef GAME_ITHINKHLCLINE_H
#define GAME_ITHINKHLCLINE_H

#include "engine/objects/GameObject.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/util/Clock.h"
#include "game/minigames/bonus/tetheredandweathered/FSM.h"
#include "game/minigames/bonus/hooklineandcheddar/HLCLine.h"
#include "game/minigames/bonus/hooklineandcheddar/HLCUtil.h"

// Hook, Line & Cheddar: The fishing line's think part (IThinkHLCLine.cpp), a state machine that
// carries a player up and down on the line, with the scripts' functions for a line.
// The file name is made up (the original's isn't known). IThinkHLCLine (its state table's name) is
// real, and the gmf functions are named after their script functions; the other names are made up.

class HLCManager;
class gmMachine;
class gmThread;
class SoundInstance;
class IThink_HLC_Manager;
class IThinkHLCPlayer;

class IThinkHLCLine : public IThink, public FSM {  // real (string)
public:
    IThinkHLCLine();
    virtual ~IThinkHLCLine();
    virtual void Release();
    virtual bool Activate();
    virtual void Deactivate();
    virtual void Update(float dt);

    HLCLine* GetLineObject() { return static_cast<HLCLine*>(IComponent::m_owner); }
    FSM& GetFSM() { return *this; }
    // Switches state at once
    void ChangeState(const String& a_name) {
        GetFSM().SetState(a_name, true, 0.0f);
    }

    // Draws the line with its effect (the render part's callback)
    static void DrawLine(IRender* a_render);

    // Calls a function of the object's script with up to two objects, or an object and a number
    void CallScript(const String& a_name, GameObject* a_first, GameObject* a_second);
    void CallScriptWithInt(const String& a_name, GameObject* a_object, int a_value);
    HLCManager* GetManagerObject();
    IThink_HLC_Manager* GetManager();
    // The player on it (a_current) or the one before, and that player's think part
    GameObject* GetPlayerObject(bool a_current);
    IThinkHLCPlayer* GetPlayer(bool a_current);
    // Whether it's been off the screen long enough to be freed (call once a step)
    bool CheckOffScreen();
    bool HasPlayer();
    // Whether a player can get on it
    bool CanAttach();
    void AttachPlayer(GameObject* a_player, bool a_attached, bool a_respawn);
    void DetachPlayer(bool a_fade);
    float GetTimeSinceDetach();
    // The players this line has hooked
    void AddHookedPlayer(GameObject* a_player);
    void RemoveHookedPlayer(GameObject* a_player);
    int GetHookedPlayerCount();
    bool IsHooking();  // released with enough charge to hook others
    bool IsLoading();  // loading or loaded
    bool CanLoad();
    void StartLoading();
    // Releases the loaded player
    void ReleaseCharged(float a_chargeTime);
    float GetHeightAboveBottom();
    void SetPositionXY(const Vector3& a_position);
    Vector3 GetPosition();
    Vector3 GetHangPosition();  // where the player hangs
    // How far from the camera it is (a_fromCamera), or its z in the world
    float GetDepth(bool a_fromCamera);
    bool HasCheese();  // a cheese line nobody has been on
    bool IsComingToSafety();
    // Fades in at a position as a safety line, to wait there for a_duration
    void StartSafety(float a_duration, const Vector3& a_position);
    // The players already warned that it's near
    bool HasWarned(const GameObjectHandle& a_handle);
    void AddWarned(const GameObjectHandle& a_handle);
    Vector3 GetTopPosition();  // above the screen, where the line comes down from
    // Where the player's stick moves it this step (a_noY: sideways only)
    Vector3 Steer(float dt, bool a_noY);
    void UpdateSounds();

    // The states
    void EnterPlayerAttaching();
    void StepPlayerAttaching(float dt);
    void EnterPlayerAttached();
    void StepPlayerAttached(float dt);
    void EnterPlayerLoadingMoveUp();
    void StepPlayerLoadingMoveUp(float dt);
    void EnterPlayerLoadingMoveDownWait();
    void StepPlayerLoadingMoveDownWait(float dt);
    void EnterPlayerLoadingMoveDown();
    void StepPlayerLoadingMoveDown(float dt);
    void EnterPlayerLoaded();
    void StepPlayerLoaded(float dt);
    void EnterPlayerLoadedRelease();
    void StepPlayerLoadedRelease(float dt);
    void EnterPlayerDetachedMoveUp();
    void StepPlayerDetachedMoveUp(float dt);
    void EnterPlayerRespawn();
    void StepPlayerRespawn(float dt);
    void EnterFadeOut();
    void StepFadeOut(float dt);
    void EnterSafetyFadeIn();
    void StepSafetyFadeIn(float dt);
    void EnterSafetyPosition();
    void StepSafetyPosition(float dt);
    void EnterSafetyPause();
    void StepSafetyPause(float dt);
    void EnterSafetyLeave();
    void StepSafetyLeave(float dt);
    void EnterCheeseEntryEffect();
    void StepCheeseEntryEffect(float dt);
    void EnterCheeseIdle();
    void StepCheeseIdle(float dt);
    void EnterGoldFadeIn();
    void StepGoldFadeIn(float dt);
    void EnterGoldMoveUp();
    void StepGoldMoveUp(float dt);

    /* 0x44 */ GameObjectHandle m_manager;
    /* 0x48 */ int m_offScreenSteps;
    /* 0x4C */ float m_depth;  // from the camera
    /* 0x50 */ float m_z;
    /* 0x54 */ Vector3 m_hangOffset;  // where the player hangs, from the line
    /* 0x60 */ Vector3 m_secondGizmoOffset;  // never read
    /* 0x6C */ GameObjectHandle m_player;
    /* 0x70 */ GameObjectHandle m_lastPlayer;
    /* 0x74 */ float m_timeSinceDetach;
    /* 0x78 */ Array<GameObjectHandle> m_hookedPlayers;
    /* 0x88 */ float m_steerSpeed;  // the top speed of the stick's direction
    /* 0x8C */ Vector3 m_velocity;
    /* 0x98 */ Vector3 m_lastVelocity;
    /* 0xA4 */ float m_swayTime;
    /* 0xA8 */ bool m_isGentleLanding;
    /* 0xAC */ float m_dropScale;  // smaller the lower on the screen the player lands
    /* 0xB0 */ float m_swingBackY;
    /* 0xB4 */ Vector3 m_startPosition;  // of attaching or loading
    /* 0xC0 */ bool m_isSwingingBack;
    /* 0xC4 */ float m_charge;             // 0 to 1
    /* 0xC8 */ unsigned char m_isHooking;
    /* 0xCC */ float m_fadeTime;
    /* 0xD0 */ float m_pauseTime;  // how long a safety line has waited,
    /* 0xD4 */ float m_pauseDuration;  // and how long it's to wait
    /* 0xD8 */ SoundInstance* m_reelSound;
    /* 0xDC */ SoundInstance* m_chargeSound;
    /* 0xE0 */ bool m_isPaused;
    /* 0xE4 */ Array<GameObjectHandle> m_warnedPlayers;
    /* 0xF4 */ bool m_isCheeseTaken;
};

// Makes a line's think part
IThink* CreateIThinkHLCLine(GameObject* a_object, ObjectData* a_data);

// Named after their script functions (real); the gmf prefix is made up
int gmfHLC_Line_SetPositionXY(gmThread* a_thread);
int gmfHLC_Line_SetGizmoOffset(gmThread* a_thread);
int gmfHLC_Line_BeginCheeseBehaviour(gmThread* a_thread);
int gmfHLC_Line_Pause(gmThread* a_thread);
void BindHLCLineLib(gmMachine* a_machine);

#endif
