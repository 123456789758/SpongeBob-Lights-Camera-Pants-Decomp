// The file name is made up (the original's isn't known).
// IThink's constructor and destructor (the base of the parts the world updates), and the script
// function IThinkMessage.
// The gmf function's name is real (scripts); the other names are made up.
#include "engine/objects/GameObject.h"
#include "engine/macros.h"
#include "gmThread.h"
#include "gmMachine.h"

// 0x8004CD88
IThink::IThink(GameObject* a_object, unsigned int a_updateFlags, int a_unk20) : IComponent(a_object) {
    ListLink::m_prev = 0;
    ListLink::m_next = 0;
    unk20 = a_unk20;
    m_updateFlags = a_updateFlags;
    IThinkBase::m_lastUpdateTime = 0;
    IThinkBase::m_waitSteps = 0;
    m_skipSteps = 0;
}

// 0x8004CDDC
// Takes it off the world's list it's on
IThink::~IThink() {
    if (ListLink::m_next != 0) {
        ListLink::m_next->m_prev = ListLink::m_prev;
        ListLink::m_prev->m_next = ListLink::m_next;
    }
}

// Named after its script function (real); the gmf prefix is made up

// 0x8004CE64
// IThinkMessage(name, value): sets a property of the object's thinker
int gmfIThinkMessage(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0) {
        IThink* thinker = object->m_think;
        if (thinker != 0) {
            GM_CHECK_STRING_PARAM(name, 0);
            GM_CHECK_STRING_PARAM(value, 1);
            int wasSet = thinker->SetProperty(name, value);
            if (wasSet) {
                a_thread->PushInt(wasSet);
            }
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

gmFunctionEntry s_IThinkMessageLib[] = {
    {"IThinkMessage", gmfIThinkMessage},
};

// 0x8004CF50
void BindIThinkMessageLib(gmMachine* a_machine, int a_type) {
    a_machine->RegisterTypeLibrary(a_type, s_IThinkMessageLib, ARRAY_SIZE(s_IThinkMessageLib));
}
