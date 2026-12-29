// The Tide Piper: The players: a piper plays the flute, which knocks down the other team's players,
// and a netter catches its team's jellyfish for the cage. With the scripts' functions.
// The file name is made up (the original's isn't known). The script parts of the gmf names are
// real; the other names are made up.
#include "game/minigames/jellyfishfields/thetidepiper/IThink_TP_Player.h"
#include "game/system/SBZone.h"
#include "game/minigames/jellyfishfields/thetidepiper/IThink_Jellyfish.h"
#include "game/system/SBLevel.h"
#include "game/system/CallScriptFunction.h"
#include "game/UnlockIds.h"
#include "engine/math/Vector3Normalize.h"
#include "engine/system/GameLoop.h"
#include "engine/input/Gamepad.h"
#include "game/rendering/Viewport.h"
#include "engine/objects/parts/IAware.h"
#include "engine/objects/parts/ICollide.h"
#include "engine/objects/parts/IMoveJitter.h"
#include "engine/memory/EngineHeap.h"
#include "engine/world/World.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/objects/parts/IMoveBiPed.h"
#include "engine/physics/CollisionObject.h"
#include "engine/objects/parts/Module.h"
#include "engine/camera/Camera.h"
#include "engine/animation/AnimControllerEntry.h"
#include "engine/objects/GameObject.h"
#include "game/system/GameObjectType.h"
#include "engine/macros.h"
#include "gmCallScript.h"
#include "gmMachine.h"
#include "gmThread.h"
#include "engine/scripts/ScriptThis.h"
#include "engine/scripts/ScriptValues.h"
#include <new>
#include <math.h>

extern gmFunctionEntry s_TPLib[6];

inline Vector3::Vector3() {}

static inline IAnimate* AnimateOf(const GameObject* a_object) {
    return a_object->m_animate;
}

static inline IAwareSeenList* SeenBy(const GameObject* a_object) {
    return a_object->m_aware->m_seenList;
}

// Makes a_vector, a_length long, a unit vector (0 stays 0)
static inline void DivideByLength(Vector3& a_vector, float a_length) {
    if (a_length == 0.0f) {
        a_vector.x = a_vector.y = a_vector.z = 0.0f;
    } else {
        a_vector *= 1.0f / a_length;
    }
}

// Sets a_result, a copy of a_vector, to unit length (0 stays 0); returns a_vector's length
static inline float UnitFrom(Vector3& a_result, const Vector3& a_vector) {
    float len = Length(a_vector);
    if (len == 0.0f) {
        a_result.x = a_result.y = a_result.z = 0.0f;
        return len;
    }
    a_result *= 1.0f / len;
    return len;
}

// The unit vector from a_from to a_to on the ground; returns the distance
static inline float FlatDirection(Vector3& a_direction, const Vector3& a_to, const Vector3& a_from) {
    Vector3 offset(a_to.x - a_from.x, 0.0f, a_to.z - a_from.z);
    a_direction = offset;
    float len = Length(offset);
    if (len == 0.0f) {
        a_direction.x = a_direction.y = a_direction.z = 0.0f;
        return len;
    }
    a_direction *= 1.0f / len;
    return len;
}

static inline IThink_TP_Player* GetThisTPPlayer(gmThread* a_thread) {
    GameObject* object = GetThisObject(a_thread);
    if (object != 0 && object->GetType() == GOT_TP_PLAYER) {
        return static_cast<IThink_TP_Player*>(object->m_think);
    }
    return 0;
}

IThink_TP_Player::IThink_TP_Player() {
    m_hasCaught = false;
    m_isKnockedDown = false;
    m_isZapped = false;
    m_fluteCooldown = 0.0f;
    m_jellyfishCaught = 0;
    unk3A0 = 0;
    m_depot = 0;
    m_thinkTime = 0.0f;
    m_isScripted = false;
    m_savedScriptFlags = 0;
    m_bumped = 0;
    m_goal.x = m_goal.y = m_goal.z = 0.0f;
    m_hasGoal = false;
    m_honkiness = 0.0f;
    m_swingChance = 0.0f;
    m_kingCheckTimer = RandRange(0.0f, 1.0f);
    m_kingPosition.x = 0.0f;
    m_kingPosition.y = 0.0f;
    m_kingPosition.z = 1000.0f;
    m_targetObject = 0;
}

// 0x800E3B00
IThink_TP_Player::~IThink_TP_Player() {
}

// 0x800E3B9C
// Takes the piper's or the netter's values from the data
IThink_TP_Player* CreateIThink_TP_Player(GameObject* a_object, IThink_TP_PlayerData* a_data) {
    IThink_TP_Player* part = (IThink_TP_Player*)MemAlloc(sizeof(IThink_TP_Player), 0);
    new (part) IThink_TP_Player;
    part->SetOwner(a_object);
    part->SetUp(a_data, true);
    part->m_isPiper = a_data->m_isPiper;
    if (part->m_isPiper != 0) {
        part->m_fluteCooldownTime = a_data->m_fluteCooldownTime;
        part->m_fluteAngle = 0.017453292f * a_data->m_fluteAngle;
        part->m_fluteRange = a_data->m_fluteRange;
        part->m_fluteChance = a_data->m_fluteChance;
        part->unk570 = a_data->unkE8;
        part->m_netterSameWeight = a_data->m_netterSameWeight;
        part->m_netterCaughtWeight = a_data->m_netterCaughtWeight;
        part->m_netterPerJellyfishWeight = a_data->m_netterPerJellyfishWeight;
        part->m_netterCentreDistWeight = a_data->m_netterCentreDistWeight;
        part->m_netterFacingCentreWeight = a_data->m_netterFacingCentreWeight;
        part->m_netterDistWeight = a_data->m_netterDistWeight;
        part->m_netterFacingUsWeight = a_data->m_netterFacingUsWeight;
        part->m_netterBehindWeight = a_data->m_netterBehindWeight;
        part->m_jellySameWeight = a_data->m_jellySameWeight;
        part->m_jellyCentreDistWeight = a_data->m_jellyCentreDistWeight;
        part->m_jellyFacingCentreWeight = a_data->m_jellyFacingCentreWeight;
        part->m_jellyDistWeight = a_data->m_jellyDistWeight;
        part->m_jellyFacingUsWeight = a_data->m_jellyFacingUsWeight;
        part->m_jellyBehindWeight = a_data->m_jellyBehindWeight;
        part->unk5AC = a_data->unk124;
        part->unk5B0 = a_data->unk128;
        part->unk5B4 = a_data->unk12C;
        part->unk5B8 = a_data->unk130;
    } else {
        part->m_netReach = a_data->m_netReach;
        part->m_netRadius = a_data->m_netRadius;
        part->m_catchStart = a_data->m_catchStart;
        part->m_catchEnd = a_data->m_catchEnd;
        part->m_piperSameWeight = a_data->m_piperSameWeight;
        part->m_piperDistWeight = a_data->m_piperDistWeight;
        part->m_piperFacingUsWeight = a_data->m_piperFacingUsWeight;
        part->m_piperBehindWeight = a_data->m_piperBehindWeight;
        part->m_catchSameWeight = a_data->m_catchSameWeight;
        part->m_catchNearWeight = a_data->m_catchNearWeight;
        part->m_catchFacingUsWeight = a_data->m_catchFacingUsWeight;
        part->m_catchBehindWeight = a_data->m_catchBehindWeight;
        part->m_depotPerJellyfishWeight = a_data->m_depotPerJellyfishWeight;
        part->m_depotNearDistance = a_data->m_depotNearDistance;
        part->m_depotNearWeight = a_data->m_depotNearWeight;
        part->m_depotDistWeight = a_data->m_depotDistWeight;
        part->m_keepAwayDistance = a_data->m_keepAwayDistance;
    }
    part->m_kingAvoidDistance = a_data->m_kingAvoidDistance;
    BindTPLib(g_scriptMachine);
    return part;
}

// 0x800E3E8C
// Also looks for King Jellyfish every second
void IThink_TP_Player::Update(float a_dt) {
    UpdateTopSpeed(&m_anims[ANIM_NET_RUN]);
    if (m_isScripted) {
        StepScripted(a_dt);
        return;
    }
    IMove* mover = GetOwner()->m_move;
    if (mover != 0 && mover->GetType() == 3) {
        mover->SetScriptFlags(MOVE_OPT_TOP_SPEED | MOVE_OPT_UNSCALED);
        if (m_padIndex < 0) {
            static_cast<IMoveBiPed*>(mover)->SetTurnSpeed(540.0f);
        }
    }
    if (m_isPiper != 0) {
        UpdatePiper(a_dt);
    } else {
        UpdateNetter(a_dt);
    }
    m_kingCheckTimer -= a_dt;
    if (m_kingCheckTimer < 0.0f) {
        m_kingCheckTimer = 1.0f;
        GameObject* king = GetOwner()->m_world->FindObject("OBJ_kingJelly");
        if (king != 0) {
            const RwV3d& kingPosition = king->m_frame->modelling.pos;
            m_kingPosition.x = kingPosition.x;
            m_kingPosition.y = kingPosition.y;
            m_kingPosition.z = kingPosition.z;
        } else {
            m_kingPosition.x = 0.0f;
            m_kingPosition.y = 0.0f;
            m_kingPosition.z = 1000.0f;
        }
    }
    UpdateEffects(a_dt);
}

// 0x800E4014
// The urge grows for each player in range (a netter by the jellyfish it holds) and each swarming or
// wandering jellyfish
void IThink_TP_Player::AddHonkiness(float a_dt) {
    GameObject* owner = GetOwner();
    SBLevel* world = static_cast<SBLevel*>(owner->m_world);
    if (m_isKnockedDown || m_isZapped) {
        return;
    }
    float ownerX = owner->m_frame->modelling.pos.x;
    float ownerZ = owner->m_frame->modelling.pos.z;
    for (int i = 0; i < world->m_playerObjects.m_size; i++) {
        GameObjectHandle handle = world->m_playerObjects[i];
        GameObject* object = GetObject(handle);
        if (object != 0) {
            IThink_TP_Player* other = static_cast<IThink_TP_Player*>(object->m_think);
            //! @bug: counts itself (an object doesn't touch itself) and its partner, so a computer
            //! piper's urge to play builds with no opponent near
#if FIX_BUGS
            if (GetScriptInt(object, "m_teamIndex", 0) == GetScriptInt(owner, "m_teamIndex", 0)) {
                continue;
            }
#endif
            if (other != 0 && !other->m_isKnockedDown && !IsTouching(owner->m_collide, object->m_collide)) {
                Vector3 offset(object->m_frame->modelling.pos.x - ownerX, 0.0f,
                               object->m_frame->modelling.pos.z - ownerZ);
                float dist = sqrtf(offset.LengthSquared());
                if (dist < m_fluteRange) {
                    float amount = 1.0f;
                    if (other->m_isPiper == 0) {
                        amount *= other->m_jellyfishCaught;
                    }
                    m_honkiness =
                        a_dt * (amount * GetCurveValue(CURVE_PLAYER_HONKINESS, 0, m_difficulty)) + m_honkiness;
                }
            }
        }
    }
    for (int i = 0; i < world->m_jellyfish.m_size; i++) {
        GameObjectHandle handle = world->m_jellyfish[i];
        GameObject* object = GetObject(handle);
        if (object != 0) {
            IThink_Jellyfish* jellyfish = static_cast<IThink_Jellyfish*>(object->m_think);
            if (jellyfish != 0 && (jellyfish->m_state == TP_JELLYFISH_SWARMING ||
                                   jellyfish->m_state == TP_JELLYFISH_WANDERING)) {
                Vector3 offset(object->m_frame->modelling.pos.x - ownerX, 0.0f,
                               object->m_frame->modelling.pos.z - ownerZ);
                float dist = sqrtf(offset.LengthSquared());
                if (dist < m_fluteRange) {
                    m_honkiness = a_dt * GetCurveValue(CURVE_JELLYFISH_HONKINESS, 0, m_difficulty) + m_honkiness;
                }
            }
        }
    }
}

// 0x800E4444
// The flute knocks down the other team's players in its range and angle (the jellyfish are the
// script's job)
void IThink_TP_Player::UpdatePiper(float a_dt) {
    GameObject* const owner = GetOwner();
    SBLevel* world = static_cast<SBLevel*>(owner->m_world);
    IAnimate* anim;
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(owner->m_move);
    anim = owner->m_animate;
    bool play = false;
    if (!m_isKnockedDown && !m_isZapped) {
        if (m_padIndex >= 0) {
            SteerByPad();
            Gamepad* pad = g_input->GetPad(m_padIndex, INPUT_GAME);
            if (pad != 0 && world->m_waitingZones.m_size == 0 && pad->JustPressed(TP_ACTION_PLAY)) {
                play = true;
            }
        } else {
            m_thinkTime += a_dt;
            if (m_thinkTime > GetCurveValue(CURVE_UPDATE_PERIOD, false, m_difficulty)) {
                m_thinkTime = 0.0f;
                PickPiperTarget(a_dt);
                if (RandRange(0.0f, 1.0f) < m_fluteChance) {
                    play = true;
                }
            } else {
                GameObject* target = GetObject(m_targetObject);
                if (target != 0) {
                    m_goal = Vector3(RwFrameGetLTM(target->m_frame)->pos);
                    m_hasGoal = true;
                }
            }
            WalkToTarget(mover);
        }
    } else {
        mover->SetFlags(0);
    }
    m_animController.BeginUpdate(anim);
    if (m_anims[ANIM_NET_FALL].m_lastWeight > 0.0f && m_anims[ANIM_NET_FALL].m_blend != 0) {
        if (m_anims[ANIM_NET_FALL].GetPhase() < 0.99f) {
            m_anims[ANIM_NET_FALL].m_weight = 1.0f;
        } else {
            m_anims[ANIM_NET_FALL].m_weight = -1.0f;
            m_isKnockedDown = false;
            CallScriptFunction(owner, "OnRecover");
        }
    }
    if (m_anims[ANIM_NET_ZAP].m_lastWeight > 0.0f) {
        if (m_anims[ANIM_NET_ZAP].GetPhase() < 0.99f) {
            m_anims[ANIM_NET_ZAP].m_weight = 1.0f;
        } else {
            m_anims[ANIM_NET_ZAP].m_weight = -1.0f;
            m_isZapped = false;
            CallScriptFunction(owner, "OnRecover");
        }
    }
    if (!m_isKnockedDown && !m_isZapped) {
        BlendMovementAnims(mover, anim);
    }
    m_animController.EndUpdate();
    if (m_fluteCooldown > 0.0f) {
        m_fluteCooldown -= a_dt;
    } else {
        if (m_padIndex < 0) {
            AddHonkiness(a_dt);
            if (m_honkiness > 1.0f) {
                play = true;
                m_honkiness = 0.0f;
            }
        }
        if (play) {
            bool heard = false;
            Vector3 position(owner->m_frame->modelling.pos);
            Vector3 facing(owner->m_frame->modelling.at);
            Normalize(facing);
            int count = world->m_playerObjects.m_size;
            for (int i = 0; i < count; i++) {
                GameObjectHandle handle = world->m_playerObjects[i];
                GameObject* object = GetObject(handle);
                if (object != 0 && object != owner) {
                    Vector3 offset(object->m_frame->modelling.pos.x - position.x, 0.0f,
                                   object->m_frame->modelling.pos.z - position.z);
                    Vector3 direction = offset;
                    float dist = Length(offset);
                    DivideByLength(direction, dist);
                    if (dist <= m_fluteRange) {
                        heard = true;
                        float angle = acos(Clamp(Dot(facing, direction), -1.0f, 1.0f));
                        if (angle <= m_fluteAngle) {
                            IThink_TP_Player* other = static_cast<IThink_TP_Player*>(object->m_think);
                            int team = GetScriptInt(owner, "m_teamIndex", 0);
                            int otherTeam = GetScriptInt(object, "m_teamIndex", 0);
                            if (other != 0 && !other->m_isKnockedDown && !other->m_isZapped
                                && team != otherTeam) {
                                other->KnockDown();
                                TP_CallWithObject(object, "OnKnocked", owner);
                            }
                        }
                    }
                }
            }
            // A computer piper's flute only sounds with some player in range
            if (heard || m_padIndex >= 0) {
                m_fluteCooldown = m_fluteCooldownTime;
                CallScriptFunction(owner, "OnKnock");
            }
        }
    }
}

// 0x800E4BC4
// Part way through a swipe it catches its team's jellyfish in the net; any other (with none of its
// own) zaps it
void IThink_TP_Player::UpdateNetter(float a_dt) {
    CollisionObject* otherShape;
    GameObject* owner = GetOwner();
    SBLevel* world = static_cast<SBLevel*>(owner->m_world);
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(owner->m_move);
    IAnimate* anim = AnimateOf(owner);
    owner->m_aware->LookNow();
    bool swing = false;
    if (!m_isKnockedDown && !m_isZapped) {
        if (m_padIndex >= 0) {
            SteerByPad();
            Gamepad* pad = g_input->GetPad(m_padIndex, INPUT_GAME);
            if (pad != 0 && world->m_waitingZones.m_size == 0 && pad->JustPressed(TP_ACTION_SWING)) {
                swing = true;
            }
        } else {
            Vector3 position(GetOwner()->m_frame->modelling.pos);
            if (m_bumped == 0) {
                // The first player it's touching that isn't already keeping away from it
                CollisionObject* shape = GetCollisionObject(owner);
                if (shape != 0) {
                    SBLevel* players = static_cast<SBLevel*>(owner->m_world);
                    int count = players->m_playerObjects.m_size;
                    for (int i = 0; i < count; i++) {
                        GameObjectHandle handle = players->m_playerObjects[i];
                        GameObject* object = GetObject(handle);
                        if (object != 0 && object != owner) {
                            IThink_TP_Player* other = static_cast<IThink_TP_Player*>(object->m_think);
                            if (other != 0 && other->m_bumped != owner) {
                                otherShape = object->m_collide->m_object;
                                for (CollisionContact* contact = shape->GetContacts(); contact != 0;
                                     contact = contact->m_next) {
                                    if (contact->m_hit.m_object == otherShape) {
                                        m_bumped = object;
                                        break;
                                    }
                                }
                            }
                        }
                    }
                }
            }
            if (m_bumped != 0) {
                // Straight away from it, until it's far enough
                Vector3 bumpedPosition(m_bumped->m_frame->modelling.pos);
                if (sqrtf((bumpedPosition - position).LengthSquared()) > m_keepAwayDistance) {
                    m_bumped = 0;
                } else {
                    m_goal = position + position - bumpedPosition;
                    m_hasGoal = true;
                }
            } else {
                m_thinkTime += a_dt;
                if (m_thinkTime > GetCurveValue(CURVE_UPDATE_PERIOD, false, m_difficulty)) {
                    m_thinkTime = 0.0f;
                    PickNetterTarget(a_dt);
                    IAwareSeenList* seen = SeenBy(owner);
                    if (seen != 0 && seen->m_seen.m_size != 0
                        && RandRange(0.0f, 1.0f) < GetCurveValue(CURVE_NETTER_STUPIDS, false, m_difficulty)) {
                        swing = true;
                    }
                } else {
                    GameObject* target = GetObject(m_targetObject);
                    if (target != 0) {
                        Vector3 destination(RwFrameGetLTM(target->m_frame)->pos);
                        if (target->GetType() == GOT_TP_PLAYER) {
                            // Away from a player
                            Vector3 ownerPosition(owner->m_frame->modelling.pos);
                            destination = ownerPosition + (ownerPosition - destination);
                        }
                        m_goal = destination;
                        m_hasGoal = true;
                    }
                    IAwareSeenList* seen = SeenBy(owner);
                    if (seen != 0 && seen->m_seen.m_size != 0 && RandRange(0.0f, 1.0f) < m_swingChance) {
                        swing = true;
                    }
                }
            }
            WalkToTarget(mover);
        }
    } else {
        mover->SetFlags(0);
    }
    m_animController.BeginUpdate(anim);
    bool swinging = false;
    if (m_anims[ANIM_NET_SWIPE].m_lastWeight > 0.0f && m_anims[ANIM_NET_SWIPE].m_blend != 0) {
        if (m_anims[ANIM_NET_SWIPE].GetPhase() < 0.99f) {
            m_anims[ANIM_NET_SWIPE].m_weight = 1.0f;
            swinging = true;
        }
    }
    if (!swinging && m_anims[ANIM_NET_SWIPE].m_blend != 0) {
        m_anims[ANIM_NET_SWIPE].m_weight = -1.0f;
        int caught = m_jellyfishCaught;
        TP_CallWithInt(owner, "OnNetSwipeEnd", &caught);
    }
    if (swing) {
        int most = owner->m_script->GetInt("m_maxNetterJellyfish", 0);
        if (m_jellyfishCaught >= most) {
            int caught = m_jellyfishCaught;
            TP_CallWithInt(owner, "OnNetSwipeFail", &caught);
        } else if (m_anims[ANIM_NET_SWIPE].m_lastWeight < 0.0f && m_anims[ANIM_NET_SWIPE].m_anim != 0) {
            m_animController.FadeOutAll(0.1f);
            m_anims[ANIM_NET_SWIPE].m_weight = 1.0f;
            m_hasCaught = false;
            swinging = true;
            int caught = m_jellyfishCaught;
            TP_CallWithInt(owner, "OnNetSwipeBegin", &caught);
        }
    }
    if (m_anims[ANIM_NET_FALL].m_lastWeight > 0.0f && m_anims[ANIM_NET_FALL].m_blend != 0) {
        if (m_anims[ANIM_NET_FALL].GetPhase() < 0.99f) {
            m_anims[ANIM_NET_FALL].m_weight = 1.0f;
        } else {
            m_anims[ANIM_NET_FALL].m_weight = -1.0f;
            m_isKnockedDown = false;
            CallScriptFunction(owner, "OnRecover");
        }
    }
    if (m_anims[ANIM_NET_ZAP].m_lastWeight > 0.0f) {
        if (m_anims[ANIM_NET_ZAP].GetPhase() < 0.99f) {
            m_anims[ANIM_NET_ZAP].m_weight = 1.0f;
        } else {
            m_anims[ANIM_NET_ZAP].m_weight = -1.0f;
            m_isZapped = false;
            CallScriptFunction(owner, "OnRecover");
        }
    }
    if (!m_isKnockedDown && !m_isZapped && !swinging) {
        BlendMovementAnims(mover, anim);
    }
    m_animController.EndUpdate();
    if (swinging && !m_isZapped) {
        float phase = m_anims[ANIM_NET_SWIPE].GetPhase();
        if (phase > m_catchStart && phase < m_catchEnd) {
            IAwareSeenList* seen = SeenBy(owner);
            if (seen != 0 && seen->m_seen.m_size != 0) {
                // Where the net is, in front of it
                RwMatrixTag* matrix = RwFrameGetLTM(owner->m_frame);
                Vector3 facing(matrix->at);
                Vector3 net(matrix->pos);
                Normalize(facing);
                net += facing * m_netReach;
                bool zap = false;
                GameObject* zapper = 0;
                unk3AC.Clear();
                for (unsigned int i = 0; i < seen->m_seen.m_size; i++) {
                    int caught = m_jellyfishCaught;
                    if (caught >= owner->m_script->GetInt("m_maxNetterJellyfish", 0)) {
                        break;
                    }
                    GameObject* object = LookUpHandle(seen->m_seen[i].m_object);
                    RwMatrixTag* jellyfishMatrix = RwFrameGetLTM(object->m_frame);
                    Vector3 offset(jellyfishMatrix->pos.x - net.x, 0.0f, jellyfishMatrix->pos.z - net.z);
                    if (sqrtf(offset.LengthSquared()) < m_netRadius) {
                        int team = object->m_script->GetInt("m_teamIndex", 0);
                        if (team == GetScriptInt(owner, "m_teamIndex", 0)) {
                            m_hasCaught = true;
                            TP_CallWithObject(owner, "OnCatch", object);
                        } else if (!m_hasCaught && !m_isZapped) {
                            zap = true;
                            zapper = object;
                        }
                    }
                }
                if (!m_hasCaught && zap && zapper != 0) {
                    Zap();
                    CallScriptFunction(owner, "OnZapped");
                    TP_CallWithObject(zapper, "OnZap", owner);
                }
            }
        }
    }
}

// 0x800E57B0
void IThink_TP_Player::Release() {
    unk3AC.Clear();
    this->~IThink_TP_Player();
    MemFree(this);
}

// 0x800E581C
// Both do nothing while their animation still shows
void IThink_TP_Player::KnockDown() {
    if (m_anims[ANIM_NET_FALL].m_lastWeight < 0.0f && m_anims[ANIM_NET_FALL].m_anim != 0) {
        m_animController.BeginUpdate(GetOwner()->m_animate);
        m_animController.FadeOutAll(0.1f);
        m_anims[ANIM_NET_FALL].m_weight = 1.0f;
        m_isKnockedDown = true;
        m_animController.EndUpdate();
    }
}

// 0x800E5894
void IThink_TP_Player::Zap() {
    if (m_anims[ANIM_NET_ZAP].m_lastWeight < 0.0f && m_anims[ANIM_NET_ZAP].m_anim != 0) {
        m_animController.BeginUpdate(GetOwner()->m_animate);
        m_animController.FadeOutAll(0.1f);
        m_anims[ANIM_NET_ZAP].m_weight = 1.0f;
        m_isZapped = true;
        if (m_anims[ANIM_NET_ZAP].m_blend != 0) {
            m_anims[ANIM_NET_ZAP].m_blend->SetPhase(0.0f);
        }
        m_animController.EndUpdate();
    }
}

// 0x800E5934
// The stick moves it relative to the camera
void IThink_TP_Player::SteerByPad() {
    GameObject* owner = GetOwner();
    World* world = owner->m_world;
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(owner->m_move);
    Gamepad* pad = g_input->GetPad(m_padIndex, INPUT_GAME);
    Viewport* view = ViewportAt(m_viewIndex);
    Camera* camera = view != 0 ? view->GetCamera() : 0;
    if (pad != 0 && camera != 0 && world->m_waitingZones.m_size == 0) {
        mover->AddScriptFlags(MOVE_OPT_DIRECTION);
        float side = pad->GetAxis(0) / 127.0f;
        float forward = pad->GetAxis(1) / 127.0f;
        RwMatrixTag* matrix = RwFrameGetLTM(camera->m_frame);
        Vector3 forwardAxis(matrix->at);
        Vector3 right(matrix->right);
        Vector3 direction(0.0f, 0.0f, 0.0f);
        Vector3 flat;
        flat = forwardAxis;
        flat.y = 0.0f;
        Normalize(flat);
        flat *= -forward;
        direction += flat;
        flat = right;
        flat.y = 0.0f;
        Normalize(flat);
        flat *= -side;
        direction += flat;
        direction *= m_topSpeed;
        float scale = m_animController.m_playSpeed;
        float speed = scale * sqrtf(direction.LengthSquared());
        float top = m_topSpeed * scale;
        if (speed > top) {
            speed = top;
        }
        if (speed < 0.1f * m_topSpeed) {
            speed = 0.0f;
        }
        Normalize(direction);
        mover->SetTopSpeed(speed);
        if (speed > 0.000001f) {
            mover->SetTarget(&direction);
            mover->SetFlags(MOVE_STATE_TO_TARGET);
            return;
        }
        mover->SetFlags(0);
        return;
    }
    mover->SetFlags(0);
}

static inline float Square(float a_value) {
    return a_value * a_value;
}

// Each square is rounded before they're added up
static inline float SquaredLengthOf(const Vector3& a_vector) {
    float sideways = a_vector.x;
    float up = a_vector.y;
    float along = a_vector.z;
    return Square(sideways) + Square(up) + Square(along);
}

// 0x800E6044
void IThink_TP_Player::BlendMovementAnims(IMoveBiPed* a_mover, IAnimate* a_anim) {
    Vector3 velocity(*a_mover->GetActualVelocity());
    float speed = sqrtf(SquaredLengthOf(velocity));
    AnimControllerEntry* idle;
    AnimControllerEntry* walk;
    AnimControllerEntry* run;
    if (m_isPiper != 0) {
        idle = &m_anims[ANIM_FLUTE_IDLE];
        walk = &m_anims[ANIM_FLUTE_WALK];
        run = &m_anims[ANIM_FLUTE_RUN];
    } else {
        walk = &m_anims[ANIM_NET_RUN];
        idle = &m_anims[ANIM_NET_IDLE];
        run = walk;
    }
    if (!(a_mover->GetFlags() & MOVE_STATE_STOP_TO_TURN)) {
        if (m_animController.BlendBySpeed(speed, idle, walk)) {
            if (speed > 0.001f) {
                walk->m_weight = 1.0f;
                idle->m_weight = -1.0f;
                a_anim->SetMotionSpeed(speed, BONE_SET_WALK);
            }
        } else if (!m_animController.BlendBySpeed(speed, walk, run) && m_animController.BlendBySpeed(speed, run, 0)) {
            a_anim->SetMotionSpeed(speed, BONE_SET_RUN);
        }
    }
}

// 0x800E6280
// Scores the netters and the swarming or wandering jellyfish (its own color's hardly), keeping
// clear of King Jellyfish
void IThink_TP_Player::PickPiperTarget(float a_dt) {
    GameObject* const owner = GetOwner();
    SBLevel* world = static_cast<SBLevel*>(owner->m_world);
    Vector3 centre = GetFollowersCentre();
    RwMatrixTag* matrix = RwFrameGetLTM(owner->m_frame);
    Vector3 position(matrix->pos);
    Vector3 facing(matrix->at);
    position.y = 0.0f;
    SetUnitLength(facing);
    GameObjectHandle best;
    float bestScore = -100000.0f;
    for (int i = 0; i < world->m_playerObjects.m_size; i++) {
        GameObjectHandle handle = world->m_playerObjects[i];
        GameObject* object = GetObject(handle);
        if (object != 0) {
            IThink_TP_Player* other = static_cast<IThink_TP_Player*>(object->m_think);
            //! @bug: no team check, so a computer piper can follow its own partner, whom the flute
            //! can't knock down
#if FIX_BUGS
            if (GetScriptInt(object, "m_teamIndex", 0) == GetScriptInt(owner, "m_teamIndex", 0)) {
                continue;
            }
#endif
            if (other != 0 && other->m_isPiper == 0 && !other->m_isKnockedDown
                && !IsTouching(owner->m_collide, object->m_collide)) {
                float score = 0.0f;
                if (handle == m_target) {
                    score += m_netterSameWeight;
                }
                if (other->m_jellyfishCaught > 0) {
                    score += m_netterCaughtWeight + m_netterPerJellyfishWeight * (float)other->m_jellyfishCaught;
                }
                RwMatrixTag* otherMatrix = RwFrameGetLTM(object->m_frame);
                Vector3 itsFacing(otherMatrix->at);
                Vector3 otherPosition(otherMatrix->pos);
                otherPosition.y = 0.0f;
                SetUnitLength(itsFacing);
                Vector3 toCentre(centre.x - otherPosition.x, 0.0f, centre.z - otherPosition.z);
                Vector3 centreDirection = toCentre;
                Vector3 toUs(position.x - otherPosition.x, 0.0f, position.z - otherPosition.z);
                Vector3 directionToUs = toUs;
                float dist = UnitFrom(centreDirection, toCentre);
                score -= m_netterCentreDistWeight * dist;
                score += m_netterFacingCentreWeight * Dot(centreDirection, itsFacing);
                float distToUs = UnitFrom(directionToUs, toUs);
                score -= m_netterDistWeight * distToUs;
                score += m_netterFacingUsWeight * Dot(directionToUs, itsFacing);
                score -= m_netterBehindWeight * Dot(directionToUs, facing);
                Vector3 fromKing = PositionOf(object);
                fromKing -= m_kingPosition;
                fromKing.y = 0.0f;
                float kingDist = sqrtf(fromKing.LengthSquared());
                if (kingDist < m_kingAvoidDistance * GetCurveValue(CURVE_KING_FEAR, false, m_difficulty)) {
                    score -= 1000.0f;
                }
                if (score > bestScore) {
                    bestScore = score;
                    best = handle;
                }
            }
        }
    }
    int team = GetScriptInt(owner, "m_teamIndex", 0);
    for (int i = 0; i < world->m_jellyfish.m_size; i++) {
        GameObjectHandle handle = world->m_jellyfish[i];
        GameObject* object = GetObject(handle);
        if (object != 0) {
            IThink_Jellyfish* jellyfish = static_cast<IThink_Jellyfish*>(object->m_think);
            if (jellyfish != 0 && (jellyfish->m_state == TP_JELLYFISH_SWARMING ||
                                   jellyfish->m_state == TP_JELLYFISH_WANDERING)) {
                float score = 0.0f;
                if (handle == m_target) {
                    score += m_jellySameWeight;
                }
                RwMatrixTag* otherMatrix = RwFrameGetLTM(object->m_frame);
                Vector3 itsFacing(otherMatrix->at);
                Vector3 otherPosition(otherMatrix->pos);
                otherPosition.y = 0.0f;
                SetUnitLength(itsFacing);
                Vector3 toCentre(centre.x - otherPosition.x, 0.0f, centre.z - otherPosition.z);
                Vector3 centreDirection = toCentre;
                Vector3 toUs(position.x - otherPosition.x, 0.0f, position.z - otherPosition.z);
                Vector3 directionToUs = toUs;
                float dist = UnitFrom(centreDirection, toCentre);
                score += m_jellyCentreDistWeight * dist;
                score -= m_jellyFacingCentreWeight * Dot(centreDirection, itsFacing);
                float distToUs = UnitFrom(directionToUs, toUs);
                score += m_jellyDistWeight * distToUs;
                score -= m_jellyFacingUsWeight * Dot(directionToUs, itsFacing);
                score += m_jellyBehindWeight * Dot(directionToUs, facing);
                int itsTeam = object->m_script->GetInt("m_teamIndex", 0);
                if (itsTeam == team) {
                    score -= 1000.0f;
                }
                // Not if King Jellyfish is near it, or near the way there
                Vector3 fromKing(otherPosition.x - m_kingPosition.x, 0.0f, otherPosition.z - m_kingPosition.z);
                float kingDist = sqrtf(fromKing.LengthSquared());
                if (kingDist < m_kingAvoidDistance * GetCurveValue(CURVE_KING_FEAR, false, m_difficulty)) {
                    score -= 1000.0f;
                } else {
                    Vector3 toKing(m_kingPosition.x - position.x, 0.0f, m_kingPosition.z - position.z);
                    float toKingDist = sqrtf(toKing.LengthSquared());
                    if (toKingDist < 0.000001f) {
                        toKingDist = 0.000001f;
                    }
                    toKing *= 1.0f / toKingDist;
                    Vector3 way(otherPosition.x - position.x, 0.0f, otherPosition.z - position.z);
                    float wayDist = sqrtf(way.LengthSquared());
                    if (wayDist < 0.000001f) {
                        wayDist = 0.000001f;
                    }
                    way *= 1.0f / wayDist;
                    if (wayDist >
                        toKingDist - m_kingAvoidDistance * GetCurveValue(CURVE_KING_FEAR, false, m_difficulty)) {
                        float along = Dot(toKing, way);
                        if (along > 0.0f) {
                            way *= along * toKingDist;
                            way += position;
                            way -= m_kingPosition;
                            way.y = 0.0f;
                            float kingWayDist = sqrtf(way.LengthSquared());
                            if (kingWayDist < m_kingAvoidDistance * GetCurveValue(CURVE_KING_FEAR, false, m_difficulty)
                                && toKingDist >
                                m_kingAvoidDistance * GetCurveValue(CURVE_KING_FEAR, false, m_difficulty)) {
                                score -= 1000.0f;
                            }
                        }
                    }
                }
                if (score > bestScore) {
                    bestScore = score;
                    best = handle;
                }
            }
        }
    }
    m_target = best;
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(GetOwner()->m_move);
    GameObject* target = GetObject(m_target);
    m_targetObject = target;
    if (target != 0) {
        m_goal = Vector3(RwFrameGetLTM(target->m_frame)->pos);
        m_hasGoal = true;
    } else {
        mover->SetFlags(0);
    }
}

// 0x800E74F8
// Scores the cage, a piper to get away from (while holding jellyfish) and the jellyfish of its own
// color or of none
void IThink_TP_Player::PickNetterTarget(float a_dt) {
    GameObject* owner = GetOwner();
    SBLevel* world = static_cast<SBLevel*>(owner->m_world);
    RwMatrixTag* matrix = RwFrameGetLTM(owner->m_frame);
    Vector3 position(matrix->pos);
    Vector3 facing(matrix->at);
    position.y = 0.0f;
    SetUnitLength(facing);
    GameObjectHandle best;
    float bestScore = -100000.0f;
    if (m_depot != 0 && m_jellyfishCaught > 0) {
        if (m_jellyfishCaught < 3) {
            float score = (float)m_jellyfishCaught * m_depotPerJellyfishWeight;
            Vector3 otherPosition(RwFrameGetLTM(m_depot->m_frame)->pos);
            float dist = sqrtf((otherPosition - position).LengthSquared());
            if (dist < m_depotNearDistance) {
                score += m_depotNearWeight;
            }
            score -= m_depotDistWeight * dist;
            bestScore = score;
        } else {
            bestScore = 10000.0f;
        }
        best = m_depot;
    }
    if (m_jellyfishCaught > 0) {
        for (int i = 0; i < world->m_playerObjects.m_size; i++) {
            GameObjectHandle handle = world->m_playerObjects[i];
            GameObject* object = GetObject(handle);
            if (object != 0) {
                IThink_TP_Player* other = static_cast<IThink_TP_Player*>(object->m_think);
                //! @bug: takes the first piper whatever its team (see the break), so one netter shies
                //! from its own partner and ignores the other team's piper
#if FIX_BUGS
                if (GetScriptInt(object, "m_teamIndex", 0) == GetScriptInt(owner, "m_teamIndex", 0)) {
                    continue;
                }
#endif
                if (other != 0 && other->m_isPiper != 0) {
                    float score = 0.0f;
                    if (handle == m_target) {
                        score += m_piperSameWeight;
                    }
                    RwMatrixTag* otherMatrix = RwFrameGetLTM(object->m_frame);
                    Vector3 otherPosition(otherMatrix->pos);
                    Vector3 itsFacing(otherMatrix->at);
                    otherPosition.y = 0.0f;
                    SetUnitLength(itsFacing);
                    Vector3 direction;
                    float dist = FlatDirection(direction, position, otherPosition);
                    score -= m_piperDistWeight * dist;
                    score += m_piperFacingUsWeight * Dot(direction, itsFacing);
                    score -= m_piperBehindWeight * Dot(direction, facing);
                    if (score > bestScore) {
                        bestScore = score;
                        best = handle;
                    }
                    break;
                }
            }
        }
    }
    m_swingChance = 0.0f;
    int team = GetScriptInt(owner, "m_teamIndex", 0);
    for (int i = 0; i < world->m_jellyfish.m_size; i++) {
        GameObjectHandle handle = world->m_jellyfish[i];
        GameObject* object = GetObject(handle);
        // Reads the script before the null check (dead jellyfish leave the list, so none is NULL)
        int itsTeam = object->m_script->GetInt("m_teamIndex", 0);
        if (object != 0 && (itsTeam == team || itsTeam == -1)) {
            float score = 0.0f;
            if (handle == m_target) {
                score += m_catchSameWeight;
            }
            RwMatrixTag* otherMatrix = RwFrameGetLTM(object->m_frame);
            Vector3 otherPosition(otherMatrix->pos);
            Vector3 itsFacing(otherMatrix->at);
            otherPosition.y = 0.0f;
            SetUnitLength(itsFacing);
            Vector3 direction;
            float dist = FlatDirection(direction, position, otherPosition);
            float nearness = dist;
            if (nearness < m_catchNearWeight) {
                nearness = m_catchNearWeight;
            }
            // Its own jellyfish in reach make a swipe likelier, loose ones less likely
            if (itsTeam == team) {
                score += m_catchNearWeight;
                score += m_catchNearWeight / nearness;
                if (dist < m_netRadius) {
                    m_swingChance += 1.0f;
                }
            } else {
                score -= m_catchNearWeight;
                score -= m_catchNearWeight / nearness;
                if (dist < m_netRadius) {
                    m_swingChance -= 0.5f;
                }
            }
            score += m_catchFacingUsWeight * Dot(direction, itsFacing);
            score -= m_catchBehindWeight * Dot(direction, facing);
            // Not if King Jellyfish is near it, or near the way there
            Vector3 fromKing(otherPosition.x - m_kingPosition.x, 0.0f, otherPosition.z - m_kingPosition.z);
            float kingDist = sqrtf(fromKing.LengthSquared());
            if (kingDist < m_kingAvoidDistance * GetCurveValue(CURVE_KING_FEAR, false, m_difficulty)) {
                score -= 1000.0f;
            } else {
                Vector3 toKing(m_kingPosition.x - position.x, 0.0f, m_kingPosition.z - position.z);
                float toKingDist = sqrtf(toKing.LengthSquared());
                if (toKingDist < 0.000001f) {
                    toKingDist = 0.000001f;
                }
                toKing *= 1.0f / toKingDist;
                Vector3 way(otherPosition.x - position.x, 0.0f, otherPosition.z - position.z);
                float wayDist = sqrtf(way.LengthSquared());
                if (wayDist < 0.000001f) {
                    wayDist = 0.000001f;
                }
                way *= 1.0f / wayDist;
                if (wayDist >
                    toKingDist - m_kingAvoidDistance * GetCurveValue(CURVE_KING_FEAR, false, m_difficulty)) {
                    float along = Dot(toKing, way);
                    if (along > 0.0f) {
                        way *= along * toKingDist;
                        way += position;
                        way -= m_kingPosition;
                        way.y = 0.0f;
                        float kingWayDist = sqrtf(way.LengthSquared());
                        if (kingWayDist < m_kingAvoidDistance * GetCurveValue(CURVE_KING_FEAR, false, m_difficulty)
                            && toKingDist >
                            m_kingAvoidDistance * GetCurveValue(CURVE_KING_FEAR, false, m_difficulty)) {
                            score -= 1000.0f;
                        }
                    }
                }
            }
            if (score > bestScore) {
                bestScore = score;
                best = handle;
            }
        }
    }
    m_target = best;
    GameObject* target = GetObject(m_target);
    m_targetObject = target;
    if (target != 0) {
        Vector3 destination(RwFrameGetLTM(target->m_frame)->pos);
        if (target->GetType() == GOT_TP_PLAYER) {
            // Away from a player
            destination = position + (position - destination);
        }
        m_goal = destination;
        m_hasGoal = true;
    }
}

// 0x800E8558
// Walks to m_goal, steering round walls
void IThink_TP_Player::WalkToTarget(IMoveBiPed* a_mover) {
    RestoreTarget(a_mover);
    if (m_hasGoal) {
        RwFrame* frame = GetOwner()->m_frame;
        Vector3 position(frame->modelling.pos.x, 0.0f, frame->modelling.pos.z);
        if (sqrtf((m_goal - position).LengthSquared()) < 0.3f) {
            m_hasGoal = false;
        }
        if (m_hasGoal) {
            a_mover->SetTarget(&m_goal);
            a_mover->SetFlags(MOVE_STATE_TO_TARGET);
        }
    } else {
        a_mover->SetFlags(0);
    }
    a_mover->ClearScriptFlags(MOVE_OPT_TOP_SPEED);
    a_mover->SetTopSpeed(m_topSpeed);
    SteerAroundWalls(a_mover, false, -1.0f);
}

// 0x800E876C
// Leftover: no script makes jellyfish follow, so this gives (0, 0, 0) and the "centre" weights
// measure from there
Vector3 IThink_TP_Player::GetFollowersCentre() {
    Vector3 sum;
    sum.x = sum.y = sum.z = 0.0f;
    int count = 0;
    SBLevel* world = static_cast<SBLevel*>(GetOwner()->m_world);
    for (int i = 0; i < world->m_jellyfish.m_size; i++) {
        GameObjectHandle handle = world->m_jellyfish[i];
        GameObject* object = GetObject(handle);
        if (object != 0) {
            IThink_Jellyfish* jellyfish = static_cast<IThink_Jellyfish*>(object->m_think);
            if (jellyfish != 0 && jellyfish->m_state == TP_JELLYFISH_FOLLOWING) {
                count++;
                RwMatrixTag* matrix = RwFrameGetLTM(object->m_frame);
                sum.x += matrix->pos.x;
                sum.y += matrix->pos.y;
                sum.z += matrix->pos.z;
            }
        }
    }
    if (count > 0) {
        float scale = 1.0f / (float)count;
        return Vector3(sum.x * scale, sum.y * scale, sum.z * scale);
    }
    return sum;
}

// 0x800E88D4
void IThink_TP_Player::StepScripted(float a_dt) {
    GameObject* object = GetOwner();
    IAnimate* anim = object->m_animate;
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(object->m_move);
    m_animController.BeginUpdate(anim);
    BlendMovementAnims(mover, anim);
    m_animController.EndUpdate();
}

// 0x800E8B28
void IThink_TP_Player::NameAnimations() {
    m_anims[ANIM_FLUTE_IDLE].m_flags = ANIM_CYCLE;
    m_anims[ANIM_FLUTE_IDLE].m_name = "FluteIdle";
    m_anims[ANIM_FLUTE_WALK].m_flags = ANIM_CYCLE;
    m_anims[ANIM_FLUTE_WALK].m_name = "FluteWalk";
    m_anims[ANIM_FLUTE_RUN].m_flags = ANIM_CYCLE;
    m_anims[ANIM_FLUTE_RUN].m_name = "FluteRun";
    m_anims[ANIM_FLUTE_JUMP].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[ANIM_FLUTE_JUMP].m_blendInTime = 0.0f;
    m_anims[ANIM_FLUTE_JUMP].m_blendOutTime = 20.0f;
    m_anims[ANIM_FLUTE_JUMP].m_name = "FluteJump";
    m_anims[ANIM_NET_IDLE].m_flags = ANIM_CYCLE;
    m_anims[ANIM_NET_IDLE].m_name = "NetIdle";
    m_anims[ANIM_NET_RUN].m_flags = ANIM_CYCLE;
    m_anims[ANIM_NET_RUN].m_name = "NetRun";
    m_anims[ANIM_NET_FALL].m_blendInTime = 0.0f;
    m_anims[ANIM_NET_FALL].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[ANIM_NET_FALL].m_blendOutTime = 0.4f;
    m_anims[ANIM_NET_FALL].m_name = "NetFall";
    m_anims[ANIM_NET_ZAP].m_blendInTime = 0.0f;
    m_anims[ANIM_NET_ZAP].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[ANIM_NET_ZAP].m_blendOutTime = 0.4f;
    m_anims[ANIM_NET_ZAP].m_name = "NetZap";
    m_anims[ANIM_NET_SWIPE].m_blendInTime = 0.2f;
    m_anims[ANIM_NET_SWIPE].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[ANIM_NET_SWIPE].m_blendOutTime = 0.4f;
    m_anims[ANIM_NET_SWIPE].m_name = "NetSwipe";
}

// 0x800E8C8C
// TP_PlayerGetJellyfish()
int gmfTP_PlayerGetJellyfish(gmThread* a_thread) {
    IThink_TP_Player* part = GetThisTPPlayer(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt(part->m_jellyfishCaught);
    return GM_OK;
}

// 0x800E8D50
// TP_PlayerModJellyfish(count)
int gmfTP_PlayerModJellyfish(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(count, 0);
    IThink_TP_Player* part = GetThisTPPlayer(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    part->m_jellyfishCaught += count;
    return GM_OK;
}

static inline void SetScripted(IThink_TP_Player* part, int on) {
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(part->GetOwner()->m_move);
    if (on != 0) {
        part->m_savedScriptFlags = mover->GetScriptFlags();
        mover->SetScriptFlags(MOVE_OPT_UNSCALED);
        mover->SetTopSpeed(part->m_topSpeed);
    } else {
        mover->SetScriptFlags(part->m_savedScriptFlags);
        mover->SetTopSpeed(0.0f);
    }
    mover->SetFlags(0);
    part->m_isScripted = on != 0;
}

// 0x800E8E1C
// TP_PlayerSetScriptedState(on)
int gmfTP_PlayerSetScriptedState(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(on, 0);
    IThink_TP_Player* part = GetThisTPPlayer(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    if ((on != 0) != part->m_isScripted) {
        SetScripted(part, on);
    }
    return GM_OK;
}

// 0x800E8FB0
// TP_PlayerIsPiper()
int gmfTP_PlayerIsPiper(gmThread* a_thread) {
    IThink_TP_Player* part = GetThisTPPlayer(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt(part->m_isPiper != 0);
    return GM_OK;
}

// 0x800E9080
// TP_PlayerGetPiperCooling(): the fraction of the cooldown left
int gmfTP_PlayerGetPiperCooling(gmThread* a_thread) {
    IThink_TP_Player* part = GetThisTPPlayer(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    float cooling = part->m_fluteCooldown > 0.0f ? part->m_fluteCooldown / part->m_fluteCooldownTime : 0.0f;
    a_thread->PushFloat(cooling);
    return GM_OK;
}

// 0x800E9158
// TP_PlayerSetDepot(cageName)
int gmfTP_PlayerSetDepot(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(name, 0);
    IThink_TP_Player* part = GetThisTPPlayer(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    String depotName(name);
    if (depotName.Length() > 0) {
        part->m_depot = part->IComponent::m_owner->m_world->FindObject(depotName.m_chars);
    } else {
        part->m_depot = 0;
    }
    return GM_OK;
}

// 0x800E9260
void BindTPLib(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_TPLib, ARRAY_SIZE(s_TPLib));
}

gmFunctionEntry s_TPLib[6] = {
    {"TP_PlayerGetJellyfish", gmfTP_PlayerGetJellyfish},
    {"TP_PlayerModJellyfish", gmfTP_PlayerModJellyfish},
    {"TP_PlayerSetScriptedState", gmfTP_PlayerSetScriptedState},
    {"TP_PlayerIsPiper", gmfTP_PlayerIsPiper},
    {"TP_PlayerGetPiperCooling", gmfTP_PlayerGetPiperCooling},
    {"TP_PlayerSetDepot", gmfTP_PlayerSetDepot},
};
