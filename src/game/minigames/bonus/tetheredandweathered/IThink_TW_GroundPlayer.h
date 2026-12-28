#ifndef GAME_ITHINK_TW_GROUNDPLAYER_H
#define GAME_ITHINK_TW_GROUNDPLAYER_H

#include "engine/objects/GameObject.h"
#include "engine/animation/AnimControllerEntry.h"
#include "engine/objects/parts/Module.h"
#include "engine/world/World.h"
#include "engine/objects/parts/IMoveBiPed.h"
#include "game/players/IThinkPlayer.h"
#include "engine/macros.h"

// Tethered & Weathered: The runner's think part (IThink_TW_GroundPlayer.cpp): runs with its
// partner's kite on the rope, steered by a pad or by itself, jumps and launches the kite.
// The file name is made up (the original's isn't known). The names are made up; unknown things keep
// their address names.

class gmThread;
class gmMachine;
class TWGroundPlayer;
class Gamepad;
class IThink_TW_KitePlayer;

// The game actions the runner reads
enum {
    TW_ACTION_LAUNCH = 0x39,   // A: the kite
    TW_ACTION_JUMP = 0x3A,     // B
    TW_ACTION_JUMP_ALT = 0x3B  // X
};

class IThink_TW_GroundPlayer : public IThinkPlayer {
public:
    enum {
        ANIM_IDLE,
        ANIM_RUN,
        ANIM_JUMP,
        ANIM_FALL,
        ANIM_PICK_UP_KITE,
        ANIM_HOLD_KITE_IDLE,
        ANIM_HOLD_KITE_RUN,
        ANIM_LAUNCH,
        ANIM_COUNT
    };
    // m_state
    enum {
        STATE_RUN,
        STATE_TUMBLE,  // never entered: only tumbleweeds cause it, and there are none
        STATE_FETCH_KITE,  // turning and running to the kite
        STATE_PICK_UP,
        STATE_HOLD_KITE,
        STATE_SCRIPTED
    };

    IThink_TW_GroundPlayer();
    virtual ~IThink_TW_GroundPlayer();
    virtual void Update(float a_dt);
    virtual void Release();
    // 0x800F8B80
    virtual AnimControllerEntry* GetAnimations(int* a_count) {
        *a_count = ARRAY_SIZE(m_anims);
        return m_anims;
    }
    virtual void NameAnimations();  // names the animations

    TWGroundPlayer* GetGroundPlayer();
    void UpdateControl(float a_dt);
    void UpdateAI(bool* a_jump, bool* a_launch, float a_dt);  // chooses for a runner with no pad
    void UpdateRunAnims(IMoveBiPed* a_mover, IAnimate* a_anim);
    void AvoidOtherRunner();
    void UpdateScripted(float a_dt);
    void StartTumble();
    bool HasKite();  // picking it up or holding it
    // Goes to fetch the kite; true once the pick up has got hold of it
    bool PickUpKite();

    /* 0x39C */ AnimControllerEntry m_anims[ANIM_COUNT];
    /* 0x51C */ float m_startX;
    /* 0x520 */ float m_startY;
    /* 0x524 */ float m_startZ;
    /* 0x528 */ int m_carryBone;  // the bone the kite is carried on (0 until found)
    /* 0x52C */ bool m_running;   // the script was told "OnRunStart"
    /* 0x52D */ bool m_hasControl;
    /* 0x530 */ int m_state;
    /* 0x534 */ unsigned int m_savedScriptFlags;  // the mover's MOVE_OPT_ flags
    /* 0x538 */ int m_speedBoosts;
    /* 0x53C */ float m_aiRandomDirection;
    /* 0x540 */ float m_aiSteer;  // -1 to 1
    // From the data
    /* 0x544 */ float m_speedBoostFactor;
    /* 0x548 */ float m_pickUpPhase;  // how far into PickUpKite it has the kite
    /* 0x54C */ float m_launchPhase;  // how far into Launch the kite is let go
    /* 0x550 */ int m_changingOver;
    /* 0x554 */ float m_aiTimer;      // since it last chose
    /* 0x558 */ bool m_aiFetchingKite;
    // From the data; the AI only goes for clams between the two x values
    /* 0x55C */ float m_aiLowKiteHeight;
    /* 0x560 */ float unk560;  // loaded from the level, never read
    /* 0x564 */ float unk564;  // loaded from the level, never read
    /* 0x568 */ float m_aiJumpClamMinHeight;
    /* 0x56C */ float m_aiJumpClamMaxHeight;
    /* 0x570 */ float m_aiJumpTumbleweedDistance;
    /* 0x574 */ float m_aiClamMinX;
    /* 0x578 */ float m_aiClamMaxX;
};

IThink_TW_GroundPlayer* CreateIThink_TW_GroundPlayer(GameObject* a_object, ObjectData* a_data);

void BindTWGroundPlayerLib(gmMachine* a_machine);

#endif
