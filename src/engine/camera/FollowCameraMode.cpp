// The file name is made up (the original's isn't known).
// The camera's follow mode: the camera stays behind and above the object it tracks at a distance
// that depends on its height, turns with the right stick, swings behind the object on a button (or
// says it can't), and is kept out of walls by sweeping a sphere through the collision world, sliding
// round what it hits. When it blends in from another mode it can swing round the object instead of
// cutting across. The property names are real (strings); the other names are made up.
#include "engine/camera/FollowCameraMode.h"
#include "engine/input/Gamepad.h"
#include "engine/objects/parts/ICollide.h"
#include "engine/sound/SoundManager.h"
#include "game/rendering/Viewport.h"
#include "engine/memory/EngineHeap.h"
#include "engine/system/GameLoop.h"
#include "engine/math/VectorSet.h"
#include "engine/world/ObjectWorld.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

inline Vector3::Vector3() {}

// The world (for its sounds)
extern World* g_world;

// Makes a look-at matrix: from a_position at a_target, with a_up as up
extern "C" void AimMatrix(RwMatrixTag* a_matrix, const Vector3* a_position, const Vector3* a_target,
                          const RwV3d* a_up);
// The scale of a matrix's axes
void MatrixGetScale(const RwMatrixTag* a_matrix, Vector3* a_scale);
extern "C" RwMatrixTag* RwMatrixOptimize(RwMatrixTag* a_matrix, const void* a_tolerance);

// A matrix's position
inline Vector3* GetMatrixPosition(RwMatrixTag* a_matrix) {
    return reinterpret_cast<Vector3*>(&a_matrix->pos);
}

// 0x8004FBA0
CameraMode* CreateFollowCameraMode(Camera* a_camera, PartData* a_data) {
    FollowCameraMode* mode = new (MemAlloc(sizeof(FollowCameraMode), 0)) FollowCameraMode;
    mode->SetOwner(a_camera);
    return mode;
}

// How far behind the object (in its heights) the camera stays for a height (in its heights) above it
static float GetFollowDistance(float a_height);

// 0x8004FC24
void FollowCameraMode::Update(float a_dt) {
    CameraMode::Update(a_dt);
    Camera* camera = static_cast<Camera*>(IComponent::m_owner);
    Gamepad* pad = g_input->GetPad(0, INPUT_GAME);
    GameObject* player = GetTrackedObject(camera, 0);
    if (player != 0) {
        Vector3 up(0.0f, 1.0f, 0.0f);
        Vector3 target;
        ZoneCollisionWorld* world = GetCollisionWorld(GetCamera());
        const RwMatrixTag* matrix = &player->GetMatrix();
        Vector3 pos;
        MatrixGetPos(matrix, &pos);
        Vector3 scale;
        MatrixGetScale(matrix, &scale);
        Vector3 camPos;
        MatrixGetPos(&camera->m_frame->modelling, &camPos);
        CollisionHit hit;
        float reach;
        float angle;
        float sine;
        float most;
        float dist;
        float wanted;
        float ratio;

        // Swinging behind the object
        if (!m_snapTarget && (m_swinging || m_blend >= 1.0f) && pad != 0 && (pad->m_buttons & (1 << GAMEPAD_L))) {
            Vector3 top;
            top = pos;
            top.y += scale.y;
            Vector3 back;
            MatrixGetAt(matrix, &back);
            reach = scale.y * -GetFollowDistance(1.75f);
            back.x *= reach;
            back.y *= reach;
            back.z *= reach;
            VectorAccumulate(&back, pos);
            back.y = 1.75f * scale.y + back.y;
            if (!world->CastSphere(0.2f * scale.y + 0.01f, &top, &back, &hit, GROUP_LEVEL_ONLY,
                                   (unsigned int)player->m_zones[0]) ||
                hit.m_fraction > 0.3f) {
                m_snapTarget = true;
                m_restart = true;
                if (m_blend < 1.0f) {
                    float ease = -0.5f * cosf(3.1415927f * m_blend) + 0.5f;
                    m_blendFromPosition = *GetMatrixPosition(&camera->m_frame->modelling);
                    VectorLerp(&m_blendFromTarget, m_blendFromTarget, m_target, ease);
                    m_blendFromFov = ease * (m_fov - m_blendFromFov) + m_blendFromFov;
                } else {
                    m_blendFromFov = m_fov;
                    m_blendFromPosition = m_position;
                    m_blendFromTarget = m_target;
                }
                m_blend = 0.2f;
                m_blendRate = 2.0f;
                m_swingDirection = 0;
                m_swinging = true;
            } else {
                bool pressed = false;
                if ((pad->m_buttons & (1 << GAMEPAD_L)) && !(pad->m_prevButtons & (1 << GAMEPAD_L))) {
                    pressed = true;
                }
                if (pressed && g_world != 0) {
                    g_world->m_sounds->PlaySound(String("CameraBad"), false, 0.0f);
                }
            }
        }
        // Start again from behind it if it's got too far away
        if (!m_snapTarget) {
            float dx = m_followed.x - pos.x;
            float dz = m_followed.z - pos.z;
            target.x = dx;
            target.y = 0.0f;
            target.z = dz;
            m_snapTarget = target.LengthSquared() > 100.0f;
        }

        Vector3 eye;
        bool moving = false;
        if (m_snapTarget) {
            // Start again behind it
            m_snapTarget = false;
            m_swinging = false;
            if (!m_restart) {
                m_turnSpeed = 0.0f;
                m_riseSpeed = 0.0f;
                m_wallPushX = 0;
                m_wallPushY = 0;
                m_distanceScale = 1.0f;
                m_wantedScale = 1.0f;
                m_airTime = 0.0f;
            }
            m_clearTime = 0.0f;
            m_followed = pos;
            m_target = pos;
            m_target.y += scale.y;
            float dx = pos.x - camPos.x;
            float dz = pos.z - camPos.z;
            m_position.x = dx;
            m_position.y = 0.0f;
            m_position.z = dz;
            float len = VectorLength(m_position);
            if (!m_restart && len > 0.01f) {
                VectorDivide(&m_position, len);
            } else {
                MatrixGetAt(matrix, &m_position);
            }
            reach = scale.y * -GetFollowDistance(1.75f);
            m_position.x *= reach;
            m_position.y *= reach;
            m_position.z *= reach;
            VectorAccumulate(&m_position, pos);
            m_position.y = 1.75f * scale.y + m_position.y;
            if (world->CastSphere(0.2f * scale.y + 0.01f, &m_target, &m_position, &hit, GROUP_LEVEL_ONLY,
                                  (unsigned int)player->m_zones[0])) {
                VectorLerp(&m_position, m_target, m_position, hit.m_fraction);
            }
            eye = m_position;
            m_lastEye = m_position;
            m_restart = false;
            if (player->m_zoneCount != 0) {
                Zone* room =
                    camera->m_world->m_collisionWorld->FindZoneAfterMove(player->m_zones[0], m_target, m_position);
                if (room != 0 && (camera->m_zoneCount == 0 || room != camera->m_zones[0])) {
                    camera->SetZones(&room, 1);
                }
                camPos = m_position;
            }
        } else {
            eye.y = m_lastEye.y - m_followed.y;
            if (player->m_collide != 0 && player->m_collide->m_object->m_ground != 0) {
                m_airTime = 0.0f;
                m_followed.y = 0.1f * (pos.y - m_followed.y) + m_followed.y;
            } else {
                // Off the ground: only follow it up once it's been up a while (or gone too far)
                m_airTime += a_dt;
                if (m_airTime >= 2.0f || pos.y < m_followed.y || pos.y > 4.0f * scale.y + m_followed.y) {
                    m_airTime = 2.0f;
                    m_followed.y = 0.1f * (pos.y - m_followed.y) + m_followed.y;
                }
            }
            moving = fabsf(m_followed.x - pos.x) > 0.01f || fabsf(m_followed.z - pos.z) > 0.01f;
            m_followed.x += 0.4f * (pos.x - m_followed.x);
            m_followed.z += 0.4f * (pos.z - m_followed.z);
            eye.x = m_lastEye.x;
            eye.z = m_lastEye.z;
            eye.y += m_followed.y;
        }

        // Where it looks, and where the camera's to go (round the object)
        Vector3 look(m_followed);
        look.y += scale.y;
        Vector3 offset;
        VectorSubtract(&offset, eye, m_followed);
        float stickX = 0.0f;
        float stickY = 0.0f;
        if (pad != 0 && m_blend >= 1.0f) {
            stickX = pad->m_axes[2] / 127.0f;
            stickY = pad->m_axes[3] / -127.0f;
            if ((stickX > 0.05f && m_wallPushX < 0) || (stickX < -0.05 && m_wallPushX > 0)) {
                stickX = 0.0f;
            }
            if ((stickY > 0.05f && m_wallPushY < 0) || (stickY < -0.05 && m_wallPushY > 0)) {
                stickY = 0.0f;
            }
        }
        m_turnSpeed = 0.6f * (stickX - m_turnSpeed) + m_turnSpeed;
        m_riseSpeed = 0.6f * (stickY - m_riseSpeed) + m_riseSpeed;
        if (moving && fabsf(stickY) < 0.05f) {
            // Drift back to the usual height while it moves
            if (offset.y < 1.75f * scale.y) {
                m_riseSpeed = 0.4f * ((4.0f * (1.75f - offset.y / scale.y)) / 1.05f - m_riseSpeed) + m_riseSpeed;
            } else {
                m_riseSpeed = 0.4f * ((4.0f * (1.75f - offset.y / scale.y)) / 1.25f - m_riseSpeed) + m_riseSpeed;
            }
        }
        m_clearTime += a_dt;
        if (m_distanceScale < m_wantedScale && m_clearTime > 0.1f) {
            m_distanceScale += 0.4f * a_dt;
            if (m_distanceScale > m_wantedScale) {
                m_distanceScale = m_wantedScale;
            }
        } else if (m_distanceScale > m_wantedScale) {
            m_distanceScale -= 0.5f * a_dt;
            if (m_distanceScale < m_wantedScale) {
                m_distanceScale = m_wantedScale;
            }
        }
        dist = sqrtf(offset.x * offset.x + offset.z * offset.z);
        wanted = m_distanceScale * (scale.y * GetFollowDistance(offset.y / scale.y));
        if (dist < 0.01f) {
            MatrixGetAt(matrix, &target);
            target.y = 0.0f;
            VectorScaleAdd(&offset, target, -0.1f);
            dist = sqrtf(offset.x * offset.x + offset.z * offset.z);
        }
        most = 4.0f * scale.y * a_dt + dist;
        if (wanted > most) {
            wanted = most;
        }
        ratio = wanted / dist;
        if (ratio > 1.3f) {
            ratio = 1.3f;
        }
        offset.x *= ratio;
        offset.z *= ratio;
        Vector3 next;
        VectorAdd(&next, offset, m_followed);
        reach = 0.2f * scale.y + (dist > wanted ? dist : wanted);

        // What's near enough to get in the way
        Vector3 center;
        center = look;
        Vector3 extent;
        extent = Vector3(reach, reach, reach);
        unsigned int room =
            (unsigned int)camera->m_world->m_collisionWorld->FindZoneAfterMove(camera->m_zones[0], camPos, center);
        world->m_cameraObjects.Resize(0);
        world->QueryBox(&center, &extent, &world->m_cameraObjects, GROUP_LEVEL_ONLY, room, false, false);
        world->m_cameraBlockers.Resize(0);
        for (unsigned int i = 0; i < world->m_cameraObjects.m_size; i++) {
            if (world->m_cameraObjects.m_data[i]->m_group & (GROUP_LEVEL | GROUP_UNK200)) {
                ArrayAdd(world->m_cameraBlockers, world->m_cameraObjects.m_data[i]);
            }
        }
        Vector3 head(pos);
        float low = 0.2f * scale.y + head.y;
        head.y = look.y > low ? look.y : low;

        bool blocked = false;
        if (world->m_cameraObjects.m_size != 0) {
            float dy = fabsf(eye.y - m_lastEye.y);
            if (dy > 0.01f) {
                // Move up or down a step at a time, as far as it can
                if (eye.y < m_lastEye.y) {
                    eye.y -= 0.01f;
                } else {
                    eye.y += 0.01f;
                }
                if (world->CastSphereAgainst(0.2f * scale.y, &m_lastEye, &eye, &hit, &world->m_cameraObjects)) {
                    hit.m_fraction -= 0.01f / (0.01f + dy);
                    VectorLerp(&eye, m_lastEye, eye, hit.m_fraction);
                    VectorSubtract(&offset, eye, m_followed);
                    dist = sqrtf(offset.x * offset.x + offset.z * offset.z);
                    wanted = m_distanceScale * (scale.y * GetFollowDistance(offset.y / scale.y));
                    most = 4.0f * scale.y * a_dt + dist;
                    if (wanted > most) {
                        wanted = most;
                    }
                    ratio = wanted / dist;
                    offset.x *= ratio;
                    offset.z *= ratio;
                    VectorAdd(&next, offset, m_followed);
                } else {
                    if (eye.y < m_lastEye.y) {
                        eye.y += 0.01f;
                    } else {
                        eye.y -= 0.01f;
                    }
                }
            }
            if (ratio > 1.01f) {
                // Moving away: slide out, halving back to the last free spot if the object's hidden
                if (world->MoveSphereAndSlide(&world->m_cameraObjects, &eye, &next, 0.2f * scale.y)) {
                    if (world->CastSphereAgainst(0.2f * scale.y, &next, &head, &hit, &world->m_cameraObjects)) {
                        for (unsigned int i = 0; i < 3; i++) {
                            VectorLerp(&target, eye, next, 0.5f);
                            if (world->CastSphereAgainst(0.2f * scale.y, &target, &head, &hit,
                                                         &world->m_cameraObjects)) {
                                next = target;
                            } else {
                                eye = target;
                            }
                        }
                    } else {
                        eye = next;
                    }
                } else {
                    eye = next;
                }
            } else if (ratio < 0.99f) {
                // Moving in
                world->MoveSphereAndSlide(&world->m_cameraObjects, &eye, &next, 0.2f * scale.y);
                eye = next;
                target.x = look.x - eye.x;
                target.y = 0.0f;
                target.z = look.z - eye.z;
                m_snapTarget = target.LengthSquared() > 20.25f * m_wantedScale * m_wantedScale;
            }

            if (world->CastSphereAgainst(0.2f * scale.y, &head, &eye, &hit, &world->m_cameraBlockers)) {
                // Something's between it and the object: turn away from it
                blocked = true;
                Vector3 toEye;
                VectorSubtract(&toEye, head, eye);
                Vector3 side;
                VectorCross(&side, toEye, up);
                NormalizeVector(&side);
                Vector3 vert;
                VectorCross(&vert, side, toEye);
                NormalizeVector(&vert);
                float hitT = hit.m_fraction;
                float sideHit = -Dot(side, hit.m_normal);
                float upHit = -Dot(vert, hit.m_normal);
                float backSideHit;
                float backT;
                if (world->CastSphereAgainst(0.2f * scale.y, &eye, &head, &hit, &world->m_cameraBlockers)) {
                    backSideHit = -Dot(side, hit.m_normal);
                    backT = hit.m_fraction;
                } else {
                    backT = 0.0f;
                    backSideHit = sideHit;
                }
                bool turn;
                float step;
                float along;
                if (sideHit * backSideHit < 0.0f) {
                    // Hit from both sides: look for a gap between them
                    Vector3 gapStart;
                    VectorLerp(&gapStart, eye, head, backT);
                    Vector3 gapEnd;
                    VectorLerp(&gapEnd, head, eye, hitT);
                    VectorSubtract(&target, gapEnd, gapStart);
                    float gapLength = VectorLength(target);
                    if (gapLength < 3.0f * (0.2f * scale.y)) {
                        goto turnAway;
                    }
                    along = step = 0.2f * scale.y / gapLength;
                    turn = false;
                    while (along < 1.0f) {
                        VectorLerp(&target, gapStart, gapEnd, along);
                        if (world->CastSphereAgainst(0.2f * scale.y, &target, &gapEnd, &hit, &world->m_cameraObjects)) {
                            if (hit.m_fraction < 0.01f) {
                                along += step;
                                continue;
                            }
                            if (sideHit * -Dot(side, hit.m_normal) < 0.0f) {
                                VectorLerp(&gapStart, target, gapEnd, hit.m_fraction);
                                VectorSubtract(&target, gapEnd, gapStart);
                                gapLength = VectorLength(target);
                                along = step = 0.2f * scale.y / gapLength;
                                continue;
                            }
                            turn = true;
                        }
                        if (world->CastSphereAgainst(0.2f * scale.y, &target, &gapStart, &hit,
                                                     &world->m_cameraObjects)) {
                            if (hit.m_fraction > 0.01f) {
                                VectorLerp(&eye, target, gapStart, hit.m_fraction - 0.01f);
                            } else {
                                eye = target;
                            }
                        } else {
                            eye = gapEnd;
                        }
                        along = 0.0f;
                        if (turn) {
                            goto turnAway;
                        }
                        break;
                    }
                    if (along >= 1.0f) {
                        m_snapTarget = true;
                    }
                } else {
                turnAway:
                    if (sideHit < 0.0f) {
                        m_wallPushX = 1;
                        float wantedSpeed = 2.0f * (-1.0f / (4.0f * sideHit - 0.25f)) * (1.0f - 0.6f * hitT);
                        if (m_turnSpeed < wantedSpeed) {
                            m_turnSpeed = 0.8f * (wantedSpeed - m_turnSpeed) + m_turnSpeed;
                        }
                    } else if (sideHit > 0.0f) {
                        m_wallPushX = -1;
                        float wantedSpeed = 2.0f * (-1.0f / (4.0f * sideHit + 0.25f)) * (1.0f - 0.6f * hitT);
                        if (m_turnSpeed > wantedSpeed) {
                            m_turnSpeed = 0.8f * (wantedSpeed - m_turnSpeed) + m_turnSpeed;
                        }
                    }
                    if (fabsf(upHit) > 1.5f * fabsf(sideHit)) {
                        if (upHit < 0.0f) {
                            m_wallPushY = 1;
                            m_riseSpeed = 2.0f * (1.0f + upHit) * (1.0f - 0.6f * hitT) + m_riseSpeed;
                        } else if (upHit > 0.0f) {
                            m_wallPushY = -1;
                            m_riseSpeed = m_riseSpeed - 2.0f * (1.0f - upHit) * (1.0f - 0.6f * hitT);
                        }
                    }
                }
            } else {
                m_wallPushX = 0;
                m_wallPushY = 0;
            }
        } else {
            eye = next;
            m_wallPushX = 0;
            m_wallPushY = 0;
        }

        // Turn round the object and move up and down
        VectorSubtract(&next, eye, m_followed);
        if (m_turnSpeed) {
            angle = 2.0f * (-m_turnSpeed * a_dt);
            sine = sin(angle);  // (sin here but cosf below, as in the original)
            float cosine = cosf(angle);
            next = Vector3(next.x * cosine - next.z * sine, next.y, next.x * sine + next.z * cosine);
        }
        if (m_riseSpeed) {
            VectorSubtract(&target, look, eye);
            target.y = 0.0f;
            float flatDistance = sqrtf(target.x * target.x + target.z * target.z);
            float lowest;
            if (flatDistance < 0.8f * scale.y) {
                lowest = Lerp(3.0f * scale.y, 0.7f * scale.y, flatDistance / (0.8f * scale.y));
            } else {
                lowest = 0.7f * scale.y;
            }
            float newHeight = scale.y * (2.0f * (m_riseSpeed * a_dt)) + next.y;
            next.y = Clamp(newHeight, lowest, 3.0f * scale.y);
        }
        VectorAccumulate(&next, m_followed);
        if (blocked) {
            float height = next.y;
            if (world->MoveSphereAndSlide(&world->m_cameraObjects, &eye, &next, 0.2f * scale.y)) {
                eye = next;
                next.y = height;
                if (world->CastSphereAgainst(0.2f * scale.y, &eye, &next, &hit, &world->m_cameraObjects)) {
                    VectorLerp(&next, eye, next, hit.m_fraction);
                }
            }
            eye = next;
        } else if (world->CastSphereAgainst(0.2f * scale.y, &head, &next, &hit, &world->m_cameraBlockers)) {
            // The move would lose sight of the object
            m_clearTime = 0.0f;
            if (m_distanceScale > 0.3f) {
                m_distanceScale = m_distanceScale - 0.5f * a_dt;
            }
            float height = next.y;
            target = next;
            if (world->MoveSphereAndSlide(&world->m_cameraObjects, &eye, &next, 0.2f * scale.y) &&
                !world->CastSphereAgainst(0.2f * scale.y, &head, &next, &hit, &world->m_cameraBlockers)) {
                VectorSubtract(&target, next, look);
                if (target.x * target.x + target.z * target.z > 0.8f * scale.y * 0.8f * scale.y) {
                    eye = next;
                }
            } else {
                VectorSubtract(&target, next, look);
                if (target.x * target.x + target.z * target.z > 0.8f * scale.y * 0.8f * scale.y) {
                    for (unsigned int i = 0; i < 2; i++) {
                        VectorLerp(&target, eye, next, 0.5f);
                        if (world->CastSphereAgainst(0.2f * scale.y + 0.01f, &target, &head, &hit,
                                                     &world->m_cameraBlockers)) {
                            next = target;
                        } else {
                            eye = target;
                        }
                    }
                }
                next.x = eye.x;
                next.y = height;
                next.z = eye.z;
                if (world->CastSphereAgainst(0.2f * scale.y + 0.01f, &head, &next, &hit, &world->m_cameraObjects)) {
                    m_turnSpeed = 0.0f;
                    m_riseSpeed = 0.0f;
                } else {
                    eye = next;
                }
            }
        } else {
            ArraySubtract(world->m_cameraObjects, world->m_cameraBlockers);
            if (world->CastSphereAgainst(0.2f * scale.y, &eye, &next, &hit, &world->m_cameraObjects)) {
                VectorLerp(&eye, eye, next, hit.m_fraction - 0.01f);
            } else {
                eye = next;
            }
        }
        VectorLerp(&m_position, m_position, eye, 0.4f);
        m_lastEye = eye;

        // Look up at the object if it's gone above the view
        SetVector(target, m_followed.x, pos.y + scale.y, m_followed.z);
        if (target.y > look.y) {
            Vector3 toLook;
            VectorSubtract(&toLook, look, m_position);
            Vector3 toTarget;
            VectorSubtract(&toTarget, target, m_position);
            NormalizeVector(&toLook);
            NormalizeVector(&toTarget);
#if AVOID_UB
            // rounding can take the dot product just past -1 or 1, where acos has no answer
            float angle = acos(Clamp(Dot(toLook, toTarget), -1.0f, 1.0f));
#else
            float angle = acos(Dot(toLook, toTarget));
#endif
            float over = angle - 0.3f * camera->m_fovY * camera->m_viewport->m_rect.m_height;
            if (over > 0.0f) {
                look.y = look.y + (over * (target.y - look.y)) / angle;
            }
        }
        m_target.x = look.x;
        m_target.y = 0.6f * (look.y - m_target.y) + m_target.y;
        m_target.z = look.z;

        // Blend in
        if (m_blend < 1.0f) {
            m_blend = m_blendRate * a_dt + m_blend;
            if (m_blend > 1.0f) {
                m_blend = 1.0f;
                m_swingDirection = 0;
                target = m_position;
                look = m_target;
                camera->SetFov(m_fov);
            } else if (m_swinging) {
                // Swing round the object
                float ease = -0.5f * cosf(3.1415927f * m_blend) + 0.5f;
                float startYaw;
                float endYaw;
                Vector3 startDirection;
                VectorSubtract(&startDirection, m_blendFromTarget, m_blendFromPosition);
                NormalizeVector(&startDirection);
                Vector3 endDirection;
                VectorSubtract(&endDirection, m_target, m_position);
                NormalizeVector(&endDirection);
                float startLength = VectorDistance(m_blendFromTarget, m_blendFromPosition);
                float endLength = VectorDistance(m_target, m_position);
                float length = ease * (endLength - startLength) + startLength;
                // (angle is the starting pitch here)
                angle = atan2(startDirection.y,
                              sqrtf(startDirection.x * startDirection.x + startDirection.z * startDirection.z));
                float endPitch = atan2(endDirection.y,
                                       sqrtf(endDirection.x * endDirection.x + endDirection.z * endDirection.z));
                float pitch = ease * (endPitch - angle) + angle;
                float rawStartYaw = atan2(startDirection.x, startDirection.z);
                startYaw = rawStartYaw;
                if (rawStartYaw < 0.0f) {
                    startYaw += 6.2831855f;
                } else if (rawStartYaw >= 6.2831855f) {
                    startYaw -= 6.2831855f;
                }
                float rawEndYaw = atan2(endDirection.x, endDirection.z);
                endYaw = rawEndYaw;
                if (rawEndYaw < 0.0f) {
                    endYaw += 6.2831855f;
                } else if (rawEndYaw >= 6.2831855f) {
                    endYaw -= 6.2831855f;
                }
                if (m_swingDirection == 0) {
                    if (endYaw >= startYaw) {
                        m_swingDirection = endYaw - startYaw < 3.1415927f ? 1 : -1;
                    } else {
                        m_swingDirection = startYaw - endYaw < 3.1415927f ? -1 : 1;
                    }
                }
                if (m_swingDirection > 0) {
                    if (endYaw < startYaw) {
                        endYaw += 6.2831855f;
                    }
                    if (endYaw - startYaw > 4.712389f) {
                        m_swingDirection = -1;
                        endYaw -= 6.2831855f;
                    }
                } else {
                    if (endYaw > startYaw) {
                        endYaw -= 6.2831855f;
                    }
                    if (startYaw - endYaw > 4.712389f) {
                        m_swingDirection = 1;
                        endYaw += 6.2831855f;
                    }
                }
                VectorLerp(&look, m_blendFromTarget, m_target, ease);
                camera->SetFov(ease * (m_fov - m_blendFromFov) + m_blendFromFov);
                float yaw = ease * (endYaw - startYaw) + startYaw;
                target.x = sin(yaw);
                target.z = cos(yaw);
                target.y = tan(pitch);
                NormalizeVector(&target);
                target.x *= -length;
                target.y *= -length;
                target.z *= -length;
                VectorAccumulate(&target, look);
                if (world->CastSphere(0.2f * scale.y + 0.01f, &look, &target, &hit, GROUP_LEVEL_ONLY,
                                      (unsigned int)player->m_zones[0])) {
                    VectorLerp(&target, look, target, hit.m_fraction);
                }
            } else {
                float ease = -0.5f * cosf(3.1415927f * m_blend) + 0.5f;
                VectorLerp(&target, m_blendFromPosition, m_position, ease);
                VectorLerp(&look, m_blendFromTarget, m_target, ease);
                camera->SetFov(ease * (m_fov - m_blendFromFov) + m_blendFromFov);
            }
        } else {
            target = m_position;
            look = m_target;
            m_swingDirection = 0;
        }

        // Place the camera, and move it into the room it's now in
        RwV3d worldUp = {0.0f, 1.0f, 0.0f};
        RwMatrixTag view;
        AimMatrix(&view, &target, &look, &worldUp);
        RwMatrixOptimize(&view, 0);
        RwFrameTransform(camera->m_frame, &view, 0);
        Zone* lastRoom = camera->m_zones[0];
        Zone* newRoom = 0;
        CollisionObject* ground;
        if (blocked || player->m_zoneCount == 0 || player->m_collide == 0 ||
            (ground = player->m_collide->m_object) == 0) {
            newRoom = camera->m_world->m_collisionWorld->FindZoneAfterMove(lastRoom, camPos, target);
        } else {
            look = ground->m_center;
            newRoom = camera->m_world->m_collisionWorld->FindZoneAfterMove(player->m_zones[0], look, target);
        }
        if (newRoom != 0 && newRoom != lastRoom) {
            camera->SetZones(&newRoom, 1);
        }
    } else {
        camera->LookUpTracked();
    }
}

// 0x80051938
static float GetFollowDistance(float a_height) {
    if (a_height > 1.75f) {
        return 0.5999999f * sinf(1.5707964f * ((3.0f - a_height) / 1.25f)) + 3.0f;
    }
    return 2.6f + sinf(1.5707964f * ((a_height - 0.7f) / 1.05f));
}

// 0x800519B8
int FollowCameraMode::SetProperty(const char* a_name, const char* a_value) {
    if (strcmp(a_name, "dist") == 0 && sscanf(a_value, "%f", &m_wantedScale) > 0) {
        return 1;
    }
    // "Reset" isn't reported as taken (it returns 0); no script sends it
    if (strcmp(a_name, "Reset") == 0) {
        m_snapTarget = true;
        m_restart = true;
    }
    return 0;
}
