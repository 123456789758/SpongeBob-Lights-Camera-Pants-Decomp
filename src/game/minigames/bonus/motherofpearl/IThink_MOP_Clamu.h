#ifndef GAME_ITHINK_MOP_CLAMU_H
#define GAME_ITHINK_MOP_CLAMU_H

#include "engine/objects/GameObject.h"
#include "engine/objects/ScriptedObject.h"
#include "engine/world/World.h"
#include "game/objects/IThink_AnimControl.h"
#include "game/ui/widgets/Widget.h"

// Mother of Pearl: The Clamu's think part (IThink_MOP_Clamu.cpp), which runs the pearls in the
// arena, with a pearl and its script functions.
// The file name is made up (the original's isn't known). The gmf functions are named after their
// script functions (real); the other names are made up. Unknown things keep their address names.

class MOPClamu;
class gmMachine;
class gmThread;

// What the Clamu's think part is made from (only what's read is named)
struct MOP_ClamuData : public ScriptedObjectData {
    /* 0x78 */ const char* m_animSetName;
    /* 0x7C */ float m_arenaRadius;
    /* 0x80 */ float m_trenchFall;  // added to a pearl's height velocity each frame over a trench
    /* 0x84 */ float m_trenchMax;
    /* 0x88 */ float m_trenchMin;
    /* 0x8C */ float m_barrierWidth;
    /* 0x90 */ float m_releaseTime;  // seconds from one pearl to the next
    /* 0x94 */ float m_pearlSpeed;
    /* 0x98 */ int m_maxPearls;
    /* 0x9C */ int m_maxMultiPearls;
    /* 0xA0 */ int unkA0;  // loaded from the level, never read
    /* 0xA4 */ float m_groundHeight;
    /* 0xA8 */ float m_minPearlSpeed;
    /* 0xAC */ float m_maxPearlSpeed;
    /* 0xB0 */ float m_spawnDistance;  // how far from the Clamu's middle a pearl appears
    /* 0xB4 */ float m_minSmackSpeed;
    /* 0xB8 */ float m_maxSmackSpeed;
    /* 0xBC */ float m_radius;
    // What a pearl's speed is multiplied by when it bounces
    /* 0xC0 */ float m_clamuBounce;
    /* 0xC4 */ float m_barrierBounce;
    /* 0xC8 */ float m_playerBounce;
    /* 0xCC */ float m_smackAim;
    /* 0xD0 */ float m_centrePull;
    /* 0xD4 */ float m_smackStrength;
    /* 0xD8 */ float m_trenchInnerRadius;
    /* 0xDC */ float m_smackReach;
    /* 0xE0 */ float m_pearlSize;
    /* 0xE4 */ int m_drawSpheres;  // debug spheres (the function that draws them is empty)
    /* 0xE8 */ const char* m_pearlTemplate;
    /* 0xEC */ const char* m_multiPearlTemplate;
};

struct MOP_Pearl {
    MOP_Pearl() {
        m_velocity = Vector3(0.0f, 0.0f, 0.0f);
        m_position = Vector3(0.0f, 0.0f, 0.0f);
        m_object = 0;
        m_speed = 1.0f;
        m_isFinished = false;
        m_hasBounced = false;
        m_bounceTime = 0.0f;
        m_owner = 0;
        m_isScored = false;
        unk30 = Vector3(0.0f, 0.0f, 0.0f);
        m_hasTurned = false;
        m_hasBouncedOffPlayer = false;
        m_isSmacked = false;
        m_hasHitBarrier = false;
        m_barrierTime = 0.0f;
        m_isSmackReported = false;
        m_smackReportTime = 0.0f;
        unk4C = 0.0f;
        unk50 = 0.0f;
    }

    /* 0x00 */ Vector3 m_velocity;
    /* 0x0C */ Vector3 m_position;
    /* 0x18 */ GameObjectHandle m_object;
    /* 0x1C */ float m_speed;
    /* 0x20 */ bool m_isFinished;  // to be removed
    // After a bounce it can't bounce again for 1 / m_speed seconds
    /* 0x21 */ bool m_hasBounced;
    /* 0x24 */ float m_bounceTime;
    /* 0x28 */ GameObjectHandle m_owner;  // the Clamu, or the player who last reflected it
    /* 0x2C */ bool m_isScored;           // OnPearlInTrench has been called
    /* 0x30 */ Vector3 unk30;             // set to 0, never read
    /* 0x3C */ bool m_hasTurned;  // deflected this frame
    /* 0x3D */ bool m_hasBouncedOffPlayer;  // cleared when a player hits it; never read
    /* 0x3E */ bool m_isSmacked;
    // No barrier check for a while after hitting it
    /* 0x3F */ bool m_hasHitBarrier;
    /* 0x40 */ float m_barrierTime;
    // No second OnSuccessfulSmack for a while
    /* 0x44 */ bool m_isSmackReported;
    /* 0x48 */ float m_smackReportTime;
    /* 0x4C */ float unk4C;               // set to 0, never read
    /* 0x50 */ float unk50;    // set to 0, never read
};

struct MOP_Reach;

// Whether a point is in a player's trench, and the player who starts nearest it
struct MOP_TrenchInfo {
    /* 0x00 */ bool m_isInTrench;
    /* 0x04 */ GameObjectHandle m_owner;
};

class IThink_MOP_Clamu : public IThink_AnimControl {
public:
    // STATE_SCRIPTED: the scripts have taken it over, and it stays still
    enum { STATE_PLAYING, STATE_SCRIPTED };
    enum { ANIM_IDLE, ANIM_JUMP, ANIM_SPIT };
    enum { ANGLE_COUNT = 100 };

    IThink_MOP_Clamu();
    virtual ~IThink_MOP_Clamu();
    virtual void Update(float a_dt);
    virtual bool Activate();
    virtual void Release();

    void SetScriptedState(int a_state);
    // The animation controller's callbacks (the events one does nothing)
    static void SetUpAnimations(void* a_part);
    static void OnAnimationEvent(void* a_part, AnimControllerEntry* a_anim, const char* a_event);
    // Turns to the next angle and spits a pearl
    void UpdatePlaying(float a_dt);
    void FirePearl(bool a_isMulti);
    void UpdatePearls(float a_dt);
    void DeleteAllPearls();
    void UpdatePearl(float a_dt, MOP_Pearl* a_pearl, GameObject* a_object);
    void CollidePearls(MOP_Pearl* a_pearl);
    void BounceOffClamu(MOP_Pearl* a_pearl, GameObject* a_object);
    void BounceOffPlayer(MOP_Pearl* a_pearl, GameObject* a_object, MOP_Reach a_reach);
    void BounceOffBarrier(MOP_Pearl* a_pearl, GameObject* a_object);
    MOP_Reach FindPlayerAt(const Vector3* a_position);
    MOP_TrenchInfo FindTrench(const Vector3* a_position);
    void UpdateScripted();
    // Call the object's script functions
    void CallScript(const String& a_name);
    void CallScriptWithObject(const String& a_name, GameObject* a_object);
    void CallScriptWithObjects(const String& a_name, GameObject* a_first, GameObject* a_second);
    // 0x80248734
    // A copy of the list
    Array<MOP_Pearl*> GetPearls() {
        return m_pearls;
    }

    // As in MOP_ClamuData
    /* 0x1A0 */ float m_arenaRadius;
    /* 0x1A4 */ float m_trenchInnerRadius;
    /* 0x1A8 */ float m_trenchFall;
    /* 0x1AC */ float m_initialReleaseTime;  // as loaded; never read
    /* 0x1B0 */ float m_initialPearlSpeed;   // as loaded
    /* 0x1B4 */ int m_maxPearls;
    /* 0x1B8 */ int m_maxMultiPearls;
    /* 0x1BC */ float m_initialMultiReleaseTime;  // as loaded; never read
    /* 0x1C0 */ float m_groundHeight;
    /* 0x1C4 */ float m_radius;  // grows back to m_fullRadius after a jump
    /* 0x1C8 */ float m_clamuBounce;
    /* 0x1CC */ float m_barrierBounce;
    /* 0x1D0 */ float m_playerBounce;
    /* 0x1D4 */ float m_smackAim;
    /* 0x1D8 */ float m_inversePearlSpeed;  // 1 / m_initialPearlSpeed; never read
    /* 0x1DC */ float m_trenchMax;
    /* 0x1E0 */ float m_trenchMin;
    /* 0x1E4 */ float m_centrePull;
    /* 0x1E8 */ float m_smackStrength;
    /* 0x1EC */ float m_minPearlSpeed;
    /* 0x1F0 */ float m_maxPearlSpeed;
    /* 0x1F4 */ float m_spawnDistance;
    /* 0x1F8 */ float m_smackReach;
    /* 0x1FC */ float m_minSmackSpeed;
    /* 0x200 */ float m_maxSmackSpeed;
    /* 0x204 */ float m_minBarrierSpeed;
    /* 0x208 */ const char* m_pearlTemplate;
    /* 0x20C */ const char* m_multiPearlTemplate;
    /* 0x210 */ float m_pearlSize;
    /* 0x214 */ float m_barrierWidth;
    /* 0x218 */ Array<MOP_Pearl*> m_pearls;
    /* 0x228 */ Vector2 unk228[4];     // set to four points, never read
    /* 0x248 */ Vector3 m_position;    // where it sits, or is jumping to
    /* 0x254 */ float m_releaseTime;  // the current time between pearls
    /* 0x258 */ bool m_isTurning;
    /* 0x25C */ float m_turnTime;
    /* 0x260 */ float m_normalPearlReleaseFrequency;  // seconds between pearls
    /* 0x264 */ float m_startAngle;
    /* 0x268 */ float m_targetAngle;
    /* 0x26C */ float m_pearlSpeed;
    /* 0x270 */ bool m_isFirstPearlPending;
    /* 0x271 */ bool m_canFire;  // set the first time the scripts take it over
    /* 0x274 */ int m_multiPearlCount;
    /* 0x278 */ int m_multiPearlIndex;
    /* 0x27C */ bool m_isMultiShot;
    /* 0x280 */ float m_multiPearlReleaseFrequency;  // the same during a multi-shot
    /* 0x284 */ bool m_isJumping;
    /* 0x288 */ float m_jumpTime;
    /* 0x28C */ float m_jumpDuration;
    /* 0x290 */ bool m_arePearlsStopped;
    /* 0x291 */ bool m_isGrowing;
    /* 0x294 */ float m_fullRadius;
    /* 0x298 */ int m_drawSpheres;
    /* 0x29C */ Vector3 m_scale;
    /* 0x2A8 */ Array<float> m_turnAngles;  // all round the circle, shuffled
    /* 0x2B8 */ float m_angleTimer;
    /* 0x2BC */ float m_angleInterval;  // how often it moves on to another angle
    /* 0x2C0 */ int m_angleIndex;
    /* 0x2C4 */ int m_state;
};

IThink_MOP_Clamu* CreateIThink_MOP_Clamu(MOPClamu* a_object, MOP_ClamuData* a_data);

// Named after their script functions (real); the gmf prefix is made up
int gmfMOP_Clamu_SetScriptedState(gmThread* a_thread);
int gmfMOP_Clamu_FireMultiPearl(gmThread* a_thread);
int gmfMOP_Clamu_SetNormalPearlReleaseFrequency(gmThread* a_thread);
int gmfMOP_Clamu_SetMultiPearlReleaseFrequency(gmThread* a_thread);
int gmfMOP_Clamu_SetPearlSpeed(gmThread* a_thread);
int gmfMOP_Clamu_JumpClamuToPosition(gmThread* a_thread);
int gmfMOP_Clamu_StopPearls(gmThread* a_thread);
int gmfMOP_Clamu_StartPearls(gmThread* a_thread);
int gmfMOP_Clamu_GetGroundHeight(gmThread* a_thread);
int gmfMOP_Clamu_SetMaxPearls(gmThread* a_thread);
int gmfMOP_Clamu_DeleteAllPearls(gmThread* a_thread);
void BindMOPClamuLib(gmMachine* a_machine);

#endif
