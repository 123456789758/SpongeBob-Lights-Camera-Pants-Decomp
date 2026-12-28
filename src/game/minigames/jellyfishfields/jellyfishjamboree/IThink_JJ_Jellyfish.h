#ifndef GAME_ITHINK_JJ_JELLYFISH_H
#define GAME_ITHINK_JJ_JELLYFISH_H

// Jellyfish Jamboree: The jellyfish's think part (IThink_JJ_Jellyfish.cpp), and small helpers that
// the minigame's other units use too.
// The file name is made up (the original's isn't known). The script parts of the gmf names are real,
// and so are the names of the states; the other names are made up.

#include "engine/objects/GameObject.h"
#include "engine/objects/parts/IMove.h"
#include "engine/animation/AnimControllerEntry.h"
#include "engine/objects/parts/IPfx.h"
#include "game/system/SBZone.h"
#include "game/minigames/jellyfishfields/thetidepiper/IThink_Jellyfish.h"
#include "game/objects/IMoveFly.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/JJJellyfish.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/IThink_JJ_Extractor.h"
#include "game/util/MotionUtil.h"
#include "game/util/ObjectUtil.h"
#include "engine/math/Vector3Normalize.h"
#include "engine/scripts/ScriptValues.h"

class gmMachine;
class gmThread;
class IThink_JJ_Manager;
class IThink_JJ_Player;

// The values of IThink_JJ_Jellyfish::m_aiState
// real (script): the names are from a comment in the jellyfish's script
enum JellyfishAIState {
    AIS_WANDERING,
    AIS_CAPTURED,                // in a net
    AIS_LAUNCHED,                // slung out of a net
    AIS_DANCING,                 // dancing round another jellyfish
    AIS_EXTRACTOR_POSITIONING,   // being drawn into an extractor
    AIS_EXTRACTING,              // held in an extractor
    AIS_MILKED,                  // let go by an extractor, leaving
    AIS_ZAPPING,
    AIS_TECHNO_BEATBOX_GATHER,  // the beat box power-up, a leftover
    AIS_LAUNCH_MISSED,           // launched, but the extractor was occupied
    AIS_SPLATTING                // splatting against an extractor
};

// The object a handle is for (NULL if it's been freed)
inline GameObject* JJ_LookUp(const GameObjectHandle& a_handle) {
    GameObjectHandle handle(a_handle);
    GameObject* object = LookUpHandle(handle);
    return object != 0 ? object : 0;
}

// The a_index'th handle in a list: ElementAt with an int index, which the code needs
inline const GameObjectHandle& JJ_GetHandle(const Array<GameObjectHandle>& a_list, int a_index) {
    return a_list.m_data[a_index];
}

// A push on a jellyfish that slows down
struct IThink_JJ_JellyfishPush {
    /* 0x00 */ bool m_isActive;
    /* 0x04 */ Vector3 m_direction;
    /* 0x10 */ float m_speed;
    /* 0x14 */ float m_deceleration;
};

// The jellyfish's think part: it wanders, scurries away, dances, is netted, is slung out of the
// net, is taken up by an extractor and zaps players that come near
class IThink_JJ_Jellyfish : public IThink_Jellyfish {
public:
    IThink_JJ_Jellyfish();
    virtual ~IThink_JJ_Jellyfish();
    virtual void Update(float a_dt);
    virtual bool Activate();
    virtual void Release();
    // 0x80184E2C
    // Unlike the Tide Piper's jellyfish, it doesn't tell the players it touches
    virtual bool TellsPlayersItTouches() { return false; }
    // Reads its properties and restarts its state
    virtual void fn_vt44();
    // Does nothing
    virtual void Deactivate();

    // Whether the computer player may go after it: seen for longer than a_minVisibleTime, drawn
    // and in the clear
    bool IsPursuable(float a_minVisibleTime);
    // Whether it was drawn this frame
    bool IsDrawn();
    // Takes it out of the world when it's done with and isn't drawn any more
    bool RemoveIfUnseen();
    // Lets it out of the extractor; a_target isn't used
    void ReleaseFromExtractor(const Vector3& a_target);
    // Puts it in a_player's net, or lets it out
    void SetNetted(GameObject* a_player, bool a_netted);
    // Changes m_aiState (a_force: even to the state it's in)
    void SetState(int a_state, bool a_force);
    // Reads its values from its script
    void ReadProperties();
    // Whether it's clear of the whirlpools and isn't over high ground (checked once a second)
    bool IsInClear();
    void StepMilked(float a_dt);
    // Calls the script's OnZapPlayer once it has zapped long enough
    void StepZapping(float a_dt);
    // Starts splatting if it flies into a player's extractor
    void CheckSplat();
    // How much longer it zaps for
    float GetZapTimeLeft();
    void StepLaunched(float a_dt);
    // Slows a launched jellyfish until it wanders again
    void StepLaunchSpeed(float a_dt);
    // Draws it into the net, then hides it
    void StepCaptured(float a_dt);
    void StepExtractorPositioning(float a_dt);
    // Heads for the grab position of the extractor a_target; true when there's nothing to head for
    bool SteerToExtractor(const GameObjectHandle& a_target);
    // Puts its mover's speeds back
    void RestoreSpeeds();
    // Fixes a_dir so that a launch by a_player from a_pos goes over the extractor (false: it can't)
    bool AimFromNet(GameObject* a_player, const Vector3* a_pos, Vector3* a_dir);
    // Keeps its swimming in time with the beat box
    void StepBeatBoxGather(float a_dt);
    void StepWandering(float a_dt);
    // Squashes it flat for a moment
    void StepSplatting(float a_dt);
    // Flies on until it hits an extractor or slows down
    void StepLaunchMissed(float a_dt);
    // Circles for two seconds
    void StepDancing(float a_dt);
    void StepPush(float a_dt);
    // Pushes it towards a_dir at a_speed, slowing by a_deceleration
    void Push(const Vector3* a_dir, float a_speed, float a_deceleration);
    void StopScurrying();
    bool CanBeNetted();
    float GetDancingRadiusSq();
    float GetRadius();
    // Starts it dancing with a_partner
    void StartDancing(GameObject* a_partner);
    bool CanDance();
    // Puts it at a_pos facing a_dir
    void PlaceAt(const Vector3& a_pos, Vector3 a_dir);
    float GetWanderingHeight();
    float GetLaunchedHeight();
    // Slings it out of a_launcher's net, at an extractor (a_target) or straight on
    void Launch(float a_speed, GameObject* a_launcher, const Vector3& a_pos, Vector3 a_dir,
                GameObject* a_target);
    bool IsLaunched();
    void SetExtractor(GameObject* a_extractor);
    bool IsPositioningAt(GameObject* a_extractor);
    bool IsLaunchedAt(GameObject* a_extractor);
    // The extractor starts drawing it in
    void EnterExtractorPositioning(GameObject* a_extractor);
    // Reaches the extractor, which takes it unless it's occupied
    void ReachExtractor();
    GameObject* GetJellyfishObject();
    // The manager's object
    GameObject* GetManagerObject();
    bool IsAimedAtExtractor();
    // Asks the script function a_function whether to zap (1) or scurry from (2) a_object
    void AskNearResponse(GameObject* a_object, const char* a_function);
    void CallOnPlayerNear(float a_distanceSq, GameObject* a_player);
    void CallOnNetNear(float a_distanceSq, GameObject* a_player);
    // Starts it scurrying from a_object
    void StartScurrying(GameObject* a_object);
    // Speeds its swimming and its mover up
    void SpeedUp(float a_multiplier);
    // Lets the whirlpool a_whirlpool catch it or go on having it (see OccupantTracker::Track)
    bool TrackWhirlpool(GameObject* a_whirlpool, bool a_isInside, float a_dt);
    bool IsZapping(GameObject* a_player);
    // Where it'll be in a_dt seconds
    Vector3 PredictPosition(float a_dt);

    IMoveFly* GetMover() const {
        return static_cast<IMoveFly*>(IComponent::m_owner->m_move);
    }
    JJJellyfish* GetJellyfish() {
        return static_cast<JJJellyfish*>(GetJellyfishObject());
    }

    /* 0x54 */ int m_aiState;  // JellyfishAIState
    /* 0x58 */ bool m_scriptedState;  // a script holds it still
    /* 0x5C */ float m_stateTime;  // time in m_aiState
    /* 0x60 */ unsigned int m_stateFrames;  // frames in m_aiState
    /* 0x64 */ float m_danceTime;  // since it started or could start a dance
    /* 0x68 */ GameObjectHandle m_dancePartner;
    /* 0x6C */ float m_danceOrientationStart;  // the way it faced when the dance started
    /* 0x70 */ bool m_danceOrientationStartSet;
    /* 0x74 */ Vector3 m_milkedTarget;  // where it leaves to after the extractor
    /* 0x80 */ bool unk80;  // never used
    /* 0x81 */ bool m_isScurrying;
    /* 0x84 */ GameObjectHandle m_scurryFrom;
    /* 0x88 */ OccupantTracker m_whirlpool;
    /* 0xA8 */ GameObjectHandle m_zapTarget;
    /* 0xAC */ GameObjectHandle m_extractor;
    /* 0xB0 */ GameObjectHandle m_launchTarget;  // the extractor it's slung at
    /* 0xB4 */ GameObjectHandle m_launcher;
    /* 0xB8 */ GameObjectHandle m_netter;  // the player whose net it's in
    /* 0xBC */ float m_netDistance;  // from the net while it's drawn in
    /* 0xC0 */ float m_age;
    /* 0xC4 */ float m_visibleTime;  // how long it's been drawn, in all
    /* 0xC8 */ float m_clearCheckTime;  // since m_isInClear was last checked
    /* 0xCC */ bool m_isInClear;
    /* 0xCD */ bool m_mustReaim;  // a whirlpool let go of it while it was launched
    /* 0xD0 */ Vector3 m_lastPosition;
    /* 0xDC */ bool m_hasLastPosition;
    /* 0xE0 */ Vector3 m_lastMove;  // how far it moved last frame
    /* 0xEC */ IThink_JJ_JellyfishPush m_push;
    /* 0x104 */ float m_extractorDistance;  // from the extractor's hand while it's drawn in
    /* 0x108 */ float m_closestHeightError;  // the closest it has come to the wandering height
    // Values from its script
    /* 0x10C */ float m_netResponseRange;  // squared
    /* 0x110 */ float m_playerResponseRange;  // squared
    /* 0x114 */ float m_scurryDistance;
    /* 0x118 */ float m_tractorBeamSpeed;
    /* 0x11C */ float m_milkedSpeedModifier;
    /* 0x120 */ float m_dancingTurnSpeed;
    /* 0x124 */ float m_technoBeatBoxSpeedModifier;
    /* 0x128 */ float m_minTimeToZap;
    /* 0x12C */ float m_autoTargetLaunchDeceleration;
    /* 0x130 */ float m_launchDeceleration;
    /* 0x134 */ float m_breakOutSpeed;
    /* 0x138 */ float m_minTimeBetweenDance;
    /* 0x13C */ float m_dancingRadius;
    /* 0x140 */ float m_wanderingHeight;
    /* 0x144 */ float m_launchedHeight;
    /* 0x148 */ float m_scurrySpeedModifier;
    /* 0x14C */ float m_playerZapDistanceLimit;
    /* 0x150 */ float m_playableAreaMinX;
    /* 0x154 */ float m_playableAreaMaxX;
    /* 0x158 */ float m_playableAreaMinZ;
    /* 0x15C */ float m_playableAreaMaxZ;
    // The mover's speeds as they were when it was switched on
    /* 0x160 */ float m_baseTurnSpeed;
    /* 0x164 */ float m_baseTopSpeed;
    /* 0x168 */ float m_baseThrustAccel;
    /* 0x16C */ float m_baseThrustDecel;
    /* 0x170 */ float m_animSpeed;  // the swim animation's speed
    /* 0x174 */ float m_spinSpeed;  // in a whirlpool, degrees a second
    /* 0x178 */ GameObjectHandle m_manager;
};

// 0x80185048
// a_to - a_from, wrapped into (-a_period/2, a_period/2]
template <class T>
T JJ_WrapDifference(T a_from, T a_to, T a_period) {
    T difference = a_to - a_from;
    if (difference > a_period / 2.0f) {
        return difference - a_period;
    }
    if (difference < -a_period / 2.0f) {
        return difference + a_period;
    }
    return difference;
}

// 0x80184E34
// Where a_object will be in a_dt seconds at its mover's speed
template <class T>
Vector3 JJ_PredictPosition(GameObject* a_object, T* a_mover, float a_dt) {
    Vector3 position(0.0f, 0.0f, 0.0f);
    if (a_object != 0) {
        position = reinterpret_cast<const Vector3&>(a_object->GetMatrix().pos);
        if (a_mover != 0) {
            float speed = a_mover->GetSpeed();
            Vector3 facing = FacingOf(a_object);
            Normalize(facing);
            position += facing * speed * a_dt;
        }
    }
    return position;
}

IThink_JJ_Jellyfish* CreateIThink_JJ_Jellyfish(GameObject* a_object, JellyfishData* a_data);
void BindJJJellyfishLib(gmMachine* a_machine);
// Named after their script functions (real); the gmf prefix is made up
int gmfJJ_JellyfishSetScriptedState(gmThread* a_thread);
int gmfJJ_EnterWanderingState(gmThread* a_thread);

#endif
