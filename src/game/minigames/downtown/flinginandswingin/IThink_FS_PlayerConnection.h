#ifndef GAME_ITHINK_FS_PLAYERCONNECTION_H
#define GAME_ITHINK_FS_PLAYERCONNECTION_H

#include "game/minigames/downtown/flinginandswingin/IThink_FS_Player.h"
#include "engine/camera/Camera.h"
#include "engine/objects/parts/IRenderPart.h"
#include "engine/world/World.h"

// Flingin' & Swingin': The connection of two players (the model and sounds call it the linkage),
// which they both hang from: it swings between them and runs the pair through its states.
// The file name is made up (the original's isn't known). IThink_FS_PlayerConnection (its state
// table's name), its state names and the script part of the gmf names are real; the other names
// are made up; unknown things keep their address names.

class IThink_FS_PlayerConnection : public IThink, public FSM {  // real (string)
public:
    IThink_FS_PlayerConnection();
    virtual ~IThink_FS_PlayerConnection();
    virtual void Update(float a_dt);
    virtual bool Activate();
    virtual void Release();
    virtual void Deactivate();
    // Also calls the script's On<state>
    virtual void SetState(const String& a_name, bool a_keepIfCurrent, float a_delay);

    FSPlayerConnection* GetConnectionObject() const {
        return static_cast<FSPlayerConnection*>(IComponent::m_owner);
    }
    // a_index is 0 (the first player) or 1
    GameObjectHandle& GetPlayerHandle(int a_index) {
        return a_index == 0 ? m_firstPlayer : m_secondPlayer;
    }
    Camera* GetCamera() const {
        return static_cast<Camera*>(GetObject(m_camera));
    }
    // Forgets the push and the swing it had
    void ResetSwing() {
        m_timeSincePush = 0.0f;
        m_pushAngle = 0.0f;
        m_lastPushAngle = 0.0f;
        m_isHeldAtTop = false;
        m_canHoldAtTop = true;
        m_hasTargetAngle = false;
        m_targetAngle = 0.0f;
        m_swingSpeed = 0.01f;
        m_lastSwingSpeed = 0.0f;
        m_olderSwingSpeed = 0.0f;
        m_turnAngle = 0.0f;
    }
    // False once it has been visible but not drawn for more than 5 calls in a row
    bool IsSeen() {
        IRender* render = GetConnectionObject()->m_render;
        int frame = GetConnectionObject()->m_world->m_drawFrame;
        if (render->m_drawnFrame == frame - 1 || render->m_drawnFrame == frame ||
            !render->m_enabled) {
            m_unseenSteps = 0;
            return true;
        }
        if (m_unseenSteps < 5) {
            m_unseenSteps++;
            return true;
        }
        m_unseenSteps = 0;
        return false;
    }

    // Calls a function of the connection object's script, with up to two objects
    void CallScript(const String& a_name, GameObject* a_first, GameObject* a_second,
                    bool a_isDelayed);
    void SetPlayer(int a_index, GameObject* a_player);
    // Where player a_index is on the connection
    Vector3 GetEndPosition(int a_index);
    int GetPlayerIndex(GameObject* a_player);
    GameObject* GetPlayerObject(int a_index);
    IThink_FS_Player* GetPlayer(int a_index);
    inline IThink_FS_Player* GetPlayerThink(int a_index);
    // Takes a player's stick (x, y) for the next swing step
    void SetStick(const Vector2f& a_stick);
    void OnGrab(GameObject* a_player);
    void OnLetGo(GameObject* a_player);
    // Stops the swing at the angle that points to the hold a_player is going to
    void SwingToTarget(GameObject* a_player);
    bool IsAtTargetAngle();
    // The angle that points from the hold now held to a_hold
    float GetAngleTo(const GameObjectHandle& a_hold);
    // From the pivot to the hanging player
    Vector3 GetDirection();
    // Whether the stick is outside the dead zone
    bool IsStickPushed(const Vector2f& a_stick);
    float GetLength();
    // The corners of the building behind, which the players' shadows fall on
    Vector3 GetBoundsTopLeft();
    Vector3 GetBoundsBottomRight();
    bool IsSlingshotStarted();
    void StartSlingshot(int a_index);
    bool IsHangingStraight();
    // A computer player's wait before it flings the pair; IsFlingWaitOver returns 1 or 0
    void RestartFlingWait();
    float IsFlingWaitOver();
    Vector3 GetPosition();
    // How far below the pivot the connection hangs
    float GetHangDistance();
    // Makes the player that grabbed the pivot, keeping the speed it came in with
    void SwingFromGrab(int a_grabber);
    // Makes the player still holding the pivot; a_leaver can boost the swing
    void SwingFromLetGo(int a_leaver);
    void UpdateSwing(float a_dt);
    void Launch();
    void UpdateFall(float a_dt);
    void UpdateSlingshotSwing(float a_dt);
    void Fall(float a_dt);
    // The braking sound and script calls
    void UpdateBraking(float a_dt);

    // The states' functions
    void EnterFrozen();
    void StepFrozen(float a_dt);
    void EnterRespawnDelay();
    void StepRespawnDelay(float a_dt);
    void EnterRespawn();
    void StepRespawn(float a_dt);
    void EnterWaitingToAnchorAfterRespawn();
    void StepWaitingToAnchorAfterRespawn(float a_dt);
    void EnterAnchorHold();
    void LeaveAnchorHold();
    void StepAnchorHold(float a_dt);
    void EnterAnchorHoldTwoPlayers();
    void StepAnchorHoldTwoPlayers(float a_dt);
    void EnterFreefall();
    void LeaveFreefall();
    void StepFreefall(float a_dt);
    void EnterSlingshotWait();
    void LeaveSlingshotWait();
    void StepSlingshotWait(float a_dt);
    void EnterSlingshot();
    void LeaveSlingshot();
    void StepSlingshot(float a_dt);

    /* 0x44 */ bool m_hasStarted;
    /* 0x48 */ int m_unseenSteps;  // see IsSeen
    /* 0x4C */ bool m_isFirstRespawn;
    /* 0x50 */ int m_respawnPlayer;  // the player that goes back to a hold
    /* 0x54 */ GameObjectHandle m_firstPlayer;
    /* 0x58 */ GameObjectHandle m_secondPlayer;
    /* 0x5C */ GameObjectHandle unk5C;  // never used
    /* 0x60 */ GameObjectHandle unk60;  // never used
    /* 0x64 */ GameObjectHandle m_camera;
    /* 0x68 */ Vector2f m_stick;
    /* 0x70 */ float m_timeSincePush;
    /* 0x74 */ float m_pushAngle;  // the stick's angle, 0 if not pushed
    /* 0x78 */ float m_lastPushAngle;
    // The swing can stop for a moment at its top while the stick stays pushed the same way
    /* 0x7C */ bool m_isHeldAtTop;
    /* 0x7D */ bool m_canHoldAtTop;
    /* 0x80 */ FSPlayerTimer m_topTimer;
    /* 0x8C */ float m_topPushAngle;
    /* 0x90 */ bool m_hasTargetAngle;
    /* 0x94 */ float m_targetAngle;  // where the swing is to stop
    /* 0x98 */ Vector3 m_velocity;   // when no hold is held
    /* 0xA4 */ float m_swingSpeed;   // radians a second
    /* 0xA8 */ float m_lastSwingSpeed;
    /* 0xAC */ float m_olderSwingSpeed;
    /* 0xB0 */ bool m_hasTurned;   // the swing changed direction in this step
    /* 0xB1 */ bool m_hasWrapped;  // it has gone over the top since it last turned
    /* 0xB4 */ float m_angle;      // from straight down
    /* 0xB8 */ float m_lastAngle;
    /* 0xBC */ float m_turnAngle;  // where it last changed direction
    /* 0xC0 */ bool m_isFlipped;   // which way round the two players are
    /* 0xC1 */ bool m_isBraking;
    /* 0xC4 */ float m_brakeTime;
    /* 0xC8 */ bool m_isBrakingReported;  // OnBrakingStart has been called
    /* 0xCC */ Vector3 m_fallStart;
    /* 0xD8 */ float m_timeSinceNewHold;  // never read
    /* 0xDC */ int m_newHoldCount;        // holds taken for the first time, in a row
    /* 0xE0 */ float m_flingWait;         // picked at random
    /* 0xE4 */ float m_flingWaitTime;     // how long it has waited
    /* 0xE8 */ bool unkE8;                // set to false, never read
    // A hold for the next respawn, given by FS_PlayerConnection_Respawn, which nothing calls
    /* 0xE9 */ bool m_hasRespawnHold;
    /* 0xEC */ GameObjectHandle m_respawnHold;
    /* 0xF0 */ FSPlayerTimer unkF0;     // never used
    /* 0xFC */ SoundInstance* m_sound;  // the braking or fling loop
    /* 0x100 */ bool m_isFlingSoundOn;
    // The fling sound's pitch follows the speed up and down
    /* 0x104 */ float m_launchSpeed;  // upwards
    /* 0x108 */ float m_basePitch;
    /* 0x10C */ float m_pitch;
    /* 0x110 */ bool m_isRising;
    /* 0x114 */ Vector3 m_boundsTopLeft;  // see GetBoundsTopLeft
    /* 0x120 */ Vector3 m_boundsBottomRight;
    /* 0x12C */ bool m_isSlingshotStarted;
    /* 0x130 */ int m_slingshotPlayer;  // the one that started it
};

void BindFSPlayerConnectionLib(gmMachine* a_machine);
IThink* CreateIThink_FS_PlayerConnection(GameObject* a_object, ObjectData* a_data);

#endif
