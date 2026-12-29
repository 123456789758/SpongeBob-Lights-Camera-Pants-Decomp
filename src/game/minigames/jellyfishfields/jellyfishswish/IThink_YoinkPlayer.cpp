// Jellyfish Swish: The player: it walks the platform from a pad or by an AI, bungee jumps off the edge,
// catches jellyfish with its net and flings them into the bins, and draws the kelp rope. With its
// script function.
// The file name is made up (the original's isn't known). The gmf function is named after its script
// function (real); the other names are made up. Unknown things keep their address names.

#include "game/system/SBLevel.h"
#include "game/minigames/jellyfishfields/jellyfishswish/IThink_YoinkPlayer.h"
#include "game/minigames/jellyfishfields/jellyfishswish/IThink_Yoink_Manager.h"
#include "game/effects/FxP2P.h"
#include "game/rendering/Viewport.h"
#include "engine/system/GameLoop.h"
#include "engine/input/Gamepad.h"
#include "engine/animation/AnimBlender.h"
#include "engine/objects/parts/Module.h"
#include "engine/objects/parts/IMoveBiPed.h"
#include "engine/objects/parts/IMoveSpline.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/camera/FollowCameraMode.h"
#include "engine/objects/parts/IMoveJitter.h"
#include "engine/world/Zone.h"
#include "engine/math/MatrixUtil.h"
#include "engine/memory/EngineHeap.h"
#include "engine/math/Vector3Normalize.h"
#include "engine/util/Construct.h"
#include "game/system/GameObjectType.h"
#include "gmCallScript.h"
#include "gmMachine.h"
#include "gmThread.h"
#include "engine/macros.h"
#include "engine/scripts/ScriptThis.h"
#include "engine/objects/parts/MoveHelpers.h"
#include <new>

inline Vector3::Vector3() {}

extern signed char g_p2pStateFlag;

extern "C" RwMatrixTag* RwMatrixOptimize(RwMatrixTag* m, const void* tolerance);

// A RenderWare vector as the engine's own type
inline Vector3& ToVector3(RwV3d& a_vector) {
    return *reinterpret_cast<Vector3*>(&a_vector);
}

// 0 without the animation; the phase goes from 0 to 1
inline float GetPhaseOf(const AnimControllerEntry& a_anim) {
    return a_anim.m_blend != 0 ? a_anim.m_blend->GetPhase() : 0.0f;
}

inline void SetPlaySpeed(const AnimControllerEntry& a_anim, float a_speed) {
    if (a_anim.m_blend != 0) {
        a_anim.m_blend->m_speed = a_speed;
    }
}

// Along its own axes
inline void ScaleMatrix(RwMatrixTag* a_matrix, float a_x, float a_y, float a_z) {
    a_matrix->right.x *= a_x;
    a_matrix->right.y *= a_x;
    a_matrix->right.z *= a_x;
    a_matrix->up.x *= a_y;
    a_matrix->up.y *= a_y;
    a_matrix->up.z *= a_y;
    a_matrix->at.x *= a_z;
    a_matrix->at.y *= a_z;
    a_matrix->at.z *= a_z;
    RwMatrixOptimize(a_matrix, 0);
}

// Moves the matrix first
inline void PlaceObject(GameObject* a_object, RwMatrixTag* a_matrix, const Vector3& a_position) {
    ToVector3(a_matrix->pos) = a_position;
    PlaceObject(a_object, a_matrix);
}

IThink_YoinkPlayer::IThink_YoinkPlayer() {
}

// 0x8024A39C
IThink_YoinkPlayer::~IThink_YoinkPlayer() {
}

// 0x8024A420
IThink_YoinkPlayer* CreateIThink_YoinkPlayer(GameObject* a_object, Yoink_PlayerData* a_data) {
    IThink_YoinkPlayer* player = (IThink_YoinkPlayer*)MemAlloc(sizeof(IThink_YoinkPlayer), 0);
    ConstructAt(player);
    player->SetOwner(a_object);
    player->SetUp(a_data, true);
    player->m_state = IThink_YoinkPlayer::STATE_PLAYING;
    player->m_settings.m_frontLimitName = a_data->m_frontLimitName;
    player->m_settings.m_rightLimitName = a_data->m_rightLimitName;
    player->m_settings.m_leftLimitName = a_data->m_leftLimitName;
    player->m_settings.m_lowerLimitName = a_data->m_lowerLimitName;
    player->m_settings.m_startMatrix = GetRenderMatrix(a_object);
    player->m_settings.m_managerName = a_data->m_managerName;
    player->m_settings.m_netHeadBoneName = a_data->m_netHeadBoneName;
    player->m_settings.unk8C = a_data->unkDC;
    player->m_settings.m_catchRadius = a_data->m_catchRadius;
    player->m_settings.unk94 = a_data->unkE4;
    player->m_settings.unk9C = a_data->unkE8;
    player->m_settings.unkA0 = a_data->unkEC;
    player->m_settings.m_jumpDistance = a_data->m_jumpDistance;
    player->m_settings.m_diveTime = a_data->m_diveTime;
    player->m_settings.m_swipeTime = a_data->m_swipeTime;
    player->m_settings.m_stretch = a_data->m_stretch;
    player->m_settings.m_reboundAcceleration = a_data->m_reboundAcceleration;
    player->m_settings.m_landSlowTime = a_data->m_landSlowTime;
    player->m_settings.m_landAnimLead = a_data->m_landAnimLead;
    player->m_settings.m_pinTemplate = a_data->m_pinTemplate;
    player->m_settings.m_ropeTieOffName = a_data->m_ropeTieOffName;
    player->m_settings.m_ropeBoneName = a_data->m_ropeBoneName;
    player->m_settings.m_ropeEffectName = a_data->m_ropeEffectName;
    player->m_settings.m_catchStart = a_data->m_catchStart;
    player->m_settings.m_catchEnd = a_data->m_catchEnd;
    player->m_settings.m_flingPhase = a_data->m_flingPhase;
    player->m_settings.m_swipeSpeed = a_data->m_swipeSpeed;
    player->m_settings.m_pushSpeed = a_data->m_pushSpeed;
    BindYoinkPlayerLib(g_scriptMachine);
    return player;
}

// 0x8024A608
void IThink_YoinkPlayer::Release() {
    this->~IThink_YoinkPlayer();
    MemFree(this);
}

// 0x8024A64C
// Finds its markers, registers with the manager and takes the rope effect
bool IThink_YoinkPlayer::Activate() {
    IThinkPlayer::Activate();
    GameObject* marker = GetPlayerObject()->m_world->FindObject(m_settings.m_frontLimitName);
    if (marker != 0) {
        m_settings.m_frontLimit = ToVector3(marker->m_frame->modelling.pos);
    }
    marker = GetPlayerObject()->m_world->FindObject(m_settings.m_leftLimitName);
    if (marker != 0) {
        m_settings.m_leftLimit = ToVector3(marker->m_frame->modelling.pos);
    }
    marker = GetPlayerObject()->m_world->FindObject(m_settings.m_rightLimitName);
    if (marker != 0) {
        m_settings.m_rightLimit = ToVector3(marker->m_frame->modelling.pos);
    }
    marker = GetPlayerObject()->m_world->FindObject(m_settings.m_lowerLimitName);
    if (marker != 0) {
        m_settings.m_lowerLimit = ToVector3(marker->m_frame->modelling.pos);
    }
    marker = GetPlayerObject()->m_world->FindObject(m_settings.m_ropeTieOffName);
    if (marker != 0) {
        m_settings.m_ropeTieOff = ToVector3(marker->m_frame->modelling.pos);
    }
    GameObject* manager = GetPlayerObject()->m_world->FindObject(m_settings.m_managerName);
    if (manager != 0 && manager->GetType() == GOT_YOINK_MANAGER) {
        m_settings.m_manager = manager;
        IThink_Yoink_Manager* yoinkManager = static_cast<IThink_Yoink_Manager*>(manager->m_think);
        yoinkManager->AddPlayer(GameObjectHandle(GetPlayerObject()));
    }
    if (m_settings.m_ropeEffectName != 0) {
        ResourceFile* resource = FindResource(m_settings.m_ropeEffectName);
        if (resource != 0) {
            m_settings.m_rope = static_cast<FxP2P*>(resource->GetData());
        }
    }
    return true;
}

// 0x8024A800
void IThink_YoinkPlayer::Deactivate() {
    m_settings.m_rope = 0;
    IThinkPlayer::Deactivate();
}

// 0x8024A828
// From the tie-off over the belaying pin to the player, or straight there if the pin is hidden or lower
void Yoink_DrawRope(IRender* a_render) {
    GameObject* object = a_render->IComponent::m_owner;
    IThink_YoinkPlayer* player = static_cast<IThink_YoinkPlayer*>(object->m_think);
    if (player->m_settings.m_rope != 0 && player->m_settings.m_ropeBone >= 0 && object->m_animate != 0) {
        GameObject* pin = GetObject(player->m_jump.m_pin);
        if (pin != 0) {
            IRender* pinModel = pin->m_render;
            if (pinModel != 0) {
                Vector3 body = object->m_animate->GetBonePosition(player->m_settings.m_ropeBone, false);
                g_p2pStateFlag = -1;
                bool isStraight = !pinModel->m_enabled;
                if (!isStraight) {
                    const RwMatrixTag& pinMatrix = pin->m_frame->modelling;
                    Vector3 pinTop = pinMatrix.pos;
                    Vector3 offset = pinMatrix.up;
                    offset *= 0.65f;
                    pinTop += offset;
                    pinTop.z += 0.1f;
                    if (pinTop.y > body.y) {
                        float textureRepeat = player->m_settings.m_rope->m_textureRepeat;
                        Vector3 toTieOff(pinTop.x - player->m_settings.m_ropeTieOff.x,
                                         pinTop.y - player->m_settings.m_ropeTieOff.y,
                                         pinTop.z - player->m_settings.m_ropeTieOff.z);
                        Vector3 toBody;
                        toBody.z = body.z - pinTop.z;
                        toBody.y = body.y - pinTop.y;
                        toBody.x = body.x - pinTop.x;
                        float tieOffLength = VectorLength(toTieOff);
                        float bodyLength = VectorLength(toBody);
                        player->m_settings.m_rope->m_textureOffset = 0.0f;
                        player->m_settings.m_rope->m_textureRepeat =
                            textureRepeat * (tieOffLength / (tieOffLength + bodyLength));
                        player->m_settings.m_rope->SetStart(&player->m_settings.m_ropeTieOff);
                        player->m_settings.m_rope->SetEnd(reinterpret_cast<RwV3d*>(&pinTop));
                        player->m_settings.m_rope->Update(0.001f);
                        player->m_settings.m_rope->Draw();
                        player->m_settings.m_rope->m_textureOffset =
                            textureRepeat * (tieOffLength / (tieOffLength + bodyLength));
                        player->m_settings.m_rope->m_textureRepeat =
                            textureRepeat * (bodyLength / (tieOffLength + bodyLength));
                        player->m_settings.m_rope->SetStart(reinterpret_cast<RwV3d*>(&pinTop));
                        player->m_settings.m_rope->SetEnd(reinterpret_cast<RwV3d*>(&body));
                        player->m_settings.m_rope->Update(0.001f);
                        player->m_settings.m_rope->Draw();
                        player->m_settings.m_rope->m_textureRepeat = textureRepeat;
                    } else {
                        isStraight = true;
                    }
                }
                if (isStraight) {
                    player->m_settings.m_rope->m_textureOffset = 0.0f;
                    player->m_settings.m_rope->SetStart(&player->m_settings.m_ropeTieOff);
                    player->m_settings.m_rope->SetEnd(reinterpret_cast<RwV3d*>(&body));
                    player->m_settings.m_rope->Update(0.001f);
                    player->m_settings.m_rope->Draw();
                }
                g_p2pStateFlag = 0;
            }
        }
    }
}

// 0x8024ACE8
void IThink_YoinkPlayer::Update(float a_dt) {
    if (m_jump.m_isJumping) {
        UpdateJump(a_dt);
    } else {
        switch (m_state) {
            case STATE_PLAYING:
                UpdateWalking(a_dt);
                break;
            case STATE_SCRIPTED:
            default:
                UpdateScripted(a_dt);
                break;
        }
        CheckEdge(a_dt);
    }
    if (m_settings.m_ropeBone < 0) {
        m_settings.m_ropeBone = GetPlayerObject()->GetOrCreateHierarchy()->FindBoneId(m_settings.m_ropeBoneName);
    }
    if (GetObject(m_jump.m_pin) == 0) {
        GameObject* pin = GetPlayerObject()->m_world->CreateObject(
            m_settings.m_pinTemplate, 0, GetPlayerObject()->m_zones[0]->m_data->m_name, true);
        m_jump.m_pin = pin;
        if (pin != 0 && pin->m_render != 0) {
            pin->m_render->Enable(false);
        }
    }
}

// 0x8024AE30
// Players jumping next to it push it back
void IThink_YoinkPlayer::UpdateWalking(float a_dt) {
    GameObject* object = GetPlayerObject();
    IAnimate* animate;
    ICollide* collision;
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(object->m_move);
    animate = object->m_animate;
    collision = object->m_collide;
    UpdateTopSpeed(&m_anims[ANIM_RUN]);
    if (m_padIndex >= 0) {
        Viewport* view = ViewportAt(m_viewIndex);
        Camera* camera = view != 0 ? view->GetCamera() : 0;
        Gamepad* pad = g_input->GetPad(m_padIndex, INPUT_GAME);
        if (pad != 0) {
            float stickX = (float)pad->GetAxis(0) / 127.0f;
            float stickY = (float)pad->GetAxis(1) / 127.0f;
            if (camera != 0) {
                RwMatrixTag* ltm = RwFrameGetLTM(camera->m_frame);
                Vector3 right(ltm->right);
                Vector3 at(ltm->at);
                Vector3 move(0.0f, 0.0f, 0.0f);
                Vector3 flat;
                flat = at;
                flat.y = 0.0f;
                Normalize(flat);
                flat *= -stickY;
                move += flat;
                flat = right;
                flat.y = 0.0f;
                Normalize(flat);
                flat *= -stickX;
                move += flat;
                move *= m_topSpeed;
                float rate = m_animController.m_playSpeed;
                float speed = rate * sqrtf(move.LengthSquared());
                if (speed > m_topSpeed * rate) {
                    speed = m_topSpeed * rate;
                }
                if (speed < m_topSpeed / 10.0f) {
                    speed = 0.0f;
                }
                NormalizeVector(&move);
                mover->SetTopSpeed(speed);
                bool isRunningToEdge = false;
                if (!m_jump.m_isAtEdge && pad->IsHeld(IThink_YoinkPlayer::BUTTON_JUMP)) {
                    mover->SetTopSpeed(m_topSpeed);
                    isRunningToEdge = true;
                    move = Vector3(0.0f, 0.0f, 1.0f);
                    speed = 1.0f;
                }
                if (!isRunningToEdge && collision != 0) {
                    SBLevel* world =
                        static_cast<SBLevel*>(object->m_world);
                    for (int i = 0; i < world->m_playerObjects.m_size; i++) {
                        GameObject* other = GetObjectCopy(world->m_playerObjects[i]);
                        if (other != 0 && other != object &&
                            IsTouching(collision, other->m_collide) &&
                            static_cast<IThink_YoinkPlayer*>(other->m_think)->m_jump.m_isJumping) {
                            Vector3 push(0.0f, 0.0f, -m_settings.m_pushSpeed);
                            push *= a_dt;
                            mover->MoveBy(&push, 1);
                            if (move.z > 0.0f) {
                                move.z = 0.0f;
                            }
                        }
                    }
                }
                if (speed > 1e-6f) {
                    mover->SetTarget(&move);
                    mover->SetFlags(MOVE_STATE_TO_TARGET);
                } else if (mover->GetSpeed() > 1e-6f) {
                    mover->SetFlags(0);
                } else {
                    move = ToVector3(m_settings.m_startMatrix.m_matrix.at);
                    mover->SetTarget(&move);
                    mover->SetFlags(MOVE_STATE_TURN_TO_TARGET);
                }
            }
            if (pad->IsHeld(IThink_YoinkPlayer::BUTTON_JUMP)) {
                StartJump();
            }
        } else {
            mover->SetFlags(0);
        }
        m_animController.BeginUpdate(animate);
        BlendWalkAnims(mover, animate);
        m_animController.EndUpdate();
    } else {
        UpdateAI(a_dt);
        m_animController.BeginUpdate(animate);
        BlendWalkAnims(mover, animate);
        m_animController.EndUpdate();
    }
}

// 0x8024B7B0
void IThink_YoinkPlayer::UpdateScripted(float a_dt) {
    IAnimate* animate = GetPlayerObject()->m_animate;
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(GetPlayerObject()->m_move);
    m_animController.BeginUpdate(animate);
    BlendWalkAnims(mover, animate);
    m_animController.EndUpdate();
}

// 0x8024B818
// Dives off the edge, falls, swipes, rebounds, lands and flings (PHASE_*)
void IThink_YoinkPlayer::UpdateJump(float a_dt) {
    GameObject* object = GetPlayerObject();
    IAnimate* animate;
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(object->m_move);
    animate = object->m_animate;
    mover->SetFlags(0);
    GameObject* pin = GetObject(m_jump.m_pin);
    if (pin == 0) {
        SetScriptedState(STATE_PLAYING);
        return;
    }
    switch (m_jump.m_phase) {
        case IThink_YoinkPlayerJump::PHASE_START: {
            m_jump.m_startPosition = ToVector3(object->m_frame->modelling.pos);
            m_jump.m_edgePosition = m_jump.m_startPosition;
            PlaceObject(object, &m_settings.m_startMatrix.m_matrix, m_jump.m_startPosition);
            Vector3 ahead = ToVector3(m_settings.m_startMatrix.m_matrix.at);
            ahead *= m_settings.m_jumpDistance;
            m_jump.m_edgePosition += ahead;
            m_jump.m_time = 0.0f;
            m_jump.m_phase = IThink_YoinkPlayerJump::PHASE_DIVE;
            mover->SetGravityEnabled(false);
            StartAnim(m_anims[ANIM_START_JUMP], animate);
            CallScript("OnJump");
            break;
        }
        case IThink_YoinkPlayerJump::PHASE_DIVE: {
            m_jump.m_time += a_dt;
            float fraction = m_jump.m_time / m_settings.m_diveTime;
            if (fraction > 0.5f) {
                m_jump.m_phase = IThink_YoinkPlayerJump::PHASE_FALL;
                m_jump.m_position = m_jump.m_edgePosition;
                m_jump.m_velocityY = 0.0f;
                m_jump.m_hasSwiped = false;
                Vector3 gravity = *mover->GetGravityVector();
                float gravityStrength = VectorLength(gravity);
                float fallTime =
                    sqrtf(fabsf(m_jump.m_position.y - m_settings.m_lowerLimit.y) / (0.5f * gravityStrength));
                m_jump.m_stretchScale = fallTime * (gravityStrength * fallTime);
            }
            Matrix matrix = m_settings.m_startMatrix.m_matrix;
            RotateAboutX(&matrix, 3.1415927f * ((1.0f - cosf(3.1415927f * fraction)) / 2.0f));
            fraction /= 0.5f;
            if (fraction > 1.0f) {
                fraction = 1.0f;
            }
            PlaceObject(object, &matrix, m_jump.m_edgePosition * fraction + m_jump.m_startPosition * (1.0f - fraction));
            PlayAnim(m_anims[ANIM_START_JUMP], animate);
            matrix = pin->GetMatrix();
            TransformRemoveScale(reinterpret_cast<Transform*>(&matrix), 0);
            ToVector3(matrix.pos) =
                Vector3(m_jump.m_startPosition.x, m_jump.m_startPosition.y - 0.25f, m_jump.m_startPosition.z);
            if (fraction < 0.01f) {
                fraction = 0.01f;
            }
            ScaleMatrix(&matrix, fraction, fraction, fraction);
            PlaceObject(pin, &matrix);
            if (pin->m_render != 0) {
                pin->m_render->Enable(true);
            }
            break;
        }
        case IThink_YoinkPlayerJump::PHASE_FALL: {
            m_jump.m_time += a_dt;
            float fraction = m_jump.m_time / m_settings.m_diveTime;
            if (fraction > 1.0f) {
                if (m_padIndex > -1) {
                    Gamepad* pad = g_input->GetPad(m_padIndex, INPUT_GAME);
                    //! @bug: pad is NULL when the controller is unplugged, and isn't checked (walking does).
                    //! Unplugging it during a jump, before the button is let go to swing the net, crashes
                    //! the game here once the player is falling head first. The level has a check for
                    //! unplugged controllers (SBLevel::HasPadError), but nothing uses it
#if FIX_BUGS
                    if (pad != 0 && !pad->IsHeld(IThink_YoinkPlayer::BUTTON_JUMP) &&
                        m_anims[ANIM_SWING_NET].m_anim != 0)
#else
                    if (!pad->IsHeld(IThink_YoinkPlayer::BUTTON_JUMP) && m_anims[ANIM_SWING_NET].m_anim != 0)
#endif
                    {
                        m_jump.m_hasSwiped = true;
                        m_jump.m_phase = IThink_YoinkPlayerJump::PHASE_SWIPE;
                        StartAnim(m_anims[ANIM_SWING_NET], animate);
                        CallScript("OnSwipe");
                    }
                } else {
                    GameObject* jellyfish = GetObject(m_target.m_jellyfish);
                    GameObject* manager;
                    if (jellyfish != 0 && (manager = GetObject(m_settings.m_manager)) != 0 &&
                        manager->GetType() == GOT_YOINK_MANAGER) {
                        float netY = m_jump.m_position.y;
                        float time = m_settings.m_swipeTime;
                        if (m_anims[ANIM_SWING_NET].m_anim != 0) {
                            time = 0.5f * GetAnimDuration(m_anims[ANIM_SWING_NET]) / m_settings.m_swipeSpeed;
                        }
                        netY += 0.5f * m_jump.m_velocityY * time;
                        netY -= 1.2f;
                        if (netY < jellyfish->m_frame->modelling.pos.y &&
                            m_anims[ANIM_SWING_NET].m_anim != 0) {
                            m_jump.m_hasSwiped = true;
                            m_jump.m_phase = IThink_YoinkPlayerJump::PHASE_SWIPE;
                            m_animController.BeginUpdate(animate);
                            m_animController.FadeOutAll(0.01f);
                            m_anims[ANIM_SWING_NET].m_weight = 1.0f;
                            SetPlaySpeed(m_anims[ANIM_SWING_NET], m_settings.m_swipeSpeed);
                            m_animController.EndUpdate();
                            CallScript("OnSwipe");
                        }
                    }
                }
                m_jump.m_time = m_settings.m_diveTime;
                fraction = 1.0f;
                PlayAnim(m_anims[ANIM_FALL], animate);
            } else {
                m_animController.BeginUpdate(animate);
                m_anims[ANIM_START_JUMP].m_weight = 1.0f;
                if (m_anims[ANIM_START_JUMP].m_blend != 0) {
                    m_anims[ANIM_START_JUMP].m_blend->SetPhase(fraction);
                }
                m_animController.EndUpdate();
            }
            float gravityStrength = VectorLength(*mover->GetGravityVector());
            m_jump.m_velocityY -= a_dt * gravityStrength;
            m_jump.m_position.y += m_jump.m_velocityY * a_dt;
            Matrix matrix = m_settings.m_startMatrix.m_matrix;
            RotateAboutX(&matrix, 3.1415927f * ((1.0f - cosf(3.1415927f * fraction)) / 2.0f));
            PlaceObject(object, &matrix, m_jump.m_position);
            if (m_jump.m_position.y < m_settings.m_lowerLimit.y) {
                m_jump.m_phase = IThink_YoinkPlayerJump::PHASE_END_BOUNCE;
                //! @bug: the player's script names its function OnSlowStop, so it never runs (it only prints)
#if FIX_BUGS
                CallScript("OnSlowStop");
#else
                CallScript("OnSlowToStop");
#endif
                StartAnim(m_anims[ANIM_END_BOUNCE], animate);
            }
            if (m_jump.m_phase != IThink_YoinkPlayerJump::PHASE_FALL) {
                m_jump.m_slowFromVelocity = m_jump.m_velocityY;
                m_jump.m_stretchScale = fabsf(m_jump.m_velocityY) / m_jump.m_stretchScale;
            }
            PlayAnim(m_anims[ANIM_FALL], animate);
            break;
        }
        case IThink_YoinkPlayerJump::PHASE_SWIPE: {
            m_animController.BeginUpdate(animate);
            m_anims[ANIM_SWING_NET].m_weight = 1.0f;
            SetPlaySpeed(m_anims[ANIM_SWING_NET], m_settings.m_swipeSpeed);
            m_animController.EndUpdate();
            float phase = GetPhaseOf(m_anims[ANIM_SWING_NET]);
            if (phase > 0.975f) {
                m_jump.m_phase = IThink_YoinkPlayerJump::PHASE_REBOUND;
                CallScript("OnRebound");
                phase = 1.0f;
            }
            float time = m_settings.m_swipeTime;
            if (m_anims[ANIM_SWING_NET].m_anim != 0) {
                time = 0.5f * GetAnimDuration(m_anims[ANIM_SWING_NET]) / m_settings.m_swipeSpeed;
            }
            float slowing = m_jump.m_slowFromVelocity / time;
            m_jump.m_velocityY -= slowing * a_dt;
            float sine = sinf(3.1415927f * phase);
            m_jump.m_position.y += m_jump.m_velocityY * a_dt;
            Matrix matrix = m_settings.m_startMatrix.m_matrix;
            RotateAboutX(&matrix, 3.1415927f);
            ToVector3(matrix.pos) = m_jump.m_position;
            TransformRemoveScale(reinterpret_cast<Transform*>(&matrix), 0);
            ScaleMatrix(&matrix, 1.0f, m_jump.m_stretchScale * (sine * m_settings.m_stretch) + 1.0f, 1.0f);
            PlaceObject(object, &matrix);
            if (m_jump.m_netHeadBone >= 0) {
                if (phase > m_settings.m_catchStart && phase < m_settings.m_catchEnd) {
                    Vector3 position = animate->GetBonePosition(m_jump.m_netHeadBone, false);
                    float radius = m_settings.m_catchRadius + GetCurveValue(0, false, m_difficulty);
                    GameObject* manager = GetObject(m_settings.m_manager);
                    if (manager != 0 && manager->GetType() == GOT_YOINK_MANAGER) {
                        static_cast<IThink_Yoink_Manager*>(manager->m_think)->CatchJellyfish(radius, &position, object);
                    }
                }
            } else {
                m_jump.m_netHeadBone = object->GetOrCreateHierarchy()->FindBoneId(m_settings.m_netHeadBoneName);
            }
            break;
        }
        case IThink_YoinkPlayerJump::PHASE_END_BOUNCE: {
            PlayAnim(m_anims[ANIM_END_BOUNCE], animate);
            float phase = GetPhaseOf(m_anims[ANIM_END_BOUNCE]);
            if (phase > 0.975f) {
                m_jump.m_phase = IThink_YoinkPlayerJump::PHASE_REBOUND;
                CallScript("OnRebound");
                phase = 1.0f;
            } else if (phase > 0.5f) {
                if (m_jump.m_isBottomOutPending) {
                    m_jump.m_isBottomOutPending = false;
                    CallScript("OnBottomOut");
                }
            } else {
                m_jump.m_isBottomOutPending = true;
            }
            float time = m_settings.m_swipeTime;
            if (m_anims[ANIM_END_BOUNCE].m_anim != 0) {
                time = 0.5f * GetAnimDuration(m_anims[ANIM_END_BOUNCE]);
            }
            float slowing = m_jump.m_slowFromVelocity / time;
            m_jump.m_velocityY -= slowing * a_dt;
            float sine = sinf(3.1415927f * phase);
            m_jump.m_position.y += m_jump.m_velocityY * a_dt;
            Matrix matrix = m_settings.m_startMatrix.m_matrix;
            RotateAboutX(&matrix, 3.1415927f);
            ToVector3(matrix.pos) = m_jump.m_position;
            TransformRemoveScale(reinterpret_cast<Transform*>(&matrix), 0);
            ScaleMatrix(&matrix, 1.0f, sine * m_settings.m_stretch + 1.0f, 1.0f);
            PlaceObject(object, &matrix);
            break;
        }
        case IThink_YoinkPlayerJump::PHASE_REBOUND: {
            m_jump.m_velocityY += m_settings.m_reboundAcceleration * a_dt;
            m_jump.m_position.y += m_jump.m_velocityY * a_dt;
            Matrix matrix = m_settings.m_startMatrix.m_matrix;
            RotateAboutX(&matrix, 3.1415927f);
            PlaceObject(object, &matrix, m_jump.m_position);
            if (m_jump.m_position.y > m_jump.m_edgePosition.y) {
                m_jump.m_phase = IThink_YoinkPlayerJump::PHASE_SLOW;
                m_jump.m_slowFromVelocity = m_jump.m_velocityY;
                float time = m_settings.m_landSlowTime;
                float slowing = fabsf(m_jump.m_slowFromVelocity) / time;
                m_jump.m_peakY = m_jump.m_velocityY * time - 0.5f * slowing * (time * time);
                m_jump.m_peakY += m_jump.m_edgePosition.y;
                CallScript("OnSlowToLand");
            }
            PlayAnim(m_anims[ANIM_REBOUND], animate);
            break;
        }
        case IThink_YoinkPlayerJump::PHASE_SLOW: {
            float slowing = m_jump.m_slowFromVelocity / m_settings.m_landSlowTime;
            m_jump.m_velocityY -= slowing * a_dt;
            m_jump.m_position.y += m_jump.m_velocityY * a_dt;
            float fraction =
                (m_jump.m_position.y - m_jump.m_edgePosition.y) / (m_jump.m_peakY - m_jump.m_edgePosition.y);
            Vector3 position = m_jump.m_startPosition * fraction + m_jump.m_edgePosition * (1.0f - fraction);
            m_jump.m_position.x = position.x;
            m_jump.m_position.z = position.z;
            if (m_jump.m_velocityY < 0.0f) {
                m_jump.m_phase = IThink_YoinkPlayerJump::PHASE_COME_DOWN;
                float height = fabsf(m_jump.m_position.y - m_jump.m_startPosition.y);
                float gravityStrength = VectorLength(*mover->GetGravityVector());
                m_jump.m_timeToLand = sqrtf(height / (0.5f * gravityStrength));
            }
            Matrix matrix = m_settings.m_startMatrix.m_matrix;
            fraction *= 0.5f;
            fraction = 1.0f - fraction;
            RotateAboutX(&matrix, 3.1415927f * fraction);
            PlaceObject(object, &matrix, m_jump.m_position);
            PlayAnim(m_anims[ANIM_REBOUND], animate);
            break;
        }
        case IThink_YoinkPlayerJump::PHASE_COME_DOWN: {
            float fraction =
                (m_jump.m_position.y - m_jump.m_edgePosition.y) / (m_jump.m_peakY - m_jump.m_edgePosition.y);
            if (fraction > 1.0f) {
                fraction = 1.0f;
            }
            float scale = fraction;
            if (scale < 0.01f) {
                scale = 0.01f;
            }
            Matrix matrix = m_settings.m_startMatrix.m_matrix;
            fraction *= 0.5f;
            RotateAboutX(&matrix, 3.1415927f * fraction);
            float gravityStrength = VectorLength(*mover->GetGravityVector());
            m_jump.m_velocityY -= a_dt * gravityStrength;
            m_jump.m_position.y += m_jump.m_velocityY * a_dt;
            m_jump.m_position.x = m_jump.m_startPosition.x;
            m_jump.m_position.z = m_jump.m_startPosition.z;
            if (m_jump.m_timeToLand > 0.0f && m_jump.m_timeToLand < m_settings.m_landAnimLead) {
                bool carrying = false;
                GameObject* manager = GetObject(m_settings.m_manager);
                if (manager != 0 && manager->GetType() == GOT_YOINK_MANAGER) {
                    carrying = static_cast<IThink_Yoink_Manager*>(manager->m_think)->IsHoldingJellyfish(object);
                }
                if (carrying) {
                    StartAnim(m_anims[ANIM_LAND], animate);
                } else {
                    StartAnim(m_anims[ANIM_LAND_NO_THROW], animate);
                }
                m_jump.m_timeToLand = -1.0f;
            } else if (m_jump.m_position.y < m_jump.m_startPosition.y) {
                if (pin->m_render != 0) {
                    pin->m_render->Enable(false);
                }
                m_jump.m_position = m_jump.m_startPosition;
                bool carrying = false;
                GameObject* manager = GetObject(m_settings.m_manager);
                if (manager != 0 && manager->GetType() == GOT_YOINK_MANAGER) {
                    carrying = static_cast<IThink_Yoink_Manager*>(manager->m_think)->IsHoldingJellyfish(object);
                }
                PlaceObject(object, &m_settings.m_startMatrix.m_matrix, m_jump.m_startPosition);
                if (carrying) {
                    m_jump.m_phase = IThink_YoinkPlayerJump::PHASE_FLING;
                } else {
                    m_jump.m_phase = IThink_YoinkPlayerJump::PHASE_LAND_EMPTY;
                }
                CallScript("OnLand");
            }
            if (m_jump.m_timeToLand > 0.0f) {
                m_jump.m_timeToLand -= a_dt;
                PlayAnim(m_anims[ANIM_REBOUND], animate);
            }
            PlaceObject(object, &matrix, m_jump.m_position);
            matrix = pin->GetMatrix();
            TransformRemoveScale(reinterpret_cast<Transform*>(&matrix), 0);
            ScaleMatrix(&matrix, scale, scale, scale);
            PlaceObject(pin, &matrix);
            break;
        }
        case IThink_YoinkPlayerJump::PHASE_FLING:
            PlayAnim(m_anims[ANIM_LAND], animate);
            if (GetPhaseOf(m_anims[ANIM_LAND]) > m_settings.m_flingPhase) {
                GameObject* manager = GetObject(m_settings.m_manager);
                if (manager != 0 && manager->GetType() == GOT_YOINK_MANAGER) {
                    static_cast<IThink_Yoink_Manager*>(manager->m_think)->CallOnSlung(object);
                    CallScript("OnFlick");
                }
                m_jump.m_phase = IThink_YoinkPlayerJump::PHASE_FINISH_FLING;
            }
            break;
        case IThink_YoinkPlayerJump::PHASE_FINISH_FLING:
            PlayAnim(m_anims[ANIM_LAND], animate);
            if (GetPhaseOf(m_anims[ANIM_LAND]) > 0.975f) {
                mover->SetGravityEnabled(true);
                m_jump.m_isJumping = false;
                CallScript("OnJumpFinished");
                m_target.m_jellyfish = 0;
            }
            break;
        case IThink_YoinkPlayerJump::PHASE_LAND_EMPTY:
            PlayAnim(m_anims[ANIM_LAND_NO_THROW], animate);
            if (GetPhaseOf(m_anims[ANIM_LAND_NO_THROW]) > 0.975f) {
                mover->SetGravityEnabled(true);
                m_jump.m_isJumping = false;
                CallScript("OnJumpFinished");
                m_target.m_jellyfish = 0;
            }
            break;
        default:
            m_jump.m_isJumping = false;
            break;
    }
}

// 0x8024D1C8
void IThink_YoinkPlayer::StartJump() {
    if (m_jump.m_isAtEdge) {
        m_jump.m_phase = IThink_YoinkPlayerJump::PHASE_START;
        m_jump.m_isJumping = true;
    }
}

// 0x8024D1E8
void IThink_YoinkPlayer::NameAnimations() {
    m_anims[ANIM_IDLE].m_flags = ANIM_CYCLE;
    m_anims[ANIM_IDLE].m_name = "Idle";
    m_anims[ANIM_WALK].m_flags = ANIM_CYCLE;
    m_anims[ANIM_WALK].m_name = "Walk";
    m_anims[ANIM_RUN].m_flags = ANIM_CYCLE;
    m_anims[ANIM_RUN].m_name = "Run";
    m_anims[ANIM_TURN].m_flags = ANIM_CYCLE;
    m_anims[ANIM_TURN].m_name = "Turn";
    m_anims[ANIM_BUMP_LEFT].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[ANIM_BUMP_LEFT].m_name = "BumpL";
    m_anims[ANIM_BUMP_LEFT].m_blendOutTime = 0.25f;
    m_anims[ANIM_BUMP_RIGHT].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[ANIM_BUMP_RIGHT].m_name = "BumpR";
    m_anims[ANIM_BUMP_RIGHT].m_blendOutTime = 0.25f;
    m_anims[ANIM_START_JUMP].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[ANIM_START_JUMP].m_name = "StartJump";
    m_anims[ANIM_START_JUMP].m_blendOutTime = 0.5f;
    m_anims[ANIM_FALL].m_flags = ANIM_CYCLE;
    m_anims[ANIM_FALL].m_name = "Fall";
    m_anims[ANIM_SWING_NET].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[ANIM_SWING_NET].m_name = "SwingNet";
    m_anims[ANIM_SWING_NET].m_blendOutTime = 0.5f;
    m_anims[ANIM_END_BOUNCE].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[ANIM_END_BOUNCE].m_name = "EndBounce";
    m_anims[ANIM_END_BOUNCE].m_blendOutTime = 0.5f;
    m_anims[ANIM_REBOUND].m_flags = ANIM_CYCLE;
    m_anims[ANIM_REBOUND].m_name = "Rebound";
    m_anims[ANIM_LAND].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[ANIM_LAND].m_name = "Land";
    m_anims[ANIM_LAND].m_blendOutTime = 0.5f;
    m_anims[ANIM_LAND_NO_THROW].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[ANIM_LAND_NO_THROW].m_name = "LandNoThrow";
    m_anims[ANIM_LAND_NO_THROW].m_blendOutTime = 0.5f;
}

// 0x8024D3B4
void IThink_YoinkPlayer::BlendWalkAnims(IMoveBiPed* a_mover, IAnimate* a_animate) {
    const Vector3* velocity = a_mover->GetActualVelocity();
    Vector3 flat(velocity->x, 0.0f, velocity->z);
    float speed = sqrtf(flat.LengthSquared());
    if (a_mover->GetFlags() & MOVE_STATE_STOP_TO_TURN) {
        m_anims[ANIM_TURN].m_weight = 1.0f;
    } else if (m_animController.BlendBySpeed(speed, &m_anims[ANIM_IDLE], &m_anims[ANIM_WALK])) {
        if (speed > 0.001f) {
            m_anims[ANIM_WALK].m_weight = 1.0f;
            m_anims[ANIM_IDLE].m_weight = -1.0f;
            a_animate->SetMotionSpeed(speed, BONE_SET_WALK);
        }
    } else if (!m_animController.BlendBySpeed(speed, &m_anims[ANIM_WALK], &m_anims[ANIM_RUN]) &&
               m_animController.BlendBySpeed(speed, &m_anims[ANIM_RUN], 0)) {
        a_animate->SetMotionSpeed(speed, BONE_SET_RUN);
    }
}

// 0x8024D5D4
void IThink_YoinkPlayer::CheckEdge(float a_dt) {
    GameObject* object = GetPlayerObject();
    IMove* mover = object->m_move;
    m_jump.m_isAtEdge = false;
    if (mover != 0) {
        const RwMatrixTag& matrix = object->GetMatrix();
        if (matrix.pos.z > m_settings.m_frontLimit.z - 0.02f) {
            m_jump.m_isAtEdge = true;
        }
    }
}

// 0x8024D614
// Runs to where its jellyfish will be and jumps
void IThink_YoinkPlayer::UpdateAI(float a_dt) {
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(GetPlayerObject()->m_move);
    Vector3 position = ToVector3(GetPlayerObject()->m_frame->modelling.pos);
    mover->SetScriptFlags(MOVE_OPT_UNSCALED);
    mover->SetTopSpeed(m_topSpeed);
    mover->SetTurnSpeed(540.0f);
    GameObject* target = GetObject(m_target.m_jellyfish);
    RestoreTarget(mover);
    GameObject* managerObject = GetObject(m_settings.m_manager);
    if (managerObject != 0 && managerObject->GetType() == GOT_YOINK_MANAGER) {
        IThink_Yoink_Manager* manager = static_cast<IThink_Yoink_Manager*>(managerObject->m_think);
        if (!manager->IsSwimming(target)) {
            m_target.m_jellyfish = 0;
            target = 0;
        }
        if (target == 0) {
            m_target.m_jellyfish = 0;
            m_target.m_jellyfish = manager->PickSwimmingJellyfish();
            mover->SetFlags(0);
            return;
        }
        Vector3 velocity = ToVector3(target->m_frame->modelling.at);
        Vector3 aim = ToVector3(target->m_frame->modelling.pos);
        if (target->m_move->GetType() == 4) {
            velocity *= static_cast<IMoveSpline*>(target->m_move)->GetSpeed();
        }
        float time = m_settings.m_swipeTime;
        if (m_anims[ANIM_SWING_NET].m_anim != 0) {
            time = 0.5f * GetAnimDuration(m_anims[ANIM_SWING_NET]) / m_settings.m_swipeSpeed;
        }
        float totalTime = m_settings.m_diveTime + time;
        float height = position.y - aim.y;
        if (height < 1e-6f) {
            height = 1e-6f;
        }
        totalTime += sqrtf(height / (0.5f * fabsf(mover->GetGravityVector()->y)));
        velocity *= totalTime;
        velocity *= GetCurveValue(1, false, m_difficulty);
        aim += velocity;
        aim.y = position.y;
        aim.z = position.z;
        if (aim.x < m_settings.m_leftLimit.x || aim.x > m_settings.m_rightLimit.x) {
            m_target.m_jellyfish = 0;
        }
        float distance = VectorLength(aim - position);
        if (distance < GetCurveValue(2, false, m_difficulty)) {
            if (m_jump.m_isAtEdge) {
                StartJump();
            } else {
                aim.z = m_settings.m_frontLimit.z;
                mover->SetTarget(&aim);
                mover->SetFlags(MOVE_STATE_TO_TARGET);
            }
        } else {
            mover->SetTarget(&aim);
            mover->SetFlags(MOVE_STATE_TO_TARGET);
            SteerAroundWalls(mover, false, -1.0f);
        }
    }
}

// 0x8024DC2C
void IThink_YoinkPlayer::CallScript(const char* a_name) {
    IScript* script = GetPlayerObject()->m_script;
    if (script != 0 &&
        gmCallScript::BeginObject(a_name, &script->m_table, script->GetUserObject(), true)) {
        gmCallScript::Thread()->m_user = (int)GetPlayerObject();
        gmCallScript::End();
    }
}

// NULL if the object the script function was called on isn't a Yoink player
static inline IThink_YoinkPlayer* GetThisPlayer(gmThread* a_thread) {
    GameObject* object = GetThisObject(a_thread);
    if (object != 0 && object->GetType() == GOT_YOINK_PLAYER_OBJECT) {
        return static_cast<IThink_YoinkPlayer*>(object->m_think);
    }
    return 0;
}

// 0x8024DE5C
// YoinkPlayer_SetScriptedState(scripted)
int gmfYoinkPlayer_SetScriptedState(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(scripted, 0);
    IThink_YoinkPlayer* player = GetThisPlayer(a_thread);
    if (player == 0) {
        return GM_EXCEPTION;
    }
    if (scripted) {
        player->SetScriptedState(IThink_YoinkPlayer::STATE_SCRIPTED);
    } else {
        player->SetScriptedState(IThink_YoinkPlayer::STATE_PLAYING);
    }
    return GM_OK;
}

static gmFunctionEntry s_yoinkPlayerLib[] = {
    { "YoinkPlayer_SetScriptedState", gmfYoinkPlayer_SetScriptedState },
};

// 0x8024E070
void BindYoinkPlayerLib(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_yoinkPlayerLib, ARRAY_SIZE(s_yoinkPlayerLib));
}
