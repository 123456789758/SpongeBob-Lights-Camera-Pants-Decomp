// The file name is made up (the original's isn't known).
// IThinkPlayer, the base of the player-like characters' behaviour parts: animation setup,
// invincibility blinking, interaction highlights, difficulty curves, steering round obstacles,
// toon effects, moves between two places and the script functions.
// The script functions' and events' names are real (the gmf prefix is made up); the other names
// are made up, and unknown things keep their address names.
#include "game/players/IThinkPlayer.h"
#include "game/system/SBLevel.h"
#include "game/util/ObjectUtil.h"
#include "engine/math/Vector3Normalize.h"
#include "engine/system/GameLoop.h"
#include "engine/camera/Camera.h"
#include "engine/input/Gamepad.h"
#include "engine/objects/parts/IMoveBiPed.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/objects/parts/Module.h"
#include "engine/objects/parts/IAware.h"
#include "engine/physics/CollisionWorld.h"
#include "engine/objects/parts/ICollide.h"
#include "engine/objects/parts/IMoveFrame.h"
#include "engine/objects/parts/IRenderPart.h"
#include "engine/rendering/RenderSystem.h"
#include "engine/world/Zone.h"
#include "engine/memory/EngineHeap.h"
#include "engine/math/MatrixUtil.h"
#include "engine/files/CodeModule.h"
#include "game/rendering/Viewport.h"
#include "engine/macros.h"
#include "gmCallScript.h"
#include "gmThread.h"
#include "gmMachine.h"
#include "engine/objects/parts/MoveHelpers.h"
#include "engine/math/MatrixHelpers.h"
#include "engine/math/VectorSet.h"
#include <math.h>
#include <new>
#include <stdlib.h>
#include <string.h>

extern "C" {
RwMatrixTag* RwMatrixOptimize(RwMatrixTag* m, const void* tolerance);
}

// The property giving where a level starts its players
extern const char* const g_startPosProperty = "m_startPos";

// The animation events that start toon effects (the names are real)
extern const char g_attachedToonEvent[] = "AutoToonEffectAttach(";
extern const char g_placedToonEvent[] = "AutoToonEffectNonAttached(";
extern const char g_scriptToonEvent[] = "ToonEffect(";

static const unsigned int s_scriptToonEventLength = strlen(g_scriptToonEvent);

inline Vector3::Vector3() {}

// 0x800BE874
IThinkPlayer::IThinkPlayer()
    : IThink(0, UPDATE_ALWAYS, 0), m_invincibleElapsed(0.0f), unk2C(0.0f), m_invincibleTime(0.0f),
      m_toonEffectLists(8) {
    m_highlightRange = 1.0f;
    m_interactRange = 1.0f;
    m_scanCount = 0;
    m_canInteract = true;
    m_padIndex = -1;
    m_viewIndex = -1;
    for (int i = 0; i < ARRAY_SIZE(m_curves); i++) {
        m_curves[i] = 0;
        m_curveDifficulty[i] = -1.0f;
        m_curveValues[i] = 0.0f;
    }
    // The probes look all round it
    float angle = 0.0f;
    for (int i = 0; i < ARRAY_SIZE(m_probes); i++) {
        float dirX = sinf(angle);
        float dirZ = cosf(angle);
        m_probes[i].m_dirX = dirX;
        m_probes[i].m_dirY = 0.0f;
        m_probes[i].m_dirZ = dirZ;
        angle += 0.3926991f;
    }
    m_textureSuffix = "";
    m_appendSuffixInitial = false;
    m_isReadingToonEvents = false;
    m_isInPlayerList = false;
}

// 0x800BEB04
IThinkPlayer::~IThinkPlayer() {
    SBLevel* world = static_cast<SBLevel*>(GetPlayerObject()->m_world);
    if (m_isInPlayerList) {
        world->RemovePlayerObject(GetPlayerObject());
        m_isInPlayerList = false;
    }
}

// 0x800BEBE8
// Sets it up from its data
void IThinkPlayer::SetUp(IThinkPlayerData* a_data, bool a_attach) {
    SetUpAnimations();
    SBLevel* level = static_cast<SBLevel*>(GetPlayerObject()->m_world);
    if (a_attach) {
        m_isInPlayerList = true;
        level->AddPlayerObject(GetPlayerObject());
    }
    if (GetMover() != 0) {
        if (GetMover()->GetType() == 3) {
            GetMover()->SetScriptFlags(MOVE_OPT_DIRECTION | MOVE_OPT_TOP_SPEED);
            m_topSpeed = GetMover()->GetTopSpeed();
            GetMover()->SetTopSpeed(0.0f);
        } else {
            GetMover()->GetType();
        }
    }
    memcpy(&m_animSetName, &a_data->m_animSetName, sizeof(m_animSetName));
    m_highlightRange = a_data->m_highlightRange;
    m_interactRange = a_data->m_interactRange;
    m_padIndex = a_data->m_padIndex;
    if (m_padIndex >= 0) {
        Gamepad* pad = g_input->GetPad(m_padIndex, INPUT_GAME);
        if (pad != 0) {
            pad->ResetCursorSpeed();
        }
    }
    m_viewIndex = a_data->m_viewIndex;
    m_difficulty = a_data->m_difficulty;
    m_invincibleTimeMin = a_data->m_invincibleTimeMin;
    m_invincibleTimeMax = a_data->m_invincibleTimeMax;
    m_blinkPeriod = a_data->m_blinkPeriod;
    m_soundPrefix = a_data->m_soundPrefix;
    if (GetPlayerObject()->m_world->m_data != 0) {
        for (int i = 0; i < ARRAY_SIZE(m_curves); i++) {
            if (a_data->m_curveNames[i] != 0) {
                m_curves[i] = (Curve*)FindSymbolAddress(a_data->m_curveNames[i]);
            }
        }
    }
    m_steer.m_probeRange = a_data->m_probeRange;
    m_steer.m_probeRadius = a_data->m_probeRadius;
    m_textureSuffix = a_data->m_textureSuffix;
    m_appendSuffixInitial = a_data->m_appendSuffixInitial != 0;
    BindPlayerLib(g_scriptMachine);
}

// 0x800BEDDC
void IThinkPlayer::Release() {
    this->~IThinkPlayer();
    MemFree(this);
}

// 0x800BEE20
void IThinkPlayer::Update(float a_dt) {
    if (GetPlayerObject()->m_aware != 0) {
        GetPlayerObject()->m_aware->QueueLook(true);
    }
    UpdateBlink(true, a_dt);
}

// 0x800BEE7C
void IThinkPlayer::UpdateBlink(bool a_wholeObject, float a_dt) {
    m_invincibleElapsed += a_dt;
    if (!IsInvincibilityOver()) {
        float period = m_blinkPeriod;
        float time = fmod(GetInvincibleTimeLeft(), period);
        if (time > 0.5f * m_blinkPeriod) {
            if (a_wholeObject) {
                GetPlayerObject()->SetRenderEnabled(false);
            } else if (GetPlayerObject()->m_render != 0) {
                GetPlayerObject()->m_render->Enable(false);
            }
        } else {
            if (a_wholeObject) {
                GetPlayerObject()->SetRenderEnabled(true);
            } else if (GetPlayerObject()->m_render != 0) {
                GetPlayerObject()->m_render->Enable(true);
            }
        }
    } else {
        if (a_wholeObject) {
            GetPlayerObject()->SetRenderEnabled(true);
        } else if (GetPlayerObject()->m_render != 0) {
            GetPlayerObject()->m_render->Enable(true);
        }
    }
}

// 0x800BEFD8
// Gives the animation part the controller
bool IThinkPlayer::Activate() {
    if (GetPlayerObject()->m_animate != 0) {
        GetPlayerObject()->m_animate->m_controller = &m_animController;
    }
    return true;
}

// 0x800BEFF8
void IThinkPlayer::Deactivate() {
}

// One of the nearest things seen
struct NearTarget {
    /* 0x00 */ GameObject* m_object;
    /* 0x04 */ float m_distance;
};

// For objects that follow key frames
static inline void SetPathSpeed(GameObject* a_object, float a_speed) {
    if (a_object->m_move != 0 && a_object->m_move->GetType() == 2) {
        static_cast<IMoveFrame*>(a_object->m_move)->SetSpeed(a_speed);
    }
}

// Shows and animates a highlight object, or hides and stops it
static inline void SetLit(GameObject* a_object, bool a_lit) {
    if (a_object != 0 && a_object->m_render != 0) {
        a_object->m_render->Enable(a_lit);
    }
    if (a_object != 0) {
        SetPathSpeed(a_object, a_lit ? 0.5f : 0.0f);
    }
}

// Sets the model to the first of the two icons the object has
static inline void SetInteractIcon(GameObject* a_object, const char* a_interact, const char* a_invent) {
    if (a_object->m_render != 0 && a_object->m_isLoaded) {
        void* icon = a_object->FindResourceData(a_interact);
        if (icon != 0) {
            a_object->m_render->SetModel(icon);
        } else {
            icon = a_object->FindResourceData(a_invent);
            if (icon != 0) {
                a_object->m_render->SetModel(icon);
            }
        }
    }
}

static inline IAwareSeenList* GetSeen(IAware* a_awareness) {
    return a_awareness->m_seenList;
}

// 0x800BEFFC
// The 3 nearest things its awareness part sees fade in as highlights (and out once they aren't
// near), and the nearest one in reach gets the interaction icon
int IThinkPlayer::UpdateInteractTarget(float a_dt) {
    IAware* awareness = GetPlayerObject()->m_aware;
    if (awareness != 0 && m_canInteract) {
        GameObject* target = 0;
        IAwareSeenList* seen = GetSeen(awareness);
        float targetDist = m_highlightRange;
        GameObject* previous = GetObject(m_interactTarget);
        m_scanCount++;

        // The nearest ones, nearest first
        NearTarget near[4];
        int count = 0;
        if (seen != 0) {
            for (unsigned int i = 0; i < seen->m_seen.m_size; i++) {
                const IAwareSeen& sighting = seen->m_seen[i];
                if (sighting.m_group == AWARE_INTERACTABLE && sighting.m_distance < m_highlightRange) {
                    GameObject* object = LookUpHandle(sighting.m_object);
                    if (object != 0) {
                        int slot;
                        for (slot = count - 1; slot >= 0; slot--) {
                            if (near[slot].m_distance < sighting.m_distance) {
                                break;
                            }
                        }
                        slot++;
                        if (slot < 3) {
                            for (int j = count; j > slot; j--) {
                                near[j] = near[j - 1];
                            }
                            near[slot].m_distance = sighting.m_distance;
                            near[slot].m_object = object;
                            if (count < 3) {
                                count++;
                            }
                        }
                    }
                }
            }
            if (count != 0) {
                target = near[0].m_object;
                targetDist = near[0].m_distance;
            }
        }

        // Starts lighting up the new ones
        for (int i = 0; i < count; i++) {
            GameObject* object = near[i].m_object;
            unsigned int slot = -1;
            for (unsigned int j = 0; j < m_highlighted.m_size; j++) {
                if (m_highlighted[j].m_object == object->m_handle) {
                    slot = j;
                    break;
                }
            }
            if (slot != -1) {
                m_highlighted[slot].m_scan = m_scanCount;
            } else {
                IThinkPlayerAttached& highlight = m_highlighted.AddNew();
                highlight.m_object = object->m_handle;
                highlight.m_scan = m_scanCount;
                highlight.m_fade = 0.0f;
                SetLit(object, true);
            }
        }

        // Fades them in and out
        float step = 5.0f * a_dt;
        for (unsigned int i = 0; i < m_highlighted.m_size;) {
            bool tint = false;
            bool on = false;
            GameObject* object = GetObject(m_highlighted[i].m_object);
            float fade = 0.0f;
            if (m_scanCount != m_highlighted[i].m_scan) {
                m_highlighted[i].m_fade -= step;
                if (m_highlighted[i].m_fade <= 0.0f) {
                    if (object != 0) {
                        SetLit(object, false);
                    }
                    m_highlighted.RemoveAt(i);
                } else {
                    fade = m_highlighted[i].m_fade;
                    tint = true;
                    on = true;
                    i++;
                }
            } else {
                if (m_highlighted[i].m_fade < 1.0f) {
                    m_highlighted[i].m_fade += step;
                    tint = true;
                    if (m_highlighted[i].m_fade >= 1.0f) {
                        m_highlighted[i].m_fade = 1.0f;
                        on = false;
                    } else {
                        on = true;
                        fade = m_highlighted[i].m_fade;
                    }
                }
                i++;
            }
            if (object != 0 && object->m_render != 0 && tint) {
                unsigned char rgba[4];
                rgba[0] = rgba[1] = rgba[2] = 255;
                rgba[3] = 255.0f * fade;
                object->m_render->SetTint(on, rgba);
            }
        }

        if (target != 0 && targetDist > m_interactRange) {
            target = 0;
        }
        if (target != previous) {
            if (previous != 0) {
                SetPathSpeed(previous, 0.5f);
                SetInteractIcon(previous, "obj_0000_interact_icon_off.rws", "obj_0000_invent_icon_off.rws");
                m_interactTarget.m_value = 0;
            }
            if (target != 0) {
                SetPathSpeed(target, 1.0f);
                SetInteractIcon(target, "obj_0000_interact_icon.rws", "obj_0000_invent_icon.rws");
                m_interactTarget = target;
            }
        }
    }
    return 1;
}

// 0x800BF79C
static void NameAnimationsCallback(void* a_data) {
    static_cast<IThinkPlayer*>(a_data)->NameAnimations();
}

// 0x800BF7C8
static void AnimationEventCallback(void* a_data, AnimControllerEntry* a_anim, const char* a_event) {
    static_cast<IThinkPlayer*>(a_data)->OnAnimationEvent(a_anim, a_event);
}

// 0x800BF7F4
// Sets up the animation controller
void IThinkPlayer::SetUpAnimations() {
    m_animController.SetBlendTimes(GetBlendInTime(), GetBlendOutTime());
    m_animController.m_owner = reinterpret_cast<AnimControllerOwner*>(this);
    m_animController.m_setupCallback = NameAnimationsCallback;
    m_animController.m_eventCallback = AnimationEventCallback;
    int count = 0;
    AnimControllerEntry* anims = GetAnimations(&count);
    for (int i = 0; i < count; i++) {
        m_animController.AddEntry(&anims[i]);
    }
    m_animController.Reset();
}

// 0x800BF8D8
void IThinkPlayer::UpdateTopSpeed(AnimControllerEntry* a_anim) {
    if (a_anim->m_anim != 0) {
        IMove* mover = GetPlayerObject()->m_move;
        if (mover != 0 && mover->GetType() == 3) {
            float speed = a_anim->m_anim != 0 ? a_anim->m_anim->m_motionSpeed : 0.0f;
            if (speed > m_topSpeed) {
                m_topSpeed = speed;
            }
        }
    }
}

// 0x800BF968
float IThinkPlayer::GetCurveValue(int a_curve, bool a_half, float a_difficulty) {
    if (a_curve < 0 || a_curve >= 5) {
        return 0.0f;
    }
    float value = 0.0f;
    if (a_difficulty > 0.99f) {
        a_difficulty = 0.99f;
    }
    if (fabsf(a_difficulty - m_curveDifficulty[a_curve]) < 0.000001f) {
        return m_curveValues[a_curve];
    }
    m_curveDifficulty[a_curve] = a_difficulty;
    if (m_curves[a_curve] != 0) {
        value = m_curves[a_curve]->GetValue(a_difficulty);
    }
    if (a_half) {
        value = 0.5f * (1.0f + value);
    }
    m_curveValues[a_curve] = value;
    return value;
}

// ObjectWorld.h's GetCollisionWorld changes the code here
static inline CollisionWorld* CollisionWorldOf(GameObject* a_object) {
    return a_object->m_world->m_collisionWorld;
}

static inline int CollisionMaskOf(const CollisionObject* a_object) {
    return a_object->m_blockMask;
}

// 0x800BFA38
// Casts the probes around it. If any hits something, it heads along the clear one closest to its
// target (or if none is clear, the one that gets furthest), easing into it unless a_dt is negative
void IThinkPlayer::SteerAroundWalls(IMoveBiPed* a_mover, bool a_avoidPlayers, float a_dt) {
    if (!(a_mover->GetFlags() & MOVE_STATE_TO_TARGET)) {
        return;
    }
    if (a_dt >= 0.0f && m_steer.m_easeTime >= 0.0f) {
        m_steer.m_easeTime -= a_dt;
    }
    CollisionWorld* world = CollisionWorldOf(GetPlayerObject());
    if (world == 0) {
        return;
    }
    CollisionHit hit;
    Matrix matrix = GetPlayerObject()->m_frame->modelling;
    Vector3 pos(matrix.pos);
    float room = m_steer.m_probeRange - m_steer.m_probeRadius;
    Vector3 dir = a_mover->GetWorldTarget();
    dir -= pos;
    float length = sqrtf(dir.LengthSquared());
    if (length - m_steer.m_probeRadius < room) {
        room = length - m_steer.m_probeRadius;
    }
    if (room <= 0.0f) {
        return;
    }
    Normalize(dir);
    int i;
    for (i = 0; i < ARRAY_SIZE(m_probes); i++) {
        m_probes[i].m_isClear = true;
        Vector3 way;
        m_probes[i].GetDirection(&way);
        m_probes[i].m_dot = Dot(way, dir);
        m_probes[i].m_clearDistance = room;
    }

    // Its own collision object is left out while the probes are cast
    CollisionObject* body = GetPlayerObject()->m_collide->m_object;
    int mask = CollisionMaskOf(body);
    body->m_blockMask = 0;
    Array<CollisionObject*> obstacles;
    bool allClear = true;
    bool allBlocked = true;
    if (a_avoidPlayers) {
        GetOtherPlayersCollisions(&obstacles, GetPlayerObject()->m_handle);
    }
    for (i = 0; i < ARRAY_SIZE(m_probes); i++) {
        Vector3 from(pos);
        from.y += 0.3f;
        Vector3 to;
        m_probes[i].GetDirection(&to);
        to *= room;
        to += from;
        from.y += m_steer.m_probeRadius;
        to.y += m_steer.m_probeRadius;
        bool blocked;
        if (a_avoidPlayers) {
            blocked = world->CastSphereAgainst(m_steer.m_probeRadius, &from, &to, &hit, &obstacles);
        } else {
            blocked = world->CastSphere(m_steer.m_probeRadius, &from, &to, &hit, GROUP_OBJECT | GROUP_PLAYER,
                                        (unsigned int)GetPlayerObject()->m_zones[0]);
        }
        if (blocked && fabsf(hit.m_normal.y) < 0.5f) {
            m_probes[i].m_isClear = false;
            from -= hit.m_point;
            m_probes[i].m_clearDistance = sqrtf(from.LengthSquared());
        }
        allClear &= m_probes[i].m_isClear;
        allBlocked &= !m_probes[i].m_isClear;
    }
    GetPlayerObject()->m_collide->m_object->m_blockMask = mask;

    if (allClear) {
        // It heads back to the target it was given
        if (a_dt >= 0.0f && m_steer.m_easeTime > 0.0f) {
            Vector3 target;
            AssignVector(target, a_mover->GetWorldTarget());
            m_steer.m_savedTarget = target;
            m_steer.m_hasSavedTarget = true;
            Vector3 step = target - m_steer.m_easedTarget;
            step *= 2.0f * a_dt;
            step += m_steer.m_easedTarget;
            a_mover->SetWorldTarget(&step);
            m_steer.m_easedTarget = step;
        }
        return;
    }

    int best = -1;
    if (allBlocked) {
        float bestDist = -1.0f;
        for (i = 0; i < ARRAY_SIZE(m_probes); i++) {
            if (m_probes[i].m_clearDistance > bestDist) {
                best = i;
                bestDist = m_probes[i].m_clearDistance;
            }
        }
    } else {
        float bestDot = -1.5f;
        for (i = 0; i < ARRAY_SIZE(m_probes); i++) {
            if (m_probes[i].m_isClear && m_probes[i].m_dot > bestDot) {
                best = i;
                bestDot = m_probes[i].m_dot;
            }
        }
    }
    if (best >= 0) {
        Vector3 way;
        m_probes[best].GetDirection(&way);
        way *= 2.0f * m_steer.m_probeRange;
        way += pos;
        m_steer.m_savedTarget = a_mover->GetWorldTarget();
        m_steer.m_hasSavedTarget = true;
        if (a_dt >= 0.0f) {
            if (m_steer.m_easeTime <= 0.0f) {
                m_steer.m_easedTarget = m_steer.m_savedTarget;
            }
            m_steer.m_easeTime = 0.5f;
            Vector3 step = way - m_steer.m_easedTarget;
            step *= 2.0f * a_dt;
            step += m_steer.m_easedTarget;
            a_mover->SetWorldTarget(&step);
            m_steer.m_easedTarget = step;
        } else {
            a_mover->SetWorldTarget(&way);
        }
    }
}

// 0x800C0580
void IThinkPlayer::RestoreTarget(IMoveBiPed* a_mover) {
    if (m_steer.m_hasSavedTarget) {
        a_mover->SetTarget(&m_steer.m_savedTarget);
        m_steer.m_hasSavedTarget = false;
    }
}

// 0x800C05D4
// Keeps a toon effect event for the next update, or passes a ToonEffect() one to the script
void IThinkPlayer::OnAnimationEvent(AnimControllerEntry* a_anim, const char* a_event) {
    if (a_event != 0) {
        if (strstr(a_event, g_attachedToonEvent) == a_event) {
            m_attachedToonEvent = a_event;
            return;
        }
        if (strstr(a_event, g_placedToonEvent) == a_event) {
            m_placedToonEvents.Add(String(a_event));
            return;
        }
        if (a_event == strstr(a_event, g_scriptToonEvent)) {
            char* end = strchr(&a_event[s_scriptToonEventLength], ')');
            if (end != 0) {
                IScript* script = GetPlayerObject()->m_script;
                const char* arg = &a_event[s_scriptToonEventLength];
                *end = 0;
                if (script != 0) {
                    if (gmCallScript::BeginObject("OnToonEvent", &script->m_table,
                                                  script->GetUserObject(), true)) {
                        gmCallScript::Thread()->m_user = (int)GetPlayerObject();
                        gmCallScript::AddParamString(arg);
                        gmCallScript::End();
                    }
                }
                *end = ')';
            }
        }
    }
}

// 0x800C092C
void IThinkPlayer::StartToonEffects(String a_name, int a_pos, bool a_attach) {
    RandomToonEffects* found = m_toonEffectLists.Find(a_name);
    if (found != 0) {
        PlayRandomEffect(found);
        return;
    }
    RandomToonEffects list;
    while (a_pos < a_name.Length()) {
        ToonEffectChoice choice;
        if (ReadToonEffectChoice(a_name, &a_pos, &choice)) {
            list.Add(choice);
        } else {
            return;
        }
    }
    list.m_totalWeight = list.GetTotalWeight();
    list.m_isAttached = a_attach;
    m_toonEffectLists.Insert(a_name, list);
    PlayRandomEffect(&list);
}

// 0x800C0C10
bool ReadToonEffectChoice(String& a_text, int* a_pos, ToonEffectChoice* a_out) {
    int state = 0;
    do {
        int end = a_text.FindOneOf(",:;)", *a_pos);
        char delim = 0;
        String token;
        if (end >= 0) {
            delim = a_text.m_chars[end];
            token = a_text.MidCount(*a_pos, end - *a_pos);
        } else {
            token = a_text.Suffix(*a_pos);
        }
        token.Trim();
        switch (state) {
        case 0:
            a_out->m_name = token;
            break;
        case 1:
            a_out->m_bone = token;
            break;
        case 2:
            a_out->m_towardCamera = atof(token.CStr());
            break;
        case 3:
            a_out->m_weight = atof(token.CStr());
            break;
        default:
            return false;
        }
        if (end < 0) {
            return false;
        }
        *a_pos = end + 1;
        if (delim == ':') {
            if (state >= 3) {
                return false;
            }
            state = 3;
        } else if (delim == ';') {
            state = 4;
        } else if (delim == ')') {
            state = 4;
        } else {
            if (state >= 2) {
                return false;
            }
            state++;
        }
    } while (*a_pos < a_text.Length() && state < 4);
    return true;
}

// 0x800C0E28
void IThinkPlayer::AddTextureAliases(TextureAliasList* a_list, const String& a_base) {
    if (m_textureSuffix != 0) {
        const char* type = GetPlayerObject()->m_name.CStr();
        String alias = (a_base + "_") + m_textureSuffix;
        String texture = (a_base + "_") + type;
        if (m_appendSuffixInitial && strlen(m_textureSuffix) != 0) {
            texture += "_";
            texture += m_textureSuffix[0];
        }
        alias.ToLower();
        texture.ToLower();
        TextureAliasPair pair;
        pair.m_alias = alias;
        pair.m_texture = texture;
        TextureAliasPair* node =
            new (MemAlloc(sizeof(TextureAliasPair), 0)) TextureAliasPair;
        node->m_alias = pair.m_alias;
        node->m_texture = pair.m_texture;
        if (a_list->m_last == 0) {
            a_list->m_last = node;
            a_list->m_first = node;
            node->m_next = 0;
            node->m_prev = 0;
        } else {
            a_list->m_last->m_next = node;
            node->m_prev = a_list->m_last;
            node->m_next = 0;
            a_list->m_last = node;
        }
    }
}

// 0x800C1078
void IThinkPlayer::AttachEffect(GameObject* a_effect, int a_bone, float a_towardCamera) {
    RemoveEffect();
    m_toonEffect.m_isActive = true;
    m_toonEffect.m_effect = a_effect;
    m_toonEffect.m_bone = a_bone;
    m_toonEffect.m_towardCamera = a_towardCamera;
    UpdateEffects(0.0f);
}

// 0x800C1110
// The object file of the effect an event names
static String GetToonEffectFileName(const String& a_name, bool a_attach) {
    if (a_attach) {
        return "TMP_" + a_name.GetFilenameNoExt() + "_a";
    }
    return "TMP_" + a_name.GetFilenameNoExt() + "_na";
}

// 0x800C11E4
// Picks by the effects' weights
void IThinkPlayer::PlayRandomEffect(RandomToonEffects* a_list) {
    float total = a_list->m_totalWeight;
    float pick = RandRange(0.0f, total);
    bool done = false;
    float weight;
    float to = 0.0f;
    float from = to;
    for (ToonEffectNode* choice = a_list->m_first; choice != 0; choice = ToonEffectList::GetNext(choice)) {
        weight = choice->m_weight;
        to = from + weight;
        if (pick >= from && pick < to) {
            PlayEffect(choice, a_list->m_isAttached);
            done = true;
            break;
        }
        from += weight;
    }
    if (!done) {
        if (a_list->GetCount() != 0) {
            PlayEffect(a_list->m_last, a_list->m_isAttached);
        }
    }
}

// 0x800C130C
void IThinkPlayer::PlayEffect(ToonEffectNode* a_choice, bool a_attach) {
    if (a_choice->m_name.Length() <= 0 || stricmp(a_choice->m_name.CStr(), "null") == 0) {
        return;
    }
    String name = GetToonEffectFileName(a_choice->m_name, a_attach);
    PlayToonEffect(name.CStr(), a_choice->m_bone.CStr(), a_attach, a_choice->m_towardCamera);
}

// 0x800C13C4
void IThinkPlayer::RemoveEffect() {
    if (m_toonEffect.m_isActive) {
        m_toonEffect.m_isActive = false;
        GameObject* effect = GetObject(m_toonEffect.m_effect);
        if (effect != 0) {
            effect->Destroy();
        }
        m_toonEffect.m_effect = 0;
    }
}

// 0x800C144C
void IThinkPlayer::UpdateEffects(float a_dt) {
    if (!m_isReadingToonEvents) {
        m_isReadingToonEvents = true;
        if (m_attachedToonEvent.Length() > 0) {
            unsigned int len = strlen(g_attachedToonEvent);
            StartToonEffects(m_attachedToonEvent, len, true);
        }
        m_attachedToonEvent.Empty();
        for (unsigned int i = 0; i < m_placedToonEvents.m_size; i++) {
            unsigned int len = strlen(g_placedToonEvent);
            StartToonEffects(m_placedToonEvents.m_data[i], len, false);
        }
        m_placedToonEvents.Resize(0);
        m_isReadingToonEvents = false;
    }
    if (m_toonEffect.m_isActive) {
        GameObject* effect = GetObject(m_toonEffect.m_effect);
        if (effect == 0) {
            RemoveEffect();
            return;
        }
        PlaceEffect(effect, m_toonEffect.m_bone, m_toonEffect.m_towardCamera, a_dt);
    }
}

// The rotation only
static inline void ExtractRotation(RwMatrixTag* a_out, const RwMatrixTag* a_matrix) {
    *a_out = *a_matrix;
    TransformRemoveScale((Transform*)a_out, 0);
    a_out->pos.x = 0.0f;
    a_out->pos.y = 0.0f;
    a_out->pos.z = 0.0f;
}

static inline void MakeRotationY(RwMatrixTag* a_matrix, float a_angle) {
    a_matrix->right.x = 1.0f;
    a_matrix->up.x = 0.0f;
    a_matrix->at.x = 0.0f;
    a_matrix->pos.x = 0.0f;
    a_matrix->right.y = 0.0f;
    a_matrix->up.y = 1.0f;
    a_matrix->at.y = 0.0f;
    a_matrix->pos.y = 0.0f;
    a_matrix->right.z = 0.0f;
    a_matrix->up.z = 0.0f;
    a_matrix->at.z = 1.0f;
    a_matrix->pos.z = 0.0f;
    a_matrix->flags = 0;
    a_matrix->pad1 = 0;
    a_matrix->pad2 = 0;
    a_matrix->pad3 = 0;
    float sine = sin(a_angle);
    float cosine = cos(a_angle);
    a_matrix->at.x = sine;
    a_matrix->right.x = cosine;
    a_matrix->at.z = cosine;
    a_matrix->right.z = -sine;
}

// 0x800C15EC
// Puts an effect at the object (or its bone), facing the player's camera, and a_towardCamera
// nearer to the camera in a way that keeps its place on the screen
void IThinkPlayer::PlaceEffect(GameObject* a_effect, int a_bone, float a_towardCamera, float a_dt) {
    GameObject* owner = GetPlayerObject();
    Viewport* view = ViewportAt(m_viewIndex);
    Camera* camera = view != 0 ? view->GetCamera() : 0;
    const RwMatrixTag* old = &a_effect->m_frame->modelling;
    if (old == 0) {
        return;
    }
    Vector3 scale;
    MatrixGetScale(old, &scale);
    Vector3 pos(owner->m_frame->modelling.pos);

    // The camera's axes with the effect's scale, turned round to look back at it
    Matrix matrix = camera->m_frame->modelling;
    TransformRemoveScale((Transform*)&matrix, 0);
    ScaleAxes(matrix, scale);
    Matrix turn;
    turn.flags = 0;
    MakeRotationY(&turn, 3.14159f);
    MatrixPrepend(&matrix, &turn);

    if (a_bone >= 0 && owner->m_animate != 0) {
        pos = owner->m_animate->GetBonePosition(a_bone, false);
    }
    Vector3 offset(camera->m_frame->modelling.pos);
    offset -= pos;
    if (a_towardCamera > 0.000001f) {
        float length = sqrtf(offset.LengthSquared());
        if (length > 0.000001f) {
            offset *= 1.0f / length;
            offset *= a_towardCamera;
            Matrix axes;
            ExtractRotation(&axes, &matrix);
            TransformInPlace(&offset, (Transform*)&axes);
            offset *= a_towardCamera / offset.z;
            MatrixInvert(&axes);
            TransformInPlace(&offset, (Transform*)&axes);
            offset += pos;
            Vector3 at(matrix.at);
            at *= a_towardCamera;
            Vector3 end = pos;
            end += at;
            offset -= end;
            pos += offset;
        }
    }
    matrix.pos.x = pos.x;
    matrix.pos.y = pos.y;
    matrix.pos.z = pos.z;
    PlaceObject(a_effect, &matrix);
}

// 0x800C1BEC
// GetPlayerCamera(): the camera of the player's view
int gmfPlayerGetPlayerCamera(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    IThinkPlayer* part = object != 0 ? static_cast<IThinkPlayer*>(object->m_think) : 0;
    if (part == 0) {
        return GM_EXCEPTION;
    }
    ViewportManager* views = g_viewportManager;
    Viewport* view = views->GetViewport(part->m_viewIndex);
    Camera* camera = view != 0 ? view->GetCamera() : 0;
    if (camera != 0) {
        IScript* script = camera->m_script;
        if (script != 0) {
            a_thread->PushUser(script->GetUserObject());
            return GM_OK;
        }
    }
    return GM_OK;
}

// 0x800C1D28
// PlayToonEffect(name, bone, towardCamera): starts a toon effect attached to the object
int gmfPlayerPlayToonEffect(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(name, 0);
    GM_STRING_PARAM(bone, 1, "");
    GM_FLOAT_PARAM(towardCamera, 2, 0.0f);
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    IThinkPlayer* part = object != 0 ? static_cast<IThinkPlayer*>(object->m_think) : 0;
    if (part == 0) {
        return GM_EXCEPTION;
    }
    if (!part->PlayToonEffect(name, bone, true, towardCamera)) {
        return GM_EXCEPTION;
    }
    return GM_OK;
}

// 0x800C1E64
// GetGamepadIndex()
int gmfPlayerGetGamepadIndex(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    IThinkPlayer* part = object != 0 ? static_cast<IThinkPlayer*>(object->m_think) : 0;
    if (part == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt(part->m_padIndex);
    return GM_OK;
}

// 0x800C1EDC
// IsInvincible()
int gmfPlayerIsInvincible(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    IThinkPlayer* part = object != 0 ? static_cast<IThinkPlayer*>(object->m_think) : 0;
    if (part == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt(!(part->unk2C + part->m_invincibleElapsed >= part->m_invincibleTime) ? 1 : 0);
    return GM_OK;
}

// 0x800C1F78
// EnableInvincibility([time]): a random time from the data's range if none is given
int gmfPlayerEnableInvincibility(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    IThinkPlayer* part = object != 0 ? static_cast<IThinkPlayer*>(object->m_think) : 0;
    if (part == 0) {
        return GM_EXCEPTION;
    }
    if (a_thread->GetNumParams() > 0) {
        GM_CHECK_FLOAT_PARAM(time, 0);
        part->SetInvincible(time);
    } else {
        part->SetInvincible(RandRange(part->m_invincibleTimeMin, part->m_invincibleTimeMax));
    }
    return GM_OK;
}

// 0x800C20B8
// Creates the effect and attaches it, or just places it
bool IThinkPlayer::PlayToonEffect(const char* a_name, const char* a_bone, bool a_attach, float a_towardCamera) {
    GameObject* object = GetPlayerObject();
    if (object->m_zones[0]->m_data->m_name == 0 || a_name == 0) {
        return false;
    }
    GameObject* effect = object->m_world->CreateObject(a_name, 0, object->m_zones[0]->m_data->m_name, true);
    if (effect == 0) {
        return false;
    }
    int boneIndex = -1;
    if (a_bone != 0 && *a_bone != 0) {
        IHierarchy* tree = GetPlayerObject()->GetOrCreateHierarchy();
        if (tree != 0) {
            boneIndex = tree->FindBoneId(a_bone);
            if (boneIndex < 0) {
                return false;
            }
        }
    }
    if (a_attach) {
        AttachEffect(effect, boneIndex, a_towardCamera);
    } else {
        PlaceEffect(effect, boneIndex, a_towardCamera, 0.0f);
    }
    return true;
}

// 0x800C21E4
void IThinkPlayer::StartMove(const Vector3* a_from, const Vector3* a_to, float a_duration,
                             float a_stretch, float a_ease) {
    m_lerp.m_from = *a_from;
    m_lerp.m_to = *a_to;
    m_lerp.m_time = 0.0f;
    m_lerp.m_duration = a_duration;
    m_lerp.m_ease = a_ease;
    m_lerp.m_stretch = a_stretch;
}

// 0x800C222C
// Returns true once the move is done
bool IThinkPlayer::UpdateMove(float a_dt) {
    m_lerp.m_time += a_dt;
    if (m_lerp.m_time > m_lerp.m_duration) {
        FinishMove();
        return true;
    }
    GameObject* object = GetPlayerObject();
    Matrix matrix = object->m_frame->modelling;
    TransformRemoveScale((Transform*)&matrix, 0);
    float fraction = m_lerp.m_time / m_lerp.m_duration;
    if (m_lerp.m_ease > 0.0001f) {
        float linear = fraction;
        fraction = (1.0f - (float)cos(3.1415927f * fraction)) / 2.0f;
        fraction *= m_lerp.m_ease;
        fraction += linear * (1.0f - m_lerp.m_ease);
    }
    Vector3 pos = LerpedVector(m_lerp.m_from, m_lerp.m_to, fraction);
    SetMatrixPos(matrix, pos);
    if (m_lerp.m_stretch - 1.0f > 0.01f) {
        if (fraction > 0.5) {
            fraction = 1.0f - fraction;
        }
        fraction *= 2.0f;
        fraction *= m_lerp.m_stretch;
        Vector3 scale(1.0f + fraction, 1.0f, 1.0f);
        ScaleAxes(matrix, scale);
        RwMatrixOptimize(&matrix, 0);
    }
    PlaceObject(object, &matrix);
    return false;
}

// 0x800C2498
void IThinkPlayer::FinishMove() {
    Matrix matrix = GetPlayerObject()->m_frame->modelling;
    TransformRemoveScale((Transform*)&matrix, 0);
    matrix.pos.x = m_lerp.m_to.x;
    matrix.pos.y = m_lerp.m_to.y;
    matrix.pos.z = m_lerp.m_to.z;
    RwMatrixOptimize(&matrix, 0);
    PlaceObject(GetPlayerObject(), &matrix);
}

gmFunctionEntry s_playerLib[] = {
    {"GetPlayerCamera", gmfPlayerGetPlayerCamera},
    {"PlayToonEffect", gmfPlayerPlayToonEffect},
    {"GetGamepadIndex", gmfPlayerGetGamepadIndex},
    {"IsInvincible", gmfPlayerIsInvincible},
    {"EnableInvincibility", gmfPlayerEnableInvincibility},
};

// 0x800C25A8
void BindPlayerLib(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_playerLib, ARRAY_SIZE(s_playerLib));
}

