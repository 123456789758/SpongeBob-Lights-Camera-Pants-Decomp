// The file name is made up (the original's isn't known).
// An animation playing in a blender (AnimBlender.cpp): its own interpolator, its time (stepped on
// by its speed, looping or not, forwards or backwards), its weight (faded in and out at the ends),
// the events it passes, and its handle in the scripts. AnimInstance is a real name (a script type);
// the other names are made up.
#include "engine/animation/AnimBlender.h"
#include "gmMachine.h"
#include "gmUserObject.h"
#include <math.h>

// The scripts' machine, and the type of a playing animation in it
extern gmMachine* g_scriptMachine;
extern gmType GM_ANIMINSTANCE;
// Set while an interpolator's animation is being set
extern int g_rwMemoryFlags;

#pragma explicit_zero_data on
float g_minAnimTime = 0.0f;
#pragma explicit_zero_data off

// 0x8001E37C
bool AnimInstance::Init(AnimClip* a_clip, int a_unused) {
    m_flags = 0;
    m_time = 0.0f;
    m_lastTime = 0.0f;
    m_jumpTime = 0.0f;
    m_speed = 1.0f;
    m_blendInTime = 0.0f;
    m_blendOutTime = 0.0f;
    m_weight = 0.0f;
    m_targetWeight = 0.0f;
    m_anim = 0;
    m_userObject = 0;
    int numNodes = fn_8037CE58(a_clip->m_rtAnim);
    m_interpolator = RtAnimInterpolatorCreate(numNodes, a_clip->m_rtAnim->interpInfo->interpKeyFrameSize);
    g_rwMemoryFlags = 1;
    fn_8037CF68(m_interpolator, a_clip->m_rtAnim);
    g_rwMemoryFlags = 0;
    RtAnimInterpolatorSetCurrentTime(m_interpolator, 0.0f);
    m_anim = a_clip;
    m_anim->m_refCount++;
    return true;
}

// 0x8001E444
void AnimInstance::Release() {
    SignalScripts();
    if (m_userObject != 0) {
        m_userObject->m_user = 0;
        m_userObject = 0;
    }
    if (m_interpolator != 0) {
        RtAnimInterpolatorDestroy(m_interpolator);
        m_interpolator = 0;
    }
    if (m_anim != 0) {
        ReleaseAnimClip(m_anim);
        m_anim = 0;
    }
}

// 0x8001E4B8
bool AnimInstance::Update(float a_dt) {
    m_lastTime = m_time;
    if (m_flags & ANIM_PAUSED) {
        return true;
    }
    if (m_flags & ANIM_JUMP) {
        // Jump to the time set
        m_time = m_jumpTime;
        m_flags &= ~ANIM_JUMP;
    } else if (m_flags & ANIM_REVERSE) {
        m_time -= a_dt * m_speed;
    } else {
        m_time += a_dt * m_speed;
    }
    if (m_flags & ANIM_CYCLE) {
        // Looping: wrap round, and fade in (or out) over the fade times
        if (m_time < 0.0f) {
            m_time = fmod(m_time, m_anim->m_duration);
            m_time += m_anim->m_duration;
        } else if (m_time >= m_anim->m_duration) {
            m_time = fmod(m_time, m_anim->m_duration);
        }
        if (m_blendInTime > 0.0f && m_weight < m_targetWeight) {
            m_weight += a_dt * m_targetWeight / m_blendInTime;
            if (m_weight >= m_targetWeight) {
                m_weight = m_targetWeight;
                m_blendInTime = 0.0f;
            }
        } else if (m_blendOutTime > 0.0f && m_weight > 0.0f) {
            m_weight -= a_dt * m_targetWeight / m_blendOutTime;
            if (m_weight <= 0.0f) {
                m_weight = 0.0f;
                return false;
            }
        } else {
            m_weight = m_targetWeight;
        }
    } else {
        // Playing once: fade in at the start and out at the end (or hold the end)
        bool playing = false;
        float length = m_anim->m_duration;
        if (m_flags & ANIM_REVERSE) {
            if (m_time > length - m_blendInTime) {
                playing = true;
                m_weight = m_targetWeight * ((length - m_time) / m_blendInTime);
            } else if (m_flags & ANIM_BLEND_OUT_AFTER) {
                if (m_time >= 0.0f) {
                    playing = true;
                    m_weight = m_targetWeight;
                } else if (m_time > -m_blendOutTime) {
                    playing = true;
                    m_weight = m_targetWeight * (1.0f - -m_time / m_blendOutTime);
                }
            } else if (m_time >= m_blendOutTime) {
                playing = true;
                m_weight = m_targetWeight;
            } else if (m_time > 0.0f) {
                playing = true;
                m_weight = m_targetWeight * (m_time / m_blendOutTime);
            }
        } else {
            if (m_time < m_blendInTime) {
                playing = true;
                m_weight = m_targetWeight * (m_time / m_blendInTime);
            } else if (m_flags & ANIM_BLEND_OUT_AFTER) {
                if (m_time <= length) {
                    playing = true;
                    m_weight = m_targetWeight;
                } else if (m_time < length + m_blendOutTime) {
                    playing = true;
                    m_weight = m_targetWeight * (1.0f - (m_time - length) / m_blendOutTime);
                }
            } else if (m_time <= length - m_blendOutTime) {
                playing = true;
                m_weight = m_targetWeight;
            } else if (m_time < length) {
                playing = true;
                m_weight = m_targetWeight * ((length - m_time) / m_blendOutTime);
            }
        }
        if (!playing) {
            m_weight = 0.0f;
            return false;
        }
    }
    return true;
}

// 0x8001E830
bool AnimInstance::UpdateInterpolator() {
    float delta = Clamp(m_time, g_minAnimTime, m_anim->m_duration) - m_interpolator->currentTime;
    if (delta != 0.0f) {
        if (delta > 0.0f) {
            RtAnimInterpolatorAddAnimTime(m_interpolator, delta);
        } else {
            RtAnimInterpolatorSubAnimTime(m_interpolator, -delta);
        }
    }
    // Keep the root where it is, and the next frame along the axes it doesn't move on
    RpHAnimInterpFrame* root = (RpHAnimInterpFrame*)m_interpolator->GetFrame(0);
    root->translationX = 0.0f;
    root->translationY = 0.0f;
    root->translationZ = 0.0f;
    if (m_anim->m_numNodes < 1) {
        return true;
    }
    RpHAnimInterpFrame* frame = (RpHAnimInterpFrame*)m_interpolator->GetFrame(1);
    if (m_flags & ANIM_NO_ROOT_X) {
        frame->translationX = 0.0f;
    }
    if (m_flags & ANIM_NO_ROOT_Y) {
        frame->translationY = 0.0f;
    }
    if (m_flags & ANIM_NO_ROOT_Z) {
        frame->translationZ = 0.0f;
    }
    return true;
}

// 0x8001E928
void AnimInstance::SetMotionSpeed(float a_speed) {
    if (m_anim->m_motionSpeed > 0.0f) {
        m_speed = a_speed / m_anim->m_motionSpeed;
    } else {
        m_speed = 0.0f;
    }
}

// 0x8001E950
gmUserObject* AnimInstance::GetUserObject() {
    if (m_userObject != 0) {
        return m_userObject;
    }
    m_userObject = g_scriptMachine->AllocUserObject(this, GM_ANIMINSTANCE);
    return m_userObject;
}

// 0x8001E9A0
void AnimInstance::SignalScripts() {
    if (m_userObject != 0) {
        gmVariable handle(GM_ANIMINSTANCE, (gmptr)m_userObject);
        g_scriptMachine->Signal(handle, 0, 0);
    }
}

// 0x8001E9E8
bool AnimInstance::SendEvents(void (*a_callback)(const char* event, void* data), void* a_data) {
    if (m_flags & ANIM_NO_EVENTS) {
        return true;
    }
    if (m_lastTime == m_time) {
        return true;
    }
    if (m_flags & ANIM_CYCLE) {
        if (m_flags & ANIM_REVERSE) {
            if (m_time > m_lastTime) {
                // Wrapped round backwards
                SendEventsBetween(0.0f, m_lastTime, a_callback, a_data);
                SendEventsBetween(m_time, m_anim->m_duration, a_callback, a_data);
            } else {
                SendEventsBetween(m_time, m_lastTime, a_callback, a_data);
            }
        } else if (m_time < m_lastTime) {
            // Wrapped round
            SendEventsBetween(m_lastTime, m_anim->m_duration, a_callback, a_data);
            SendEventsBetween(0.0f, m_time, a_callback, a_data);
        } else {
            SendEventsBetween(m_lastTime, m_time, a_callback, a_data);
        }
    } else if (m_flags & ANIM_REVERSE) {
        SendEventsBetween(m_time, m_lastTime, a_callback, a_data);
    } else {
        SendEventsBetween(m_lastTime, m_time, a_callback, a_data);
    }
    return true;
}

// 0x8001EB08
bool AnimInstance::SendEventsBetween(float a_from, float a_to, void (*a_callback)(const char* event, void* data),
                                     void* a_data) {
    bool any = false;
    for (unsigned int i = 0; i < m_anim->m_events.m_size; i++) {
        AnimEvent* event = &m_anim->m_events.m_data[i];
        if (event->m_time >= a_from && event->m_time < a_to) {
            any = true;
            if (a_callback != 0) {
                a_callback(event->m_name.m_chars, a_data);
            }
        }
    }
    return any;
}
