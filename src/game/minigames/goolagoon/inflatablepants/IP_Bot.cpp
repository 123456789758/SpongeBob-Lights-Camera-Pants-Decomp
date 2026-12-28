// Inflatable Pants: The bot's steering (IP_Bot.h). It aims past the next post's nets, getting it
// wrong now and then by its skill, and works the controls to get there without hitting the ground or
// anything in the way.
// The file name is made up (the original's isn't known). The names are made up; unknown things keep
// their address names.
#include "game/minigames/goolagoon/inflatablepants/IP_Bot.h"
#include "game/players/IThinkPlayer.h"
#include "game/util/MotionUtil.h"
#include "game/minigames/goolagoon/inflatablepants/IPManager.h"
#include "game/minigames/goolagoon/inflatablepants/IPPlayer.h"
#include "game/minigames/goolagoon/inflatablepants/IThink_IP_Manager.h"
#include "game/minigames/goolagoon/inflatablepants/IThink_IP_Player.h"
#include "game/minigames/bonus/tetheredandweathered/TWGroundPlayer.h"
#include "engine/physics/CollisionObject.h"
#include "engine/physics/CollisionWorld.h"
#include "engine/objects/parts/ICollide.h"
#include "engine/objects/parts/IMoveBiPed.h"
#include "engine/objects/parts/IRenderPart.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/world/World.h"
#include "engine/scripts/ScriptValues.h"
#include <math.h>
#include <stdlib.h>

// 0x80007C74 (the out-of-line copy)
inline Vector3::Vector3() {
}

// Makes the vector a unit vector (zero if it has no length)
static inline void NormalizeVector(Vector3* a_vector) {
    float length = sqrtf(a_vector->LengthSquared());
    if (length == 0.0f) {
        a_vector->x = a_vector->y = a_vector->z = 0.0f;
    } else {
        *a_vector *= 1.0f / length;
    }
}

// Adds a_dt to the time: true, starting again, once it's over a_wait
static inline bool Elapsed(float& a_time, float a_dt, float a_wait) {
    bool elapsed = false;
    a_time += a_dt;
    if (a_time > a_wait) {
        a_time = 0.0f;
        elapsed = true;
    }
    return elapsed;
}

// 0x801B9DD4
IP_Bot::IP_Bot() : m_hasTarget(false) {
    m_blockedTime = 100.0f;
    m_passedTime = 100.0f;
    m_backOffTime = 0.0f;
    m_state = 0;
    m_stateTime = 0.0f;
    unk4C = 0.0f;
    m_runCheckTime = 0.0f;
    m_groundCheckTime = 0.0f;
    m_isNearGround = false;
    m_groundCheckY = 3.4028235e38f;
    m_sawObstacle = false;
    m_obstacleTime = 100.0f;
    m_liftAccel = 0.0f;
    ReleaseControls();
    m_stickX = 0.0f;
    m_stickY = 0.0f;
    fn_801BA358();
    m_player.m_value = 0;
    unk50.m_value = 0;
    m_retargetTime = 0.0f;
    m_stopsMover = false;
    m_targetOffset = Vector3(0.0f, 0.0f, 0.0f);
    m_edgeCheckTime = 0.0f;
    m_slipTime = 0.0f;
    m_slip = IP_SLIP_NONE;
    m_watchesLeftEdge = true;
}

// 0x801B9EC4
void IP_Bot::SetPlayer(const GameObjectHandle* a_player) {
    m_player = *a_player;
}

// 0x801B9ED0
void IP_Bot::Start() {
    SetState(1);
}

// 0x801B9EF4
inline void IP_Bot::SetState(int a_state) {
    if (m_state != a_state) {
        switch (m_state) {
        case 2:
            unk50.m_value = 0;
            break;
        }
        m_state = a_state;
        m_stateTime = 0.0f;
    }
}

// 0x801B9F24
inline void IP_Bot::ReleaseControls() {
    m_wantsPump = false;
    m_wantsRelease = false;
    m_wantedStickX = 0.0f;
    m_wantedStickY = 0.0f;
}

// 0x801B9F40
void IP_Bot::Update(float a_dt) {
    if (RandomFlipToFalse(GetSkill(), 0.2f)) {
        ReleaseControls();
    }
    m_stopsMover = true;
    m_runDirection = Vector3(0.0f, 0.0f, 0.0f);
    m_stateTime += a_dt;
    m_edgeCheckTime += a_dt;
    m_slipTime += a_dt;
    m_groundCheckTime += a_dt;
    m_obstacleTime += a_dt;
    MoveTowards(&m_liftAccel, GetPlayerThink()->m_liftAccel, 1.0f);
    m_blockedTime += a_dt;
    m_passedTime += a_dt;
    fn_801BA370(a_dt);

    if (GetPlayerThink()->IsFlying()) {
        if (m_state == 1) {
            if (Elapsed(m_retargetTime, a_dt, Lerp(2.0f, 0.2f, GetSkill()))) {
                if (!HasTarget()) {
                    if (RandomFlipToFalse(Greater(0.5f, GetSkill()), 0.0f)) {
                        PickTarget();
                    }
                } else {
                    PickTarget();
                }
            }
        }
        fn_801BC1CC();
        SetControls(a_dt);
    } else if (IsClearOfPosts(1.2f)) {
        WantPump(2, 3);
    } else {
        m_stopsMover = false;
        m_runCheckTime += a_dt;
        IPPlayer* player = GetPlayer();
        if (player->m_move != 0 && (m_runCheckTime > 1.0f || player->m_move->GetFlags() == 0)) {
            m_runCheckTime = 0.0f;
            if (GetPlayerThink()->GetRoomRight() >= 1.5f) {
                m_runDirection = Vector3(1.0f, 0.0f, 0.0f);
            } else {
                m_runDirection = Vector3(-1.0f, 0.0f, 0.0f);
            }
        }
    }

    if (GetPlayerThink()->m_bumpTime > 0.0f && MakesMistake()) {
        m_wantedStickX = m_wantedStickY = 0.0f;
        m_wantsPump = m_wantsRelease = false;
    }
    if (m_backOffTime > 0.0f) {
        m_wantedStickX = -1.0f;
        m_backOffTime -= a_dt;
    }
    float step = 10.0f * a_dt;
    MoveTowards(&m_stickX, m_wantedStickX, step);
    MoveTowards(&m_stickY, m_wantedStickY, step);
    if (m_stopsMover) {
        m_runCheckTime = 0.0f;
    }
}

// 0x801BA270
bool IP_Bot::IsClearOfPosts(float a_range) {
    Vector3 pos = GetPosition();
    float left = pos.x - a_range;
    float right = pos.x + a_range;
    IThink_IP_Manager* manager = GetManager();
    for (unsigned int i = 0; i < manager->m_posts.m_size; i++) {
        float postX = manager->m_posts.m_data[i].m_pos.x;
        if (postX >= left && postX <= right) {
            return false;
        }
        if (postX > right) {
            return true;
        }
    }
    return true;
}

// (its only call is inlined, so it isn't in the game on its own)
bool IP_Bot::IsInRightHalf() {
    return GetPlayerThink()->GetScreenPosX() >= 0.5f;
}

// 0x801BA334
void IP_Bot::OnPumped() {
    if (unk8C != 0 && unk98 > 0) {
        unk98--;
    }
}

// 0x801BA358
void IP_Bot::fn_801BA358() {
    unk8C = 0;
    unk90 = 0.0f;
    unk98 = 0;
}

// 0x801BA370
void IP_Bot::fn_801BA370(float a_dt) {
    if (unk8C != 0) {
        unk90 += a_dt;
        if (unk90 >= 0.7f) {
            unk8C = 0;
            unk90 = 0.0f;
            unk98 = 0;
        }
    }
}

// 0x801BA3B4
inline void IP_Bot::WantPump(int, int) {
    float amount;
    float overInflatedTime;
    float pumpAmount;
    overInflatedTime = GetPlayerThink()->m_overInflatedTime;
    if (overInflatedTime > GetScriptFloat(GetPlayer(), "m_pantBlowoutTime", 0.0f) - 1.0f) {
        pumpAmount = GetPlayerThink()->m_params.m_pumpAmount;
        amount = GetPlayerThink()->m_air.GetAmount();
        if (amount + pumpAmount >= GetPlayerThink()->m_air.GetOverInflatedAmount() && GetsItRight()) {
            return;
        }
    }
    m_wantsPump = true;
}

static inline World* WorldOf(const GameObject* a_object) {
    return a_object->m_world;
}

// 0x801BA480
void IP_Bot::AvoidObstacles(float a_dt) {
    IPPlayer* player = GetPlayer();
    World* world = WorldOf(player);
    Vector3 pos = GetPosition();
    float radius = 0.5f + player->GetRadius();
    Vector3 ahead = PredictPosition(0.35f);
    IThink_IP_Manager* manager = GetManager();
    if (m_sawObstacle) {
        m_sawObstacle = false;
        radius += 1.0f;
    }
    for (unsigned int i = 0; i < manager->m_obstacles.m_size; i++) {
        GameObject* object = GetObject(manager->m_obstacles.m_data[i]);
        if (object != 0 && object->m_collide != 0 && object->m_collide->m_object != 0 &&
            static_cast<unsigned int>(object->m_render->m_drawnFrame) == world->m_drawFrame) {
            CollisionHit hit;
            if (object->m_collide->m_object->CastSphere(&pos, &ahead, &hit, radius) ||
                object->m_collide->m_object->TestSphere(&pos.x, 0, radius)) {
                m_sawObstacle = true;
                m_obstacleTime = 0.0f;
                float obstacleX = object->m_collide->m_object->m_center.x;
                if (pos.y > object->m_collide->m_object->m_center.y || m_isNearGround) {
                    m_wantedStickY = 1.0f;
                    WantPump(2, 3);
                } else if (!m_isNearGround) {
                    m_wantedStickY = -1.0f;
                    m_wantsRelease = true;
                }
                if (m_blockedTime > 1.2f && m_passedTime > 1.0f) {
                    if (pos.x < obstacleX) {
                        if (IsInRightHalf()) {
                            m_wantsRelease = false;
                            // Set even if only TestSphere found it: a box's sweep writes it on a miss
                            // too, and a sphere's (the beach ball) doesn't miss what it touches
                            if (hit.m_fraction <= 0.5f) {
                                BackOff();
                            } else {
                                m_wantedStickX = -1.0f;
                            }
                        } else {
                            m_wantedStickX = 0.0f;
                        }
                    } else {
                        if (!m_isNearGround && m_wantedStickY < 0.0f) {
                            m_wantsRelease = true;
                        }
                        m_wantedStickX = 1.0f;
                    }
                }
            }
        }
    }
}

// 0x801BA7E8
void IP_Bot::SetControls(float a_dt) {
    if (HasTarget()) {
        SteerToTarget();
    } else if (GetsItRight()) {
        WantPump(2, 3);
        m_wantsRelease = true;
    }

    if (m_edgeCheckTime > 0.5f) {
        m_edgeCheckTime = 0.0f;
        m_watchesLeftEdge = RandomFlipToFalse(GetSkill(), 0.1f);
    }
    if (m_watchesLeftEdge) {
        float across = GetPlayerThink()->GetScreenPosX();
        if (across < RandRange(0.1f, 0.3f)) {
            if (across < 0.1f) {
                m_wantedStickX = 1.0f;
            } else {
                m_wantedStickX = Greater(m_wantedStickX, 0.5f);
            }
        }
    }
    if (!HasTarget() && GetPlayerThink()->m_air.GetFill() < 0.2f) {
        WantPump(2, 3);
    }

    Vector3 ahead = PredictPosition(0.5f);
    Vector3 pos = GetPosition();
    Vector3 low = ahead.y < pos.y ? ahead : pos;
    float height = 3.4028235e38f;
    if (m_blockedTime < 0.4f) {
        m_isNearGround = false;
    } else if (m_groundCheckTime >= 0.1f || low.y < m_groundCheckY - 0.1f) {
        m_groundCheckTime = 0.0f;
        m_groundCheckY = low.y;
        float groundHeight = GetManager()->GetGroundHeight(low.x, low.z);
        if (low.y - 1.3f < groundHeight) {
            height = low.y - groundHeight;
            m_isNearGround = true;
            SetStick(0.0f, 1.0f);
        } else {
            m_isNearGround = false;
        }
    }
    if (m_isNearGround) {
        m_wantedStickY = 1.0f;
        if (height < 1.0f) {
            WantPump(2, 3);
        }
        m_wantsRelease = false;
    }
    if (GetsItRight()) {
        AvoidObstacles(a_dt);
    }

    if (!m_wantsRelease && m_hasTarget && GetPlayerThink()->m_isAutoReleasing && m_wantedStickY > 0.0f &&
        GetsItRight()) {
        Vector3 position = GetPosition();
        Vector3 goal = m_target.m_pos;
        if (!(goal.y < position.y - 0.5f) || !(goal.x > position.x + 0.5f)) {
            WantPump(2, 3);
            m_wantedStickY = -1.0f;
        }
    }

    if (m_slipTime > 2.0f) {
        if (m_slip != IP_SLIP_NONE) {
            if (m_slipTime > 2.0f + Lerp(2.0f, 0.5f, GetSkill())) {
                m_slip = IP_SLIP_NONE;
                m_slipTime = 0.0f;
            } else if (m_slip == IP_SLIP_RELEASE) {
                m_wantsRelease = true;
            } else if (m_slip == IP_SLIP_PUMP) {
                WantPump(2, 3);
            }
        } else if (RandomFlipToTrue(GetSkill(), 0.3f)) {
            if (rand() % 2 == 0) {
                m_slip = IP_SLIP_RELEASE;
            } else {
                m_slip = IP_SLIP_PUMP;
            }
        }
    }
}

// 0x801BAEB0
inline void IP_Bot::SetStick(float a_x, float a_y) {
    m_stickX = a_x;
    m_stickY = a_y;
}

// 0x801BAEBC
void IP_Bot::SteerToTarget() {
    if (!m_hasTarget) {
        return;
    }
    if (RandomFlipToTrue(GetSkill(), 0.2f)) {
        return;
    }
    IThink_IP_Player* think = GetPlayerThink();
    Vector3 target = m_target.m_pos;
    Vector3 position = GetPosition();
    if (m_state == 1 && (m_targetOffset.x * (target.x - position.x) < 0.0f || fabsf(target.x - position.x) < 0.2f)) {
        m_passedTime = 0.0f;
        DropTarget();
        return;
    }
    SteerHeight(&position, &Vector3(target));
    SteerAcross(&position, &target);
    if (IsTargetMistake()) {
        if (m_state == 1 && m_wantedStickX == 0.0f && m_wantedStickY == 0.0f) {
            DropTarget();
            return;
        }
        m_wantedStickX *= RandRange(0.0f, 1.0f);
        m_wantedStickY *= RandRange(0.0f, 1.0f);
    }
    if (think->GetRoomRight() < 1.5f && target.x > position.x) {
        m_wantsRelease = false;
    }
    if (GetPlayerThink()->m_air.GetFill() < 0.1f && m_wantedStickY > 0.0f && GetsItRight()) {
        WantPump(2, 3);
        if (GetPlayerThink()->m_velocity.y < 1.0f) {
            m_wantedStickY = 1.0f;
        }
    }
}

// 0x801BB1CC
void IP_Bot::SteerHeight(const Vector3* a_position, Vector3* a_target) {
    a_target->y += 0.6f;
    IThink_IP_Player* think = GetPlayerThink();
    float climb = think->m_params.m_moveTuning[IP_TUNE_STICK_ACCEL_Y];
    float rise = m_liftAccel;
    float dy = a_target->y - a_position->y;
    float want = 5.0f * (dy * dy);
    if (dy < 0.0f) {
        want = -fabsf(want);
    }
    rise += 2.0f * think->m_velocity.y / 0.5f;
    float diff = want - rise;

    if (RandomFlipToFalse(GetSkill(), 0.5f)) {
        if (diff > 1.5f * climb) {
            WantPump(2, 3);
        } else if (diff < 1.8f * -climb) {
            Vector3 toTarget(a_target->x - a_position->x, a_target->y - a_position->y, 0.0f);
            NormalizeVector(&toTarget);
            Vector3 velocity = think->m_velocity;
            NormalizeVector(&velocity);
            if (Dot(velocity, toTarget) < 0.8f) {
                m_wantedStickX = -0.01f;
            }
            m_wantsRelease = true;
        }
        m_wantedStickY = Clamp(diff / climb, -1.0f, 1.0f);
    }

    Vector3 toTarget(a_target->x - a_position->x, a_target->y - a_position->y, 0.0f);
    NormalizeVector(&toTarget);
    Vector3 slightlyDown;
    if (think->m_air.GetFill() < 0.6f) {
        slightlyDown.x = 1.0f;
        slightlyDown.y = -0.3f;
        slightlyDown.z = 0.0f;
    } else {
        slightlyDown.x = 1.0f;
        slightlyDown.y = -0.1f;
        slightlyDown.z = 0.0f;
    }
    NormalizeVector(&slightlyDown);
    if (!m_isNearGround && !IsTargetMistake() && toTarget.y < 0.0f && Dot(toTarget, slightlyDown) >= 0.9f) {
        if (think->m_air.GetFill() > 0.3f) {
            m_wantedStickX = 1.0f;
            m_wantsRelease = true;
        } else if (fabsf(a_position->x - a_target->x) > 2.5f && a_target->y > a_position->y) {
            //! @bug: never reached: toTarget.y < 0 above means the target is lower, not higher
            if (!m_wantsPump) {
                m_wantedStickY = -1.0f;
            }
            WantPump(2, 3);
        }
    }
}

// 0x801BB9E8
void IP_Bot::SteerAcross(const Vector3* a_position, const Vector3* a_target) {
    IThink_IP_Player* think = GetPlayerThink();
    float dy = fabsf(a_position->y - a_target->y);
    Vector3 ahead = PredictPosition(0.3f);
    float margin = 0.25f;
    if (dy > 0.6f) {
        margin = 1.0f;
    }
    if (m_wantedStickX == 0.0f && RandomFlipToFalse(GetSkill(), 0.2f)) {
        if (a_target->x - margin > ahead.x || a_target->x > a_position->x) {
            if (dy < 0.8f) {
                m_wantedStickX = 1.0f;
            }
        } else {
            float past = 2.0f * margin + a_target->x;
            if (past < ahead.x && past < a_position->x) {
                m_wantedStickX = -1.0f;
            }
        }
    }
    if (m_wantsRelease && think->m_air.GetFill() > 0.2f && m_wantedStickX <= 0.0f) {
        ZoneCollisionWorld* collision = GetPlayer()->m_world->m_collisionWorld;
        float radius = 0.75f * GetPlayer()->GetRadius();
        CollisionHit hit;
        if (collision->CastSphere(radius, a_position, &ahead, &hit, GROUP_UNK200,
                                  reinterpret_cast<unsigned int>(GetPlayer()->m_zones[0]))) {
            m_wantedStickX = -0.05f;
        }
    }
    if (m_state == 1 && dy > 0.5f && a_target->x < 2.8f + a_position->x) {
        ZoneCollisionWorld* collision = GetPlayer()->m_world->m_collisionWorld;
        Vector3 end = ahead + Vector3(0.2f, 0.0f, 0.0f);
        float radius = 0.75f * GetPlayer()->GetRadius();
        CollisionHit hit;
        if (collision->CastSphere(radius, a_position, &end, &hit, GROUP_UNK200,
                                  reinterpret_cast<unsigned int>(GetPlayer()->m_zones[0]))) {
            BackOff();
            m_blockedTime = 0.0f;
        }
    }
}

// 0x801BBC78
void IP_Bot::BackOff() {
    m_backOffTime = 0.15f;
    SetStick(-1.0f, m_wantedStickY);
}

// 0x801BBC94
bool IP_Bot::IsTargetMistake() {
    return m_hasTarget ? m_target.m_isMistake : false;
}

// 0x801BBCB0
inline Vector3 IP_Bot::PredictPosition(float a_time) {
    Vector3 velocity = GetPlayerThink()->m_velocity;
    float accel = GetPlayerThink()->m_liftAccel;
    velocity.y += 0.5f * (accel * a_time);
    return GetPlayer()->GetCenter() + velocity * a_time;
}

// 0x801BBD98
void IP_Bot::PickTarget() {
    int index = -1;
    IP_NetPost* post = FindNextPost(&index);
    if (post != 0 && index == 0 && GetPlayerThink()->GetRoomRightOf(post->m_pos) < -1.0f) {
        post = 0;
    }
    if (post != 0) {
        Vector3 ahead = PredictPosition(0.3f);
        const Vector3 pos = GetPosition();
        Vector3 from = ahead;
        if (GetsItRight() && fabsf(post->m_pos.x - pos.x) < 1.0f) {
            from = pos;
            if (m_hasTarget && fabsf(m_target.m_pos.y - pos.y) < 2.0f && m_target.m_post == post) {
                return;
            }
        }

        IP_BotTarget target = PickGap(from, post);
        if (MakesMistake()) {
            // Slipping up: aim only part of the way to it from the post before
            float room = GetPlayerThink()->GetRoomRightOf(target.m_pos);
            if (((RandomFlipToTrue(GetSkill(), 0.1f) && room < GetPlayerThink()->m_params.m_rightLimit) ||
                 room <= 0.0f) && index > 0) {
                index--;
                IThink_IP_Manager* manager = GetManager();
                if (index < static_cast<int>(manager->m_posts.m_size)) {
                    Vector3 nextPos = target.m_pos;
                    target = PickGap(pos, &manager->m_posts.m_data[index]);
                    Vector3 delta = nextPos - target.m_pos;
                    float amount = RandRange(0.5f, 1.0f);
                    target.m_isMistake = true;
                    target.m_pos = target.m_pos + delta * amount;
                }
            }
        }
        float miss = 1.0f - GetSkill();
        target.m_pos.x += RandRange(-1.5f * miss, 1.5f * miss);
        target.m_pos.y += RandRange(-0.8f * miss, 0.8f * miss);
        if (target.m_isSet != 0) {
            SetTarget(&target);
        }
    } else {
        DropTarget();
    }
}

// 0x801BC1CC
void IP_Bot::fn_801BC1CC() {
}

// 0x801BC1D0
bool IP_Bot::HasTarget() {
    return m_hasTarget;
}

// 0x801BC1D8
void IP_Bot::DropTarget() {
    if (m_hasTarget) {
        m_hasTarget = false;
        m_retargetTime = 2.0f;
    }
}

// 0x801BC1F8
void IP_Bot::SetTarget(const IP_BotTarget* a_target) {
    Vector3 position = GetPosition();
    // The const is cast away so that m_pos is read again for the copy below
    Vector3& targetPos = const_cast<Vector3&>(a_target->m_pos);
    m_targetOffset = Vector3(targetPos.x - position.x, targetPos.y - position.y, targetPos.z - position.z);
    m_target = *a_target;
    m_hasTarget = true;
}

// 0x801BC2A0
Vector3 IP_Bot::GetPosition() {
    return GetPlayer()->GetCenter();
}

// 0x801BC2DC
void IP_Bot::OnPlayerBumped(IThink_IP_Player* a_other) {
    if (unk50 == a_other->GetPlayerObject()->m_handle) {
        SetState(1);
    }
}

// 0x801BC324
IP_BotTarget IP_Bot::PickGap(const Vector3& a_from, IP_NetPost* a_post) {
    IP_BotTarget target;
    target.m_post = a_post;
    if (a_post->m_nets.m_size == 0) {
        return target;
    }
    Vector3 postPos = GetObject(a_post->m_post)->m_frame->modelling.pos;
    bool noOver = false;
    bool noUnder = false;
    if (GetPlayerThink()->GetRoomAbove(postPos) < 1.3f && GetsItRight()) {
        noOver = true;
    }
    Vector3 under = IP_GetGapPoint(&a_post->m_nets.m_data[a_post->m_nets.m_size - 1], -a_post->m_gap);
    float groundY = postPos.y - a_post->m_height;
    if (under.y > 2.5f + groundY) {
        under.y -= 0.8f;
    }
    if (under.y < 1.6f + groundY && GetsItRight()) {
        noUnder = true;
    }
    if (m_obstacleTime < 2.0f && (a_post->m_nets.m_size > 1 || !noOver)) {
        noUnder = true;
    }

    bool isOverTop = false;
    if (MakesMistake()) {
        // Any of them (the last one: under the lowest net)
        unsigned int choice = rand() % (a_post->GetNetCount() + 1);
        if (noOver && choice == 0) {
            choice++;
        }
        if (noUnder && choice >= a_post->m_nets.m_size) {
            choice--;
        }
        if (choice < a_post->m_nets.m_size) {
            isOverTop = choice == 0;
            target.m_isSet = 1;
            target.m_pos = IP_GetGapPoint(&a_post->m_nets.m_data[choice], a_post->m_gap);
        } else {
            target.Set(under);
        }
    } else {
        // The one nearest its height
        unsigned int count = a_post->GetNetCount();
        for (unsigned int i = 0; i < count; i++) {
            if (noOver && i == 0) {
                continue;
            }
            Vector3 point = IP_GetGapPoint(&a_post->m_nets.m_data[i], a_post->m_gap);
            if (target.m_isSet == 0 || fabsf(a_from.y - point.y) <= fabsf(a_from.y - target.m_pos.y)) {
                isOverTop = i == 0;
                target.Set(point);
            }
        }
        if (!noUnder && (target.m_isSet == 0 || fabsf(a_from.y - under.y) <= fabsf(a_from.y - target.m_pos.y))) {
            isOverTop = false;
            target.Set(under);
        }
    }

    if (isOverTop) {
        // Over the top net: raise the target (more the higher it is up the screen)
        float radius = GetPlayer()->GetRadius();
        float lift = 0.6f;
        float margin = 0.2f + radius;
        const Vector3& point = postPos + Vector3(0.0f, lift, 0.0f);
        float room = GetPlayerThink()->GetRoomAbove(point);
        if (room < margin) {
            lift = margin - room;
        }
        if (lift > 0.0f) {
            target.m_pos.y += lift;
        }
    }
    return target;
}

// 0x801BC760
Vector3 IP_GetGapPoint(const IP_Net* a_net, float a_gap) {
    float pointX = a_net->m_pos.x;
    float pointY = a_net->m_pos.y;
    float pointZ = a_net->m_pos.z;
    if (a_gap > 0.0f) {
        pointY += a_net->m_top;
    } else {
        pointY += a_net->m_bottom;
    }
    pointY += 0.5f * a_gap;
    return Vector3(pointX, pointY, pointZ);
}

// 0x801BC7A4
IP_NetPost* IP_Bot::FindNextPost(int* a_index) {
    if (GetManager() == 0) {
        return 0;
    }
    IThink_IP_Manager* manager = GetManager();
    float playerX = GetPlayer()->GetCenter().x;
    int found = -1;
    for (unsigned int i = GetManager()->GetFirstPost(); i < manager->m_posts.m_size; i++) {
        if (manager->m_posts.m_data[i].m_pos.x > playerX) {
            found = i;
            break;
        }
    }
    if (found < 0) {
        return 0;
    }
    if (a_index != 0) {
        *a_index = found;
    }
    return &manager->m_posts.m_data[found];
}

// 0x801BC8A0
bool IP_Bot::MakesMistake() {
    return RandomFlipToTrue(GetSkill(), 0.0f);
}

// 0x801BC8C8
bool IP_Bot::GetsItRight() {
    return RandomFlipToFalse(GetSkill(), 0.0f);
}

// 0x801BC8F0
float IP_Bot::GetSkill() {
    float skill = GetPlayerThink()->GetSkill();
    if (skill >= 0.95f) {
        skill = 1.0f;
    }
    return Clamp(skill, 0.0f, 1.0f);
}

// 0x801BC950
IThink_IP_Manager* IP_Bot::GetManager() {
    return static_cast<IPManager*>(GetPlayerThink()->GetManagerObject())->GetThink();
}

// 0x801BC978
inline IPPlayer* IP_Bot::GetPlayer() const {
    GameObjectHandle handle = m_player;
    GameObject* object = GetObject(handle);
    return object != 0 ? static_cast<IPPlayer*>(object) : 0;
}

// 0x801BC9CC
IThink_IP_Player* IP_Bot::GetPlayerThink() const {
    return GetPlayer() != 0 ? static_cast<IThink_IP_Player*>(GetPlayer()->m_think) : 0;
}
