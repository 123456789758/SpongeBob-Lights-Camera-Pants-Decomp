// The file name is made up (the original's isn't known).
// The animation controller: a game object's named animations, cross-faded by weight (a set of them
// can be swapped in by name), and the scripts' functions for playing one of their own over them.
// The gmf functions' names are real (scripts) behind our gmf prefix; the other names are made up.
// The weak destructors of the custom animation and the entry array are extra copies (the original's
// linker stripped them).
#include "engine/animation/AnimControllerEntry.h"
#include "engine/macros.h"
#include "engine/objects/parts/Module.h"
#include "gmThread.h"
#include "gmMachine.h"
#include <extras.h>
#include <string.h>

#pragma explicit_zero_data on
float g_minAnimWeight = 0.0f;
#pragma explicit_zero_data off
float g_maxAnimWeight = 1.0f;

// 0x8001C9D4
AnimControllerEntry::AnimControllerEntry() {
    m_anim = 0;
    m_blend = 0;
    m_fadingOut = 0;
    m_weight = -1.0f;
    m_flags = 0;
    m_blendInTime = 0.0f;
    m_blendOutTime = -1.0f;
    m_fadeOutTime = 0.0f;
    m_syncWith = 0;
    unk2C = -1;
    m_name = "";
}

// 0x8001CA60
AnimControllerEntry::~AnimControllerEntry() {}

// 0x8001CAB8
AnimController::AnimController() {
    m_blendInTime = 0.0f;
    m_fadeOutTime = 0.0f;
    m_setupCallback = 0;
    m_eventCallback = 0;
    m_owner = 0;
    m_animate = 0;
    m_hasSet = false;
    m_setLoaded = false;
    m_playSpeed = 1.0f;
    m_enabled = true;
    m_fadingOutEvents = false;
}

// 0x8001CBA8
AnimController::~AnimController() {
    UnloadSet();
    m_entries.Clear();
}

// 0x8001CC78
void AnimController::SetBlendTimes(float a_blendIn, float a_fadeOut) {
    m_blendInTime = a_blendIn;
    m_fadeOutTime = a_fadeOut;
}

// 0x8001CC84
void AnimController::Reset() {
    UnloadSet();
    ResetEntries(true);
    if (m_setupCallback != 0) {
        m_setupCallback(m_owner);
    }
}

// 0x8001CCD4
void AnimController::AddEntry(AnimControllerEntry* a_entry) {
    for (unsigned int i = 0; i < m_entries.m_size; i++) {
        if (m_entries.m_data[i] == a_entry) {
            return;
        }
    }
    m_entries.Add(a_entry);
}

// 0x8001CD68
void AnimController::RemoveEntry(AnimControllerEntry* a_entry) {
    unsigned int i;
    for (i = 0; i < m_entries.m_size; i++) {
        if (m_entries.m_data[i] == a_entry) {
            break;
        }
    }
    if (i < m_entries.m_size) {
        m_entries.EraseOrdered(i);
    }
}

// 0x8001CE00
void AnimController::BeginUpdate(IAnimate* a_animate) {
    m_animate = a_animate;
    ResetEntries(false);
    UpdateLoading();
}

// 0x8001CE54
void AnimController::EndUpdate() {
    if (m_custom.m_entry != 0) {
        // The scripts' animation takes over until it's nearly done
        AnimInstance* anim = m_custom.m_entry->m_blend;
        float phase = anim != 0 ? anim->GetPhase() : 0.0f;
        if (phase < 0.99f) {
            for (unsigned int i = 0; i < m_entries.m_size; i++) {
                m_entries.m_data[i]->m_weight = -1.0f;
            }
        }
    } else if (!m_enabled) {
        for (unsigned int i = 0; i < m_entries.m_size; i++) {
            m_entries.m_data[i]->m_weight = -1.0f;
        }
    }
    for (unsigned int i = 0; i < m_entries.m_size; i++) {
        ApplyEntry(m_entries.m_data[i], m_animate);
    }
    m_animate = 0;
}

// 0x8001CF74
bool AnimController::BlendBySpeed(float a_speed, AnimControllerEntry* a_slow, AnimControllerEntry* a_fast) {
    if (a_fast != 0) {
        if (a_fast->m_anim != 0 && a_slow->m_anim != 0) {
            float fastSpeed = a_fast->m_anim->m_motionSpeed * m_playSpeed;
            if (a_speed < fastSpeed) {
                // Cross-fade from a_slow to a_fast
                float slowSpeed = a_slow->m_anim->m_motionSpeed * m_playSpeed;
                a_fast->m_weight = (a_speed - slowSpeed) / (fastSpeed - slowSpeed);
                a_slow->m_weight = 1.0f - a_fast->m_weight;
                if (a_slow->m_weight > 0.01f) {
                    a_fast->m_syncWith = a_slow;
                    a_slow->Revive();
                } else {
                    a_slow->m_weight = -1.0f;
                }
                if (a_fast->m_weight > 0.01f) {
                    a_slow->m_syncWith = a_fast;
                    a_fast->Revive();
                } else {
                    a_fast->m_weight = -1.0f;
                }
                return true;
            }
        }
    } else if (a_slow->m_anim != 0) {
        a_slow->m_weight = 1.0f;
        return true;
    }
    return false;
}

// 0x8001D09C
void AnimController::FadeOutAll(float a_time) {
    for (unsigned int i = 0; i < m_entries.m_size; i++) {
        FadeOut(a_time, m_entries.m_data[i]);
    }
    if (a_time < 0.001f && m_animate != 0) {
        m_animate->StopAnimations(0.01f, BONE_SET_ALL);
    }
}

// 0x8001D14C
void AnimController::FadeOut(float a_time, AnimControllerEntry* a_entry) {
    if (a_entry->m_blend == 0) {
        return;
    }
    a_entry->m_blend->m_blendInTime = 0.0f;
    a_entry->m_blend->m_blendOutTime = a_time;
    AnimInstance* blend = a_entry->m_blend;
    if (!(blend->m_flags & ANIM_CYCLE)) {
        blend->SetPhase(1.1f);
    }
    a_entry->m_fadingOut = a_entry->m_blend;
    a_entry->m_blend = 0;
    a_entry->m_weight = -1.0f;
}

// 0x8001D1B0
void AnimController::OnAnimRemoved(AnimInstance* a_anim) {
    for (unsigned int i = 0; i < m_entries.m_size; i++) {
        if (m_entries.m_data[i]->m_blend == a_anim) {
            m_entries.m_data[i]->m_blend = 0;
        }
        if (m_entries.m_data[i]->m_fadingOut == a_anim) {
            m_entries.m_data[i]->m_fadingOut = 0;
        }
    }
    if (m_custom.m_entry != 0 && a_anim == m_custom.m_entry->m_blend) {
        // The scripts' animation has finished
        delete m_custom.m_entry;
        m_custom.m_entry = 0;
        m_custom.m_done.Send("DONE");
    }
}

// 0x8001D288
void AnimController::OnAnimEvent(AnimInstance* a_anim, const char* a_event) {
    if (m_eventCallback != 0) {
        for (unsigned int i = 0; i < m_entries.m_size; i++) {
            AnimControllerEntry* entry = m_entries.m_data[i];
            if ((entry->m_blend == a_anim || (m_fadingOutEvents && entry->m_fadingOut == a_anim)) &&
                m_eventCallback != 0) {
                m_eventCallback(m_owner, entry, a_event);
            }
        }
    }
}

// 0x8001D32C
void AnimController::LoadSet(const char* a_name) {
    if (a_name == 0 || *a_name == '\0') {
        return;
    }
    UnloadSet();
    if (m_owner != 0 && m_owner->m_owner != 0 && m_owner->m_owner->m_world != 0 &&
        m_owner->m_owner->m_world->m_data != 0) {
        void* pack = FindPackDesc(m_owner->m_owner->m_world->m_data, a_name);
        if (pack != 0) {
            m_setFile.SetDesc(pack);
            TakeResources(&m_setFile);
            SetPriorityLoading(true);
            LoadResources();
            SetPriorityLoading(false);
            m_hasSet = true;
            m_setLoaded = false;
            m_setName = a_name;
        }
    }
}

// 0x8001D404
void AnimController::UnloadSet() {
    if (m_hasSet) {
        m_hasSet = false;
        m_setLoaded = false;
        if (m_owner != 0 && m_owner->m_owner != 0 && m_owner->m_owner->m_world != 0) {
            // Stop the set's animations
            m_setName.ToLower();
            AnimSet* set = (AnimSet*)FindSymbolAddress(m_setName.m_chars);
            for (int i = 0; i < set->m_count; i++) {
                //! @bug: the entries are 12 bytes (as in OnLoaded) but stepped 8 here, so after the first the
                //! wrong strings are compared and some of the set's animations aren't detached. No effect in
                //! the game: a set only goes with its object, and Reset then clears every entry
#if FIX_BUGS
                const char* name = ((AnimSetAnim*)set->m_anims)[i].m_name;
#else
                const char* name = ((AnimSetName*)set->m_anims)[i].m_name;
#endif
                for (unsigned int j = 0; j < m_entries.m_size; j++) {
                    if (stricmp(name, m_entries.m_data[j]->m_name.m_chars) == 0) {
                        if (m_entries.m_data[j]->m_blend != 0) {
                            m_entries.m_data[j]->m_blend->m_blendOutTime = m_entries.m_data[j]->m_fadeOutTime;
                            m_entries.m_data[j]->m_blend = 0;
                            m_entries.m_data[j]->m_fadingOut = 0;
                        }
                        m_entries.m_data[j]->m_anim = 0;
                    }
                }
            }
        }
        m_setName = "";
        UnloadResources();
        DropResources();
    }
}

// 0x8001D548
void AnimController::OnLoaded() {
    if (m_owner != 0 && m_owner->m_owner != 0 && m_owner->m_owner->m_world != 0) {
        // Swap in the set's animations
        m_setName.ToLower();
        AnimSet* set = (AnimSet*)FindSymbolAddress(m_setName.m_chars);
        for (int i = 0; i < set->m_count; i++) {
            AnimSetAnim* anim = &((AnimSetAnim*)set->m_anims)[i];
            const char* name = anim->m_name;
            const char* resourceName = anim->m_resourceName;
            const char* axes = anim->m_axes;
            for (unsigned int j = 0; j < m_entries.m_size; j++) {
                AnimControllerEntry* entry = m_entries.m_data[j];
                if (stricmp(name, entry->m_name.m_chars) == 0) {
                    ResourceFile* resource = FindResource(resourceName);
                    if (resource != 0) {
                        entry->m_anim = static_cast<AnimClip*>(resource->GetData());
                    }
                    if (*axes != '\0') {
                        unsigned int flags = ~(ANIM_NO_ROOT_X | ANIM_NO_ROOT_Y | ANIM_NO_ROOT_Z);
                        flags &= m_entries.m_data[j]->m_flags;
                        for (const char* axis = axes; *axis != '\0'; axis++) {
                            if (*axis == 'x') {
                                flags |= ANIM_NO_ROOT_X;
                            } else if (*axis == 'y') {
                                flags |= ANIM_NO_ROOT_Y;
                            } else if (*axis == 'z') {
                                flags |= ANIM_NO_ROOT_Z;
                            }
                        }
                        m_entries.m_data[j]->m_flags = flags;
                    }
                    break;
                }
            }
        }
    }
    m_setLoaded = true;
}

// 0x8001D6A8
bool AnimController::IsSetLoaded() {
    if (!m_hasSet) {
        return true;
    }
    UpdateLoading();
    return m_hasSet && m_setLoaded;
}

// 0x8001D71C
void AnimController::SetPlaySpeed(float a_speed) {
    m_playSpeed = a_speed;
    for (unsigned int i = 0; i < m_entries.m_size; i++) {
        if (m_entries.m_data[i]->m_blend != 0) {
            m_entries.m_data[i]->m_blend->m_speed = m_playSpeed;
        }
        if (m_entries.m_data[i]->m_fadingOut != 0) {
            m_entries.m_data[i]->m_fadingOut->m_speed = m_playSpeed;
        }
    }
}

// 0x8001D77C
void AnimController::ResetEntries(bool a_full) {
    for (unsigned int i = 0; i < m_entries.m_size; i++) {
        AnimControllerEntry* entry = GetEntry(i);
        entry->m_syncWith = 0;
        entry->m_lastWeight = entry->m_weight;
        if (a_full) {
            entry->m_anim = 0;
            entry->m_blend = 0;
            entry->m_fadingOut = 0;
            entry->m_blendInTime = m_blendInTime;
            entry->m_blendOutTime = -1.0f;
            entry->m_fadeOutTime = m_fadeOutTime;
            entry->m_lastWeight = -1.0f;
        }
        entry->m_weight = -1.0f;
        if (entry->m_blend != 0) {
            entry->m_blend->m_speed = m_playSpeed;
        }
        if (entry->m_fadingOut != 0) {
            entry->m_fadingOut->m_speed = m_playSpeed;
        }
    }
}

// Makes the scripts' entry, playing a_resource's animation (inlined everywhere: the original has
// no copy of its own)
void AnimController::MakeCustomAnim(ResourceFile* a_resource) {
    m_custom.m_entry = new AnimControllerEntry;
    m_custom.m_entry->m_anim = static_cast<AnimClip*>(a_resource->GetData());
    m_custom.m_entry->m_weight = 1.0f;
    m_custom.m_entry->m_blendInTime = 0.25f;
    m_custom.m_entry->m_blendOutTime = 0.25f;
}

// 0x8001D81C
void AnimController::ApplyEntry(AnimControllerEntry* a_entry, IAnimate* a_animate) {
    if (a_entry->m_weight > -0.01f) {
        if (a_entry->m_blend == 0) {
            // Start it
            if (a_entry->m_anim == 0) {
                return;
            }
            a_entry->m_blend = a_animate->PlayAnimation(a_entry->m_anim, -1, 1);
            if (a_entry->m_blend != 0) {
                a_entry->m_blend->m_targetWeight = Clamp(a_entry->m_weight, g_minAnimWeight, g_maxAnimWeight);
                a_entry->m_blend->m_flags = a_entry->m_flags;
                a_entry->m_blend->m_blendInTime = a_entry->m_blendInTime;
                a_entry->m_blend->m_speed = m_playSpeed;
                if (a_entry->m_blendOutTime > 0.0f) {
                    a_entry->m_blend->m_blendOutTime = a_entry->m_blendOutTime;
                }
                if (a_entry->m_syncWith != 0) {
                    // In step with the one it's fading with
                    if (a_entry->m_syncWith->m_blend != 0) {
                        a_entry->m_blend->SetPhase(a_entry->m_syncWith->m_blend->GetPhase());
                    }
                } else {
                    a_entry->m_blend->SetPhase(0.0f);
                }
            } else {
                a_entry->m_blend = 0;
            }
        } else {
            a_entry->m_blend->m_targetWeight = Clamp(a_entry->m_weight, g_minAnimWeight, g_maxAnimWeight);
            if (a_entry->m_syncWith != 0 && a_entry->m_syncWith->m_blend != 0) {
                a_entry->m_blend->SetPhase(a_entry->m_syncWith->m_blend->GetPhase());
            }
        }
    } else {
        // Fade it out
        if (a_entry->m_blend != 0) {
            a_entry->m_fadingOut = a_entry->m_blend;
            a_entry->m_blend->m_blendOutTime = a_entry->m_fadeOutTime;
        }
        a_entry->m_blend = 0;
    }
}

static inline AnimController* GetController(IAnimate* a_animate) {
    return a_animate->m_controller;
}

// 0x8001DA18
int gmfAnimControllerPlayCustomAnim(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    AnimController* controller;
    if (object != 0) {
        IAnimate* animate = object->m_animate;
        if (animate != 0) {
            controller = GetController(animate);
            if (controller != 0) {
                GM_CHECK_STRING_PARAM(name, 0);
                if (controller->m_custom.m_entry != 0) {
                    return GM_EXCEPTION;
                }
                ResourceFile* resource = FindResource(name);
                if (resource != 0) {
                    controller->MakeCustomAnim(resource);
                    if (controller->m_custom.m_entry->m_anim != 0) {
                        controller->m_custom.m_entry->m_anim->m_boneMask = BONE_SET_UNK20;
                        controller->m_custom.m_entry->m_flags = ANIM_BLEND_OUT_AFTER;
                        controller->ApplyEntry(controller->m_custom.m_entry, animate);
                        controller->BeginUpdate(animate);
                        controller->EndUpdate();
                    } else {
                        //! @bug: a resource with no animation leaves the entry in place: the controller's own
                        //! animations stay off and every later custom one fails. Doesn't happen in the game: every
                        //! animation the scripts play this way is on the disc
#if FIX_BUGS
                        delete controller->m_custom.m_entry;
                        controller->m_custom.m_entry = 0;
#endif
                        return GM_EXCEPTION;
                    }
                    a_thread->PushUser(controller->m_custom.m_done.GetUserObject());
                    return GM_OK;
                }
                return GM_EXCEPTION;
            }
            return GM_EXCEPTION;
        }
        return GM_EXCEPTION;
    }
    return GM_EXCEPTION;
}

// 0x8001DE64
int gmfAnimControllerStopCustomAnim(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0) {
        IAnimate* animate = object->m_animate;
        if (animate != 0) {
            AnimController* controller = GetController(animate);
            if (controller != 0) {
                if (controller->m_custom.m_entry != 0 && controller->m_custom.m_entry->m_blend != 0) {
                    controller->m_custom.m_entry->m_blend->SetPhase(1.0f);
                }
                return GM_OK;
            }
            return GM_EXCEPTION;
        }
        return GM_EXCEPTION;
    }
    return GM_EXCEPTION;
}

// 0x8001DEF4
int gmfAnimControllerCustomAnimPlaying(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0) {
        IAnimate* animate = object->m_animate;
        if (animate != 0) {
            AnimController* controller = GetController(animate);
            if (controller != 0 && controller->m_custom.m_entry != 0 && controller->m_custom.m_entry->m_blend != 0) {
                a_thread->PushInt(1);
            }
        }
    }
    return GM_OK;
}

// 0x8001DF7C
int gmfAnimControllerSetPlaySpeed(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0) {
        IAnimate* animate = object->m_animate;
        if (animate != 0) {
            AnimController* controller = GetController(animate);
            if (controller != 0) {
                GM_CHECK_FLOAT_PARAM(speed, 0);
                controller->SetPlaySpeed(speed);
                return GM_OK;
            }
            return GM_EXCEPTION;
        }
        return GM_EXCEPTION;
    }
    return GM_EXCEPTION;
}

// 0x8001E094
int gmfAnimControllerEnable(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0) {
        IAnimate* animate = object->m_animate;
        if (animate != 0) {
            AnimController* controller = GetController(animate);
            if (controller != 0) {
                GM_CHECK_INT_PARAM(enable, 0);
                if (enable != 0) {
                    controller->m_enabled = true;
                } else {
                    controller->m_enabled = false;
                }
                return GM_OK;
            }
            return GM_EXCEPTION;
        }
        return GM_EXCEPTION;
    }
    return GM_EXCEPTION;
}

// 0x8001E12C
int gmfAnimControllerGetMotionSpeed(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0) {
        IAnimate* animate = object->m_animate;
        if (animate != 0) {
            AnimController* controller = GetController(animate);
            if (controller != 0) {
                GM_CHECK_STRING_PARAM(name, 0);
                float speed = 0.0f;
                for (unsigned int i = 0; i < controller->m_entries.m_size; i++) {
                    AnimControllerEntry* entry = controller->m_entries.m_data[i];
                    if (stricmp(name, entry->m_name.m_chars) == 0) {
                        if (entry->m_anim != 0) {
                            speed = entry->m_anim->m_motionSpeed;
                        }
                        break;
                    }
                }
                a_thread->PushFloat(speed);
                return GM_OK;
            }
            return GM_EXCEPTION;
        }
        return GM_EXCEPTION;
    }
    return GM_EXCEPTION;
}

gmFunctionEntry s_animControllerLib[] = {
    {"AnimControllerPlayCustomAnim", gmfAnimControllerPlayCustomAnim},
    {"AnimControllerStopCustomAnim", gmfAnimControllerStopCustomAnim},
    {"AnimControllerCustomAnimPlaying", gmfAnimControllerCustomAnimPlaying},
    {"AnimControllerSetPlaySpeed", gmfAnimControllerSetPlaySpeed},
    {"AnimControllerEnable", gmfAnimControllerEnable},
    {"AnimControllerGetMotionSpeed", gmfAnimControllerGetMotionSpeed},
};

// 0x8001E264
void BindAnimControllerLib(gmMachine* a_machine, gmType a_type) {
    a_machine->RegisterTypeLibrary(a_type, s_animControllerLib, ARRAY_SIZE(s_animControllerLib));
}
