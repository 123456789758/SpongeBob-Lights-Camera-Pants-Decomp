#ifndef GAME_ITHINK_PM_PLAYER_H
#define GAME_ITHINK_PM_PLAYER_H

#include "engine/objects/GameObject.h"
#include "engine/animation/AnimControllerEntry.h"
#include "engine/world/World.h"
#include "engine/memory/EngineHeap.h"
#include "game/players/IThinkPlayer.h"

// Flippin' Out: The players' think part (IThink_PM_Player.cpp): a character at a bench, who moves
// between its three positions, catches passed food and flips it; played by a pad or the computer.
// The file name is made up (the original's isn't known). The names are made up; unknown things keep
// their address names.

class gmMachine;
class gmThread;
class IThink_PM_BurgerManager;
class IMove;
class IAnimate;
struct RenderMatrix;

enum {
    PM_PLAYER_WAITING,   // for input
    PM_PLAYER_SCRIPTED,  // the script has control
    PM_PLAYER_MOVING,
    PM_PLAYER_STARTING   // until the burger manager is ready
};

// What IThink_PM_Player::CheckCatch found
enum {
    PM_CATCH_NONE,      // still in the air
    PM_CATCH_CAUGHT,
    PM_CATCH_IN_REACH,  // it's at another of the positions
    PM_CATCH_DROPPED    // it has reached the floor
};

enum {
    PM_ANIM_COOK,
    PM_ANIM_CATCH,
    PM_ANIM_FLIP_L,
    PM_ANIM_FLIP_R,
    PM_ANIM_COUNT
};

// A position in the list of the computer's moves
struct PM_MoveNode {
    /* 0x00 */ int m_pos;  // -1 for none in particular
    /* 0x04 */ PM_MoveNode* m_prev;
    /* 0x08 */ PM_MoveNode* m_next;
};

// A queue of positions
struct PM_MoveQueue {
    PM_MoveQueue() {
        m_last = 0;
        m_first = 0;
    }
    ~PM_MoveQueue() { Clear(); }
    void Clear() {
        PM_MoveNode* node = m_first;
        while (node != 0) {
            PM_MoveNode* next = node->m_next;
            MemFree(node);
            node = next;
        }
        m_last = 0;
        m_first = 0;
    }
    void Push(int a_pos) {
        PM_MoveNode* node = static_cast<PM_MoveNode*>(MemAlloc(sizeof(PM_MoveNode), 0));
        node->m_pos = a_pos;
        if (m_last == 0) {
            m_last = node;
            m_first = node;
            node->m_next = 0;
            node->m_prev = 0;
        } else {
            m_last->m_next = node;
            node->m_prev = m_last;
            node->m_next = 0;
            m_last = node;
        }
    }
    void Pop() {
        if (m_last != 0) {
            PM_MoveNode* first = m_first;
            if (m_last == first) {
                MemFree(m_last);
                m_first = 0;
                m_last = 0;
            } else {
                m_first = first->m_next;
                m_first->m_prev = 0;
                MemFree(first);
            }
        }
    }

    /* 0x00 */ PM_MoveNode* m_first;
    /* 0x04 */ PM_MoveNode* m_last;
};

// What a computer player keeps
struct PM_ComputerState {
    /* 0x00 */ float m_thinkRate;      // times a second it looks for food to flip
    /* 0x04 */ float m_thinkTimer;     // since the last time
    /* 0x08 */ float m_moveTimer;      // since its last move
    /* 0x0C */ float m_moveDelay;      // least time between moves
    /* 0x10 */ float m_badFoodChance;  // 0 to 1, for chum burgers (see QueueMove and UpdateComputer)
    /* 0x14 */ PM_MoveQueue m_queue;   // where the food flying to it comes down, oldest first
};

struct PMPlayerData : public IThinkPlayerData {
    /* 0xC4 */ float m_standBack;  // where it stands: behind the positions and below them
    /* 0xC8 */ float m_standDrop;
    /* 0xCC */ float m_moveTime;
    /* 0xD0 */ float m_moveEase;
    /* 0xD4 */ float m_moveStretch;
    /* 0xD8 */ const char* m_managerName;
    /* 0xDC */ int m_bench;
    /* 0xE0 */ float m_handForward;  // where it catches, from where it stands
    /* 0xE4 */ float m_handHeight;
    /* 0xE8 */ float m_catchRadius;
    /* 0xEC */ const char* m_handBone;
    /* 0xF0 */ const char* m_spatulaName;
    /* 0xF4 */ float m_thinkRate;
    /* 0xF8 */ float m_moveDelay;
};

// A player's think part (made by CreateIThink_PM_Player)
class IThink_PM_Player : public IThinkPlayer {
public:
    IThink_PM_Player() {
        m_isBusy = false;
        m_isFlipping = false;
        m_isCatching = false;
        m_benchPos = 1;
        m_score = 0;
        m_isStickHeld = false;
        m_computer.m_thinkTimer = 0.0f;
        m_computer.m_moveTimer = 0.0f;
        m_state = PM_PLAYER_STARTING;
        m_pendingState = PM_PLAYER_WAITING;
        m_stateBeforeScript = PM_PLAYER_WAITING;
        m_isFlickingAway = false;
        m_consecCatches = 0;
    }
    virtual ~IThink_PM_Player();
    virtual void Release();
    virtual bool Activate();
    virtual void Update(float a_dt);
    // 0x8010BC10
    virtual AnimControllerEntry* GetAnimations(int* a_count) {
        *a_count = PM_ANIM_COUNT;
        return m_anims;
    }
    virtual void NameAnimations();

    // Until it has started, the state is only remembered (unless a_isForced)
    void SetState(int a_state, bool a_isForced);
    void SetStandPoint(IThink_PM_BurgerManager* a_manager, int a_pos, const Vector3& a_offset,
                       RenderMatrix& a_matrix);
    // Once the burger manager is ready: takes its place and gets its spatula
    void Start();
    void UpdateWaiting(float a_dt);
    void UpdateComputer(float a_dt);
    void UpdateScripted();
    void UpdateMoving(float a_dt);
    void ChangeBenchPos(bool a_isLeft);
    void Flip(bool a_isPass);
    void UpdateAnimations(IMove* a_move, IAnimate* a_anim);
    // Where the hands are at a position (where they are now for any other number)
    Vector3 GetHandPos(int a_pos) {
        Vector3 hand = GetOwner()->m_frame->modelling.pos;
        hand.z += m_handForward;
        hand.y += m_handHeight;
        if (a_pos >= 0 && a_pos < 3) {
            hand.x = m_standPoints[a_pos].x;
            hand.z = m_standPoints[a_pos].z + m_handForward;
        }
        return hand;
    }
    Vector3 GetCatchPos(int a_pos);
    // Returns PM_CATCH_... for food at a_pos; raises a_pos to the hands' height if it's below
    int CheckCatch(Vector3* a_pos, int a_type);
    void AddToScore(int a_points);
    // Food has been flipped to it, to come down at a_pos
    void QueueMove(int a_pos, bool a_isBadFood);
    void Catch(int a_score, int a_type);

    /* 0x39C */ int m_state;  // PM_PLAYER_...
    /* 0x3A0 */ PM_ComputerState m_computer;
    /* 0x3BC */ int m_previousPos;
    /* 0x3C0 */ float m_standBack;
    /* 0x3C4 */ float m_standDrop;
    /* 0x3C8 */ float m_moveTime;
    /* 0x3CC */ float m_moveEase;
    /* 0x3D0 */ float m_moveStretch;
    /* 0x3D4 */ const char* m_managerName;
    /* 0x3D8 */ int m_bench;  // 0 or 1
    /* 0x3DC */ float m_handForward;
    /* 0x3E0 */ float m_handHeight;
    /* 0x3E4 */ float m_catchRadius;
    /* 0x3E8 */ const char* m_handBone;
    /* 0x3EC */ const char* m_spatulaName;
    /* 0x3F0 */ int m_benchPos;            // 0 to 2
    /* 0x3F4 */ Vector3 m_standPoints[3];  // for each position
    /* 0x418 */ bool m_isBusy;             // can't flip
    /* 0x419 */ bool m_isFlipping;         // the flip animation is on
    /* 0x41A */ bool m_isCatching;         // the catch animation is on
    /* 0x41C */ int m_score;
    /* 0x420 */ GameObjectHandle m_manager;
    /* 0x424 */ bool m_isStickHeld;
    /* 0x428 */ int m_pendingState;       // to go to once started
    /* 0x42C */ int m_stateBeforeScript;  // to go back to
    /* 0x430 */ bool m_isFlickingAway;    // the last flip used the flick button, which flips to the other side
    /* 0x434 */ int m_consecCatches;      // Krabby Patties caught in a row
    /* 0x438 */ AnimControllerEntry m_anims[PM_ANIM_COUNT];
};

IThink* CreateIThink_PM_Player(GameObject* a_object, ObjectData* a_data);

// Named after their script functions (real); the gmf prefix is made up
int gmfPM_GetScore(gmThread* a_thread);
int gmfPM_AddToScore(gmThread* a_thread);
int gmfPM_ScriptStateEnable(gmThread* a_thread);
void BindPMLib(gmMachine* a_machine);

#endif
