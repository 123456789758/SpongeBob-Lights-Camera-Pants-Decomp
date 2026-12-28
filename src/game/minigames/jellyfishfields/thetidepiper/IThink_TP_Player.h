#ifndef GAME_ITHINK_TP_PLAYER_H
#define GAME_ITHINK_TP_PLAYER_H

#include "engine/EngineTypes.h"
#include "game/players/IThinkPlayer.h"
#include <stdlib.h>
#include "game/system/CallScriptFunction.h"
#include "gmCallScript.h"

// The Tide Piper: The players' think part (IThink_TP_Player.cpp): a piper (the flute) or a netter
// (the net), steered by a pad or by itself.
// The file name is made up (the original's isn't known). The script parts of the gmf names are
// real; the other names are made up.

class gmThread;
class gmMachine;
class IMoveBiPed;
class IAnimate;

// The game actions it reads
enum {
    TP_ACTION_PLAY = 0x1C,  // A: the piper plays the flute
    TP_ACTION_SWING = 0x1F  // A: the netter swings the net
};

// The weights are those a computer player scores its targets by
struct IThink_TP_PlayerData : public IThinkPlayerData {
    /* 0xC4 */ int m_isPiper;
    /* 0xC8 */ float m_fluteCooldownTime;
    /* 0xCC */ float m_fluteAngle;
    /* 0xD0 */ float m_fluteRange;
    /* 0xD4 */ float m_netReach;
    /* 0xD8 */ float m_netRadius;
    /* 0xDC */ float m_catchStart;
    /* 0xE0 */ float m_catchEnd;
    /* 0xE4 */ float m_fluteChance;
    /* 0xE8 */ float unkE8;  // only copied to unk570
    /* 0xEC */ float m_netterSameWeight;
    /* 0xF0 */ float m_netterCaughtWeight;
    /* 0xF4 */ float m_netterPerJellyfishWeight;
    /* 0xF8 */ float m_netterCentreDistWeight;
    /* 0xFC */ float m_netterFacingCentreWeight;
    /* 0x100 */ float m_netterDistWeight;
    /* 0x104 */ float m_netterFacingUsWeight;
    /* 0x108 */ float m_netterBehindWeight;
    /* 0x10C */ float m_jellySameWeight;
    /* 0x110 */ float m_jellyCentreDistWeight;
    /* 0x114 */ float m_jellyFacingCentreWeight;
    /* 0x118 */ float m_jellyDistWeight;
    /* 0x11C */ float m_jellyFacingUsWeight;
    /* 0x120 */ float m_jellyBehindWeight;
    /* 0x124 */ float unk124;  // only copied to unk5AC
    /* 0x128 */ float unk128;  // only copied to unk5B0
    /* 0x12C */ float unk12C;  // only copied to unk5B4
    /* 0x130 */ float unk130;  // only copied to unk5B8
    /* 0x134 */ float m_piperSameWeight;
    /* 0x138 */ float m_piperDistWeight;
    /* 0x13C */ float m_piperFacingUsWeight;
    /* 0x140 */ float m_piperBehindWeight;
    /* 0x144 */ float m_catchSameWeight;
    /* 0x148 */ float m_catchNearWeight;
    /* 0x14C */ float m_catchFacingUsWeight;
    /* 0x150 */ float m_catchBehindWeight;
    /* 0x154 */ float m_depotPerJellyfishWeight;
    /* 0x158 */ float m_depotNearDistance;
    /* 0x15C */ float m_depotNearWeight;
    /* 0x160 */ float m_depotDistWeight;
    /* 0x164 */ float m_keepAwayDistance;
    /* 0x168 */ float m_kingAvoidDistance;
};

class IThink_TP_Player : public IThinkPlayer {
public:
    enum {
        ANIM_FLUTE_IDLE,
        ANIM_FLUTE_WALK,
        ANIM_FLUTE_RUN,
        ANIM_FLUTE_JUMP,  // never played
        ANIM_NET_IDLE,
        ANIM_NET_RUN,
        ANIM_NET_FALL,
        ANIM_NET_ZAP,
        ANIM_NET_SWIPE,
        ANIM_COUNT
    };

    // The difficulty curves (piper_update_period, jf_honkiness and so on in the game's data)
    enum {
        CURVE_UPDATE_PERIOD,  // how often a computer player picks a target
        CURVE_JELLYFISH_HONKINESS,
        CURVE_PLAYER_HONKINESS,
        CURVE_NETTER_STUPIDS,  // the chance to swipe on picking a target
        CURVE_KING_FEAR
    };

    IThink_TP_Player();
    virtual ~IThink_TP_Player();
    virtual void Update(float a_dt);
    virtual void Release();
    // 0x800E978C
    virtual AnimControllerEntry* GetAnimations(int* a_count) {
        *a_count = ANIM_COUNT;
        return m_anims;
    }
    virtual void NameAnimations();

    // Builds a computer piper's urge to play
    void AddHonkiness(float a_dt);
    void UpdatePiper(float a_dt);
    void UpdateNetter(float a_dt);
    // Hit by a flute or the King
    void KnockDown();
    // A netter that swiped a jellyfish not of its color
    void Zap();
    void SteerByPad();
    void BlendMovementAnims(IMoveBiPed* a_mover, IAnimate* a_anim);
    // A computer player's choice of who or what to go to
    void PickPiperTarget(float a_dt);
    void PickNetterTarget(float a_dt);
    void WalkToTarget(IMoveBiPed* a_mover);
    // The middle of the following jellyfish: (0, 0, 0), as none ever follow
    Vector3 GetFollowersCentre();
    void StepScripted(float a_dt);

    /* 0x39C */ GameObjectHandle m_target;
    /* 0x3A0 */ int unk3A0;            // set to 0, never read
    /* 0x3A4 */ GameObject* m_depot;   // the team's cage
    /* 0x3A8 */ GameObject* m_bumped;  // a netter it bumped into and is getting away from
    /* 0x3AC */ Array<int> unk3AC;     // only cleared, never filled
    /* 0x3BC */ AnimControllerEntry m_anims[ANIM_COUNT];
    /* 0x56C */ float m_fluteChance;  // a computer piper's chance to play on picking a target
    /* 0x570 */ float unk570;         // loaded from the level, never read
    // A piper's weights for netters. "Centre" is what GetFollowersCentre gives
    /* 0x574 */ float m_netterSameWeight;  // already its target
    /* 0x578 */ float m_netterCaughtWeight;
    /* 0x57C */ float m_netterPerJellyfishWeight;
    /* 0x580 */ float m_netterCentreDistWeight;
    /* 0x584 */ float m_netterFacingCentreWeight;
    /* 0x588 */ float m_netterDistWeight;
    /* 0x58C */ float m_netterFacingUsWeight;
    /* 0x590 */ float m_netterBehindWeight;
    // and for jellyfish
    /* 0x594 */ float m_jellySameWeight;
    /* 0x598 */ float m_jellyCentreDistWeight;
    /* 0x59C */ float m_jellyFacingCentreWeight;
    /* 0x5A0 */ float m_jellyDistWeight;
    /* 0x5A4 */ float m_jellyFacingUsWeight;
    /* 0x5A8 */ float m_jellyBehindWeight;
    /* 0x5AC */ float unk5AC;  // loaded from the level, never read
    /* 0x5B0 */ float unk5B0;  // loaded from the level, never read
    /* 0x5B4 */ float unk5B4;  // loaded from the level, never read
    /* 0x5B8 */ float unk5B8;  // loaded from the level, never read
    // A netter's weights for a piper
    /* 0x5BC */ float m_piperSameWeight;
    /* 0x5C0 */ float m_piperDistWeight;
    /* 0x5C4 */ float m_piperFacingUsWeight;
    /* 0x5C8 */ float m_piperBehindWeight;
    // for jellyfish
    /* 0x5CC */ float m_catchSameWeight;
    /* 0x5D0 */ float m_catchNearWeight;  // also the least distance that counts
    /* 0x5D4 */ float m_catchFacingUsWeight;
    /* 0x5D8 */ float m_catchBehindWeight;
    // and for the cage
    /* 0x5DC */ float m_depotPerJellyfishWeight;
    /* 0x5E0 */ float m_depotNearDistance;
    /* 0x5E4 */ float m_depotNearWeight;
    /* 0x5E8 */ float m_depotDistWeight;
    /* 0x5EC */ float m_keepAwayDistance;  // from a netter it bumped into
    /* 0x5F0 */ Vector3 m_goal;            // where it's walking to
    /* 0x5FC */ int m_savedScriptFlags;    // MOVE_OPT_, while a script has the mover
    /* 0x600 */ int m_isPiper;
    /* 0x604 */ int unk604;        // never used
    /* 0x608 */ float m_netReach;  // in front of it
    /* 0x60C */ float m_netRadius;
    /* 0x610 */ float m_catchStart;  // the part of the swipe animation that catches
    /* 0x614 */ float m_catchEnd;
    /* 0x618 */ float m_fluteCooldownTime;
    /* 0x61C */ float m_fluteAngle;  // in radians
    /* 0x620 */ float m_fluteRange;
    /* 0x624 */ float m_fluteCooldown;  // time left
    /* 0x628 */ float m_thinkTime;      // since it picked a target
    /* 0x62C */ float m_honkiness;      // a computer piper plays once it passes 1
    /* 0x630 */ float m_swingChance;    // up per jellyfish of its own in reach, down per loose one
    /* 0x634 */ float m_kingAvoidDistance;
    /* 0x638 */ float m_kingCheckTimer;  // until it looks for King Jellyfish again
    /* 0x63C */ Vector3 m_kingPosition;
    /* 0x648 */ int m_jellyfishCaught;  // held in the net
    /* 0x64C */ GameObjectHandle m_targetObject;
    /* 0x650 */ bool m_hasCaught;  // its team's jellyfish, in this swipe
    /* 0x651 */ bool m_isKnockedDown;
    /* 0x652 */ bool m_isZapped;
    /* 0x653 */ bool m_isScripted;
    /* 0x654 */ bool m_hasGoal;
};

IThink_TP_Player* CreateIThink_TP_Player(GameObject* a_object, IThink_TP_PlayerData* a_data);

// Named after their script functions (real); the gmf prefix is made up
int gmfTP_PlayerSetDepot(gmThread* a_thread);
void BindTPLib(gmMachine* a_machine);
// Named after their script functions (real); the gmf prefix is made up
int gmfTP_PlayerGetJellyfish(gmThread* a_thread);
int gmfTP_PlayerModJellyfish(gmThread* a_thread);
int gmfTP_PlayerSetScriptedState(gmThread* a_thread);
int gmfTP_PlayerIsPiper(gmThread* a_thread);
int gmfTP_PlayerGetPiperCooling(gmThread* a_thread);

// 0x800E92A0
// Calls a_object's script function with a_other
inline void TP_CallWithObject(const GameObject* a_object, const char* a_name, GameObject* a_other) {
    if (BeginScriptCall(a_object, a_name)) {
        gmCallScript::AddParamUser(a_other->m_script->GetUserObject());
        gmCallScript::End();
    }
}

// 0x800E9520
inline void TP_CallWithInt(const GameObject* a_object, const char* a_name, int* a_value) {
    if (BeginScriptCall(a_object, a_name)) {
        gmCallScript::AddParamInt(*a_value);
        gmCallScript::End();
    }
}

#endif
