#ifndef GAME_ITHINK_JJ_MANAGER_H
#define GAME_ITHINK_JJ_MANAGER_H

// Jellyfish Jamboree: The jellyfish manager's think part (IThink_JJ_Manager.cpp).
// The file name is made up (the original's isn't known). The script parts of the gmf names are real;
// the other names are made up.

#include "engine/objects/GameObject.h"
#include "engine/memory/EngineHeap.h"
#include "game/system/CallScriptFunction.h"
#include "gmCallScript.h"

class gmMachine;
class gmThread;
class IThink_JJ_Player;

// A whirlpool in the manager's list
struct IThink_JJ_WhirlpoolNode {
    IThink_JJ_WhirlpoolNode() {}

    /* 0x00 */ GameObjectHandle m_whirlpool;
    /* 0x04 */ IThink_JJ_WhirlpoolNode* m_prev;
    /* 0x08 */ IThink_JJ_WhirlpoolNode* m_next;
};

// The manager's list of the whirlpools
struct IThink_JJ_WhirlpoolList {
    struct Iterator {
        Iterator(const IThink_JJ_WhirlpoolList& a_list) : m_node(a_list.m_first) {}
        bool IsValid() const { return m_node != 0; }
        void Next() {
            if (m_node != 0) {
                m_node = m_node->m_next;
            }
        }

        /* 0x00 */ IThink_JJ_WhirlpoolNode* m_node;
    };

    IThink_JJ_WhirlpoolList() {
        m_last = 0;
        m_first = 0;
    }
    // Adds a_node at the end
    void Add(IThink_JJ_WhirlpoolNode* a_node) {
        if (m_last == 0) {
            m_last = a_node;
            m_first = a_node;
            a_node->m_next = 0;
            a_node->m_prev = 0;
        } else {
            m_last->m_next = a_node;
            a_node->m_prev = m_last;
            a_node->m_next = 0;
            m_last = a_node;
        }
    }
    // Takes a_node out and frees it
    void Remove(IThink_JJ_WhirlpoolNode* a_node) {
        if (a_node == 0) {
            return;
        }
        if (a_node->m_prev != 0) {
            a_node->m_prev->m_next = a_node->m_next;
        }
        if (a_node->m_next != 0) {
            a_node->m_next->m_prev = a_node->m_prev;
        }
        if (m_first == a_node) {
            m_first = a_node->m_next;
        }
        if (m_last == a_node) {
            m_last = a_node->m_prev;
        }
        MemFree(a_node);
    }
    ~IThink_JJ_WhirlpoolList() {
        IThink_JJ_WhirlpoolNode* node = m_first;
        while (node != 0) {
            IThink_JJ_WhirlpoolNode* next = node->m_next;
            MemFree(node);
            node = next;
        }
        m_last = 0;
        m_first = 0;
    }

    /* 0x00 */ IThink_JJ_WhirlpoolNode* m_first;
    /* 0x04 */ IThink_JJ_WhirlpoolNode* m_last;
};

// The jellyfish manager's think part: it keeps the list of whirlpools, starts dances, runs the beat
// box, lets the jellyfish know when players are near, keeps the ones zapping and makes jellyfish
// for the scripts
class IThink_JJ_Manager : public IThink {
public:
    // Inlined in CreateIThink_JJ_Manager
    IThink_JJ_Manager();
    virtual ~IThink_JJ_Manager();
    virtual void Update(float a_dt);
    virtual bool Activate();
    virtual void Release();
    // Does nothing
    virtual void Deactivate();

    // Adds a whirlpool's object to the list, or takes it out
    void AddOrRemoveWhirlpool(const GameObjectHandle& a_whirlpool, bool a_add);
    // Empty
    void StepBeatBox(float a_dt);
    // Lets the jellyfish know how near the players are, and starts dances
    void UpdateJellyfishEncounters();
    // Turns the beat box (a leftover power-up) on at a_player's place, or off
    void SetBeatBox(bool a_isOn, GameObject* a_player);
    // Whether the beat box is on, giving where it is
    bool IsBeatBoxOn(Vector3* a_position);
    // Makes a jellyfish of a_size at a_position (NULL if it can't)
    GameObject* CreateJellyfish(const Vector3& a_position, int a_size);
    // Whether a_position is in a whirlpool's reach or over high ground; with a_player, the reach is
    // that player's
    bool IsBlocked(const Vector3* a_position, IThink_JJ_Player* a_player);
    // Cuts the way from a_from to a_to short at the whirlpools and the collision mesh
    Vector3 ClipPath(float a_radius, IThink_JJ_Player* a_player, Vector3 a_from, Vector3 a_to,
                     bool a_checkWhirlpools, bool* a_isHit);

    /* 0x28 */ IThink_JJ_WhirlpoolList m_whirlpools;
    /* 0x30 */ bool m_scriptedState;  // a script holds the jellyfish still
    /* 0x34 */ float m_danceCheckTimer;
    /* 0x38 */ bool m_isBeatBoxOn;
    /* 0x3C */ Vector3 m_beatBoxPosition;
    /* 0x48 */ int unk48;  // set to -1, never read
    /* 0x4C */ float m_beatPhase;  // the swim phase the jellyfish keep to
    /* 0x50 */ bool m_hasBeatPhase;  // whether the first jellyfish has set it this frame
    /* 0x54 */ Array<GameObjectHandle> m_zappingJellyfish;
};

// The data isn't used
IThink_JJ_Manager* CreateIThink_JJ_Manager(GameObject* a_object, ObjectData* a_data);
void BindJJManagerLib(gmMachine* a_machine);
// Named after their script functions (real); the gmf prefix is made up
int gmfJJ_CreateJellyfish(gmThread* a_thread);
int gmfJJ_GetJellyfishCount(gmThread* a_thread);
int gmfJJ_GetJellyfish(gmThread* a_thread);
int gmfJJ_Manager_SetScriptedState(gmThread* a_thread);

// Call a_object's script function a_name, if it has one, with a parameter

// 0x80186CB0
inline void JJ_CallScriptWithTime(const GameObject* a_object, const char* a_name, const float& a_dt) {
    if (BeginScriptCall(a_object, a_name)) {
        gmCallScript::AddParamFloat(a_dt);
        gmCallScript::End();
    }
}

// 0x80186F1C
inline void JJ_CallScriptWithSwitch(const GameObject* a_object, const char* a_name,
                                    const bool& a_isOn) {
    if (BeginScriptCall(a_object, a_name)) {
        gmCallScript::AddParamInt(a_isOn ? 1 : 0);
        gmCallScript::End();
    }
}

#endif
