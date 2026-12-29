#ifndef GAME_FSM_H
#define GAME_FSM_H

#include "engine/objects/GameObject.h"
#include "engine/util/StringKeyTable.h"
#include "game/objects/IThink_AnimControl.h"

// Tethered & Weathered: A state machine that runs the states other think parts define, and the
// tables it keeps its states in (FSM.cpp). Many minigames use it.
// The file name is made up (the original's isn't known). The names are made up.

// A state: its name, and what it does when entered, when left and every step
class FSM;
typedef void (FSM::*FSMBegin)();
typedef void (FSM::*FSMStep)(float dt);
struct FSMState {
    FSMState(const String& a_name, FSMBegin a_enter, FSMBegin a_leave, FSMStep a_step);
    FSMState(const FSMState& a_from) { *this = a_from; }

    /* 0x00 */ String m_name;
    /* 0x04 */ FSMBegin m_enter;
    /* 0x10 */ FSMBegin m_leave;
    /* 0x1C */ FSMStep m_step;
};

// The states of one kind of machine, shared by all the machines of that kind
struct FSMDef {
    FSMDef() {
        m_states = new StringKeyTable<FSMState*>(0x20);
        m_refCount = 1;
    }
    //! @bug: the copy's reference count is never set (nothing in the game copies one)
    FSMDef(const FSMDef& a_from) {
        m_states = new StringKeyTable<FSMState*>(0x20);
#if AVOID_UB || FIX_BUGS
        m_refCount = 1;
#endif
        for (StringKeyTableIter<FSMState*> it(a_from.GetStates()); it.m_node != 0; it.Next()) {
            AddState(it.m_node->m_key, new FSMState(*it.m_node->m_value));
        }
    }
    ~FSMDef() {
        while (m_states->m_count != 0) {
            StringKeyTableIter<FSMState*> it(*m_states);
            FSMState* state = it.m_node->m_value;
            m_states->Remove(it.m_node->m_key);
            delete state;
        }
        delete m_states;
    }
    const StringKeyTable<FSMState*>& GetStates() const { return *m_states; }
    void AddState(const String& a_name, FSMState* a_state);
    FSMState* FindState(const String& a_name);  // NULL if there isn't one

    /* 0x00 */ StringKeyTable<FSMState*>* m_states;
    /* 0x04 */ int m_refCount;  // the machines using it
};

// The machines' definitions by name
struct FSMTable {
    FSMTable() { m_defs = 0; }
    ~FSMTable() {
        if (m_defs != 0) {
            m_defs->Clear();
            delete m_defs;
        }
    }
    FSMDef* FindDef(const String& a_name);  // NULL if there isn't one
    // Makes a definition: a copy of a_from, or an empty one
    FSMDef* CreateDef(const String& a_name, FSMDef* a_from);
    void RemoveDef(const String& a_name);  // removes and deletes one

    /* 0x00 */ StringKeyTable<FSMDef*>* m_defs;
};

// The one table of definitions, made and deleted by the game
FSMTable* GetFSMTable();
void CreateFSMTable();
void DestroyFSMTable();

// A state machine: runs its current state, and switches when told to (after an optional delay)
class FSM {
public:
    FSM();
    virtual ~FSM();
    // With a_keepIfCurrent, asking for the current state only cancels a pending switch
    virtual void SetState(const String& a_name, bool a_keepIfCurrent, float a_delay);
    void Init(FSMDef* a_def);  // sets it up
    void SetDef(FSMDef* a_def);
    void Stop();  // leaves the current state and stops
    void StepState(float a_dt);

    // The current, previous and pending states, or the "None" state where there is none
    FSMState* GetCurrentState() {
        FSMState* state = m_currentState;
        if (state == 0) {
            state = m_def->FindState("None");
        }
        return state;
    }
    FSMState* GetPreviousState() {
        FSMState* state = m_previousState;
        if (state == 0) {
            state = m_def->FindState("None");
        }
        return state;
    }
    FSMState* GetNextState() {
        FSMState* state = m_nextState;
        if (state == 0) {
            state = m_def->FindState("None");
        }
        return state;
    }

    /* 0x04 */ bool m_running;
    /* 0x08 */ FSMDef* m_def;
    /* 0x0C */ FSMState* m_previousState;
    /* 0x10 */ FSMState* m_currentState;
    /* 0x14 */ FSMState* m_nextState;  // the pending switch
    /* 0x18 */ float m_delay;          // the time left before switching
};

// Whether a state has this name, or a different one
bool IsState(const FSMState* a_state, const char* a_name);
bool IsNotState(const FSMState* a_state, const char* a_name);

#endif
