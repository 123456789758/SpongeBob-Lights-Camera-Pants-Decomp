#ifndef GAME_ITHINK_WS_LIFTER_H
#define GAME_ITHINK_WS_LIFTER_H

#include "game/players/IThinkPlayer.h"
#include "engine/animation/AnimControllerEntry.h"
#include "engine/objects/GameObject.h"
#include <stdlib.h>

class gmMachine;
class gmThread;

// Weight & Sea: The lifter's think part (IThink_WS_Lifter.cpp): Larry's and Don's, which take weights
// on the two ends of the bar and lift it when a loadout is on. The WS_Lifter_ script function names
// are real (scripts); the other names and the file name are made up.

// What the lifter's think part is made from
struct IThink_WS_LifterData : public IThinkPlayerData {
    /* 0xC4 */ const char* m_managerName;
    /* 0xC8 */ const char* m_barEndBone1;  // the bones at the two ends of the bar
    /* 0xCC */ const char* m_barEndBone2;
    /* 0xD0 */ const char* m_barCentreBone;
    /* 0xD4 */ float m_zoneRadius;  // round the end of the weights, where a player stands
};

// A loadout: the letters of the weights (A, B, C: small to big) to put on each end
struct WS_LoadOut {
    // 0x801A238C
    WS_LoadOut() {
        m_side1[0] = 0;
        m_side2[0] = 0;
        m_boostWindow = 1.0f;
        m_isLeft = false;
    }

    /* 0x00 */ char m_side1[5];
    /* 0x05 */ char m_side2[5];
    /* 0x0C */ float m_boostWindow;  // 1 - its difficulty
    /* 0x10 */ bool m_isLeft;        // still to be lifted
};

class IThink_WS_Lifter : public IThinkPlayer {
public:
    // What it's doing (m_state)
    enum State {
        STATE_IDLE,
        STATE_WAITING,  // nothing sets this
        STATE_READYING,
        STATE_LIFTING,
        STATE_FAILING
    };
    enum Animation {
        ANIM_IDLE,
        ANIM_TO_READY,
        ANIM_READY,
        ANIM_PERFECT_LIFT,
        ANIM_WOBBLY_LIFT_L,
        ANIM_WOBBLY_LIFT_R,
        ANIM_HIGH_FAIL_L,
        ANIM_HIGH_FAIL_R,
        ANIM_MEDIUM_FAIL,
        ANIM_MEDIUM_FAIL_L,
        ANIM_MEDIUM_FAIL_R,
        ANIM_LOW_FAIL,
        ANIM_LOW_FAIL_L,
        ANIM_LOW_FAIL_R,
        ANIM_COUNT
    };
    enum { LOADOUT_COUNT = 10 };

    IThink_WS_Lifter();
    virtual ~IThink_WS_Lifter();
    virtual void Update(float a_dt);
    virtual bool Activate();
    virtual void Release();
    // 0x801A23A8
    virtual AnimControllerEntry* GetAnimations(int* a_count) {
        *a_count = ANIM_COUNT;
        return m_anims;
    }
    virtual void NameAnimations();
    virtual void OnAnimationEvent(AnimControllerEntry* a_entry, const char* a_event);

    // The object it's a part of, as a plain object
    GameObject* GetLifterObject() const { return IComponent::m_owner; }

    // Sets it up from its data
    void SetUpLifter(IThink_WS_LifterData* a_data);
    // Throws off the last weight put on if no loadout can be made with the bar as it is
    void FixImpossibleLoad();
    // What it does in each state
    void UpdateIdle(float a_dt);
    void UpdateWaiting(float a_dt);
    void UpdateReadying(float a_dt);
    void UpdateLifting(float a_dt);
    void UpdateFailing(float a_dt);
    // Whether it's ready to lift
    bool IsReady();
    // Lifts, well or badly: a_x and a_y are where the two players stopped the boost bar (0.5 is best)
    void StartLift(float a_x, float a_y, float a_rangeX, float a_rangeY);
    // Which end of the bar the object is at (1, 2, or 0 for neither)
    int GetSideAt(GameObject* a_object);
    // The end nearer the object (-1 before the lifter's loaded)
    int GetNearerSide(GameObject* a_object);
    // Where an end of the bar is, and its middle
    void GetSidePositions(int a_end, Vector3* a_pos, Vector3* a_bar);
    // Keeps the object out of the zones at the bar's ends
    void PushAway(GameObject* a_object, GameObject* a_from, int a_end);
    // Puts the weight on an end of the bar
    void LoadWeight(int a_end, GameObject* a_weight);
    // Whether some loadout can still be made with the weight (or the letter) added to the end
    bool CanTakeWeight(int a_end, GameObject* a_weight);
    bool CanTakeLetter(int a_end, char a_letter);
    // The loadout that's on the bar (-1 if none), and its boost window
    int FindMatchingLoadOut();
    float GetBoostWindow();
    // The weight a player should fetch next, given what its partner holds or which end it's at
    GameObject* FindWeightFor(GameObject* a_player, GameObject* a_partner);
    GameObject* FindNextWeight(GameObject* a_player, int a_end);
    int IsWeightWanted(GameObject* a_weight, int a_end);
    // Clears a_fits if what's on the bar isn't the start of the loadout
    void CheckLoadOutFits(int a_index, bool& a_fits) const;
    // Where the two ends of the bar (past their weights) and its middle are
    void GetBarPositions(Vector3* a_end1, Vector3* a_end2, Vector3* a_bar);
    // Call functions in the object's script
    void CallScript(const char* a_event);
    void CallScript(const char* a_event, const char* a_first, const char* a_second);

    /* 0x39C */ int m_state;
    /* 0x3A0 */ int m_readyStep;
    /* 0x3A4 */ int m_liftStep;
    /* 0x3A8 */ AnimControllerEntry* m_liftAnim;
    /* 0x3AC */ int m_failStep;
    /* 0x3B0 */ AnimControllerEntry* m_failAnim;
    /* 0x3B4 */ const char* m_barEndBone1;
    /* 0x3B8 */ const char* m_barEndBone2;
    /* 0x3BC */ const char* m_barCentreBone;
    /* 0x3C0 */ const char* m_managerName;
    /* 0x3C4 */ GameObjectHandle m_manager;
    /* 0x3C8 */ float m_zoneRadius;
    /* 0x3CC */ int m_weightCounts[2];  // on each end
    /* 0x3D4 */ char m_letters1[5];     // and their letters
    /* 0x3D9 */ char m_letters2[5];
    /* 0x3E0 */ int m_hintLoadOut;  // the loadout the computer tries first
    /* 0x3E4 */ int m_lastSide;     // the end last loaded (0 or 1)
    /* 0x3E8 */ bool m_clearsBarAfterLift;
    /* 0x3EC */ WS_LoadOut m_loadOuts[LOADOUT_COUNT];
    /* 0x4B4 */ AnimControllerEntry m_anims[ANIM_COUNT];
};

// Makes the think part of a lifter's object
IThink_WS_Lifter* CreateIThink_WS_Lifter(GameObject* a_object, IThink_WS_LifterData* a_data);
// Named after their script functions (real); the gmf prefix is made up
int gmfWS_Lifter_SetLoadOut(gmThread* a_thread);
int gmfWS_Lifter_GetLoadOutsRemaining(gmThread* a_thread);
int gmfWS_Lifter_IsLoadOutPossible(gmThread* a_thread);
int gmfWS_Lifter_SetGameOver(gmThread* a_thread);
void BindWSLifterLib(gmMachine* a_machine);

#endif
