// Blistering Barnacles: the plank: the players pull its ends, its bucket slides to the low end and
// spills barnacles when it hits hard, and barnacles scraped off the wall fly into it.
// The file name is made up (the original's isn't known). The BlisteringBarnacles_ names are real
// (scripts), the rest made up.
#include "game/minigames/downtown/blisteringbarnacles/IThink_BB_Plank.h"
#include "engine/objects/parts/IMoveFrame.h"
#include "engine/objects/ScriptedObject.h"
#include "engine/sound/SoundManager.h"
#include "engine/memory/EngineHeap.h"
#include "engine/math/MatrixUtil.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/world/Zone.h"
#include "engine/world/World.h"
#include "engine/util/Construct.h"
#include "engine/macros.h"
#include "game/system/GameObjectType.h"
#include "gmCallScript.h"
#include "gmThread.h"
#include "gmMachine.h"
#include "engine/math/VectorSet.h"
#include "engine/objects/parts/MoveHelpers.h"
#include "engine/math/MatrixHelpers.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <new>

// RenderWare (only the parts used)
extern "C" {
RwMatrixTag* RwMatrixOptimize(RwMatrixTag* a_matrix, const void* a_tolerance);
}

int gmfBlisteringBarnacles_RegisterBarnacle(gmThread* a_thread);
int gmfBlisteringBarnacles_UnregisterBarnacle(gmThread* a_thread);
int gmfBlisteringBarnacles_GotBarnacle(gmThread* a_thread);

inline Vector3::Vector3() {}

// Where a_object is from a_origin
static inline Vector3 OffsetFrom(GameObject* a_object, const Vector3& a_origin) {
    Vector3 offset = PositionOf(a_object);
    offset -= a_origin;
    return offset;
}

static inline void TransformInPlace(Vector3* a_point, const RwMatrixTag& a_matrix) {
    float movedZ, movedY, movedX;
    movedX = a_point->x * a_matrix.right.x + a_point->y * a_matrix.up.x + a_point->z * a_matrix.at.x + a_matrix.pos.x;
    movedY = a_point->x * a_matrix.right.y + a_point->y * a_matrix.up.y + a_point->z * a_matrix.at.y + a_matrix.pos.y;
    movedZ = a_point->x * a_matrix.right.z + a_point->y * a_matrix.up.z + a_point->z * a_matrix.at.z + a_matrix.pos.z;
    a_point->x = movedX;
    a_point->y = movedY;
    a_point->z = movedZ;
}

static inline void TransformPoint(Vector3* a_out, const Vector3& a_point, const RwMatrixTag& a_matrix) {
    float py, px, pz;
    px = a_point.x;
    py = a_point.y;
    pz = a_point.z;
    float movedX = a_matrix.pos.x + (pz * a_matrix.at.x + (px * a_matrix.right.x + py * a_matrix.up.x));
    float movedY = a_matrix.pos.y + (pz * a_matrix.at.y + (px * a_matrix.right.y + py * a_matrix.up.y));
    float movedZ = a_matrix.pos.z + (pz * a_matrix.at.z + (px * a_matrix.right.z + py * a_matrix.up.z));
    a_out->x = movedX;
    a_out->y = movedY;
    a_out->z = movedZ;
}

// A rotation about the Y or Z axis
static inline void SetRotationY(RenderMatrix& a_matrix, float a_angle) {
    a_matrix.SetIdentity();
    float sine = sinf(a_angle);
    float cosine = cosf(a_angle);
    a_matrix.m_matrix.at.x = sine;
    a_matrix.m_matrix.right.x = cosine;
    a_matrix.m_matrix.at.z = cosine;
    a_matrix.m_matrix.right.z = -sine;
}
static inline void SetRotationZ(RenderMatrix& a_matrix, float a_angle) {
    a_matrix.SetIdentity();
    float sine = sinf(a_angle);
    float cosine = cosf(a_angle);
    a_matrix.m_matrix.right.y = sine;
    a_matrix.m_matrix.right.x = cosine;
    a_matrix.m_matrix.up.y = cosine;
    a_matrix.m_matrix.up.x = -sine;
}

static inline float ArcSin(float a_sine) {
    return asin(a_sine);
}

// a_object's place in the world: its own, plus its parent's if it has one
static inline void GetWorldPosition(Vector3* a_out, GameObject* a_object) {
    *a_out = a_object->m_frame->modelling.pos;
    IHierarchy* node = a_object->m_hierarchy;
    if (node != 0 && node->GetParent() != 0) {
        *a_out += PositionOf(node->GetParent()->GetOwner());
    }
}

// Pushes a_object's script object as a parameter (NULL if it has none)
static inline void AddObjectParam(GameObject* a_object) {
    if (a_object != 0) {
        if (a_object->m_script != 0) {
            gmCallScript::AddParamUser(a_object->m_script->GetUserObject());
        } else {
            gmCallScript::AddParamNull();
        }
    } else {
        gmCallScript::AddParamNull();
    }
}

static void BB_OnPlankSoundDone(SoundInstance* a_sound, void* a_data, int a_event);

static inline void SetDoneCallback(SoundInstance* a_sound, IThink_BB_Plank* a_plank) {
    if (a_sound != 0) {
        a_sound->SetCallback(BB_OnPlankSoundDone, a_plank);
    }
}

// 0x800E979C
IThink_BB_Plank::IThink_BB_Plank() : IThink(0, UPDATE_IN_SHOWN_ZONE, 0) {
    m_matrix.SetIdentity();
    m_swayPhase = RandRange(0.0f, 6.28f);
}

// 0x800E99F4
IThink_BB_Plank::~IThink_BB_Plank() {
}

// 0x800E9AE0
IThink_BB_Plank* CreateIThink_BB_Plank(GameObject* a_owner, IThink_BB_PlankData* a_data) {
    IThink_BB_Plank* plank = (IThink_BB_Plank*)MemAlloc(sizeof(IThink_BB_Plank), 0);
    ConstructAt(plank);
    plank->SetOwner(a_owner);
    plank->m_rig.m_leftPulleyName = a_data->m_leftPulleyName;
    plank->m_rig.m_rightPulleyName = a_data->m_rightPulleyName;
    plank->m_rig.m_leftTopName = a_data->m_leftTopName;
    plank->m_rig.m_rightTopName = a_data->m_rightTopName;
    plank->m_rig.m_bucketName = a_data->m_bucketName;
    plank->m_rig.m_barnacleName = a_data->m_barnacleName;
    plank->m_rig.m_pullSpeed = a_data->m_pullSpeed;
    plank->m_rig.m_dropRange = a_data->m_dropRange;
    plank->m_rig.m_maxDropDifference = a_data->m_maxDropDifference;
    plank->m_rig.m_swayAmount = a_data->m_swayAmount;
    plank->m_rig.m_barnacleRadius = a_data->m_barnacleRadius;
    plank->m_bucket.m_slideForce = a_data->m_slideForce;
    plank->m_bucket.m_friction = a_data->m_friction;
    plank->m_bucket.m_maxOffset = a_data->m_maxOffset;
    plank->m_bucket.m_bounce = a_data->m_bounce;
    plank->m_bucket.m_spillPerSpeed = a_data->m_spillPerSpeed;
    plank->m_bucket.m_maxCatchSpeed = a_data->m_maxCatchSpeed;
    plank->m_matrix = GetRenderMatrix(a_owner);
    BindBlisteringBarnaclesLib(g_scriptMachine);
    return plank;
}

// 0x800E9C60
void IThink_BB_Plank::Release() {
    unsigned int i;
    for (i = 0; i < m_flyingBarnacles.m_size; i++) {
        BB_Barnacle* barnacle = m_flyingBarnacles.m_data[i];
        GameObject* object = GetObject(barnacle->m_object);
        if (object != 0) {
            object->Destroy();
        }
        delete barnacle;
    }
    m_flyingBarnacles.Clear();
    for (i = 0; i < m_fallingBarnacles.m_size; i++) {
        BB_Barnacle* barnacle = m_fallingBarnacles.m_data[i];
        GameObject* object = GetObject(barnacle->m_object);
        if (object != 0) {
            object->Destroy();
        }
        delete barnacle;
    }
    m_fallingBarnacles.Clear();
    for (i = 0; i < m_hullBarnacles.m_size; i++) {
        delete m_hullBarnacles.m_data[i];
    }
    m_hullBarnacles.Clear();
    this->~IThink_BB_Plank();
    MemFree(this);
}

// 0x800E9E30
bool IThink_BB_Plank::Activate() {
    GameObject* owner = IComponent::m_owner;
    Matrix matrix = owner->GetMatrix();
    Vector3 position(matrix.pos);
    GameObject* object = owner->m_world->FindObject(m_rig.m_leftPulleyName);
    if (object != 0) {
        m_rig.m_leftPulley = object;
        m_rig.m_leftPulleyOffset = OffsetFrom(object, position);
    }
    object = IComponent::m_owner->m_world->FindObject(m_rig.m_rightPulleyName);
    if (object != 0) {
        m_rig.m_rightPulley = object;
        m_rig.m_rightPulleyOffset = OffsetFrom(object, position);
    }
    object = IComponent::m_owner->m_world->FindObject(m_rig.m_bucketName);
    if (object != 0) {
        m_rig.m_bucketObject = object;
        m_rig.m_bucketOffset = OffsetFrom(object, position);
        m_rig.m_bucketOffset.x = (m_rig.m_rightPulleyOffset.x + m_rig.m_leftPulleyOffset.x) / 2.0f;
    }
    m_rig.m_length = Length(m_rig.m_rightPulleyOffset - m_rig.m_leftPulleyOffset);
    if (m_rig.m_maxDropDifference > m_rig.m_length) {
        m_rig.m_maxDropDifference = m_rig.m_length;
    }
    GameObject* leftTop = IComponent::m_owner->m_world->FindObject(m_rig.m_leftTopName);
    GameObject* rightTop = IComponent::m_owner->m_world->FindObject(m_rig.m_rightTopName);
    if (leftTop != 0 && rightTop != 0) {
        m_rig.m_leftTop = PositionOf(leftTop);
        m_rig.m_rightTop = PositionOf(rightTop);
        m_rig.m_leftDrop = m_rig.m_leftMaxDrop = m_rig.m_leftTop.y - position.y;
        m_rig.m_rightDrop = m_rig.m_rightMaxDrop = m_rig.m_rightTop.y - position.y;
        m_rig.m_leftMaxDrop += m_rig.m_dropRange;
        m_rig.m_rightMaxDrop += m_rig.m_dropRange;
    }
    return true;
}

// 0x800EA1F4
void BB_PlankPreDraw(IRender* a_part) {
}

// 0x800EA1F8
void IThink_BB_Plank::Update(float a_dt) {
    m_swayPhase += a_dt;
    if (m_swayPhase > 6.29f) {
        m_swayPhase -= 6.29f;
    }
    UpdateBucket(a_dt);
    UpdateFallingBarnacles(a_dt);
    UpdateFlyingBarnacles(a_dt);
    PlaceParts();
    UpdateSounds();
}

// 0x800EA28C
void IThink_BB_Plank::AddPlayer(GameObject* a_player) {
    if (m_rig.m_playerCount < ARRAY_SIZE(m_rig.m_players)) {
        m_rig.m_players[m_rig.m_playerCount] = a_player;
        m_rig.m_playerCount++;
    }
}

// 0x800EA2DC
GameObject* IThink_BB_Plank::GetOtherPlayer(GameObject* a_player) {
    GameObject* other = GetObject(m_rig.m_players[0]);
    if (other == a_player) {
        other = GetObject(m_rig.m_players[1]);
    }
    return other;
}

// 0x800EA344
void IThink_BB_Plank::PlaceParts() {
    GameObject* owner = GetPlankObject();
    // Where the players are, from the plank
    RenderMatrix toPlank = m_matrix;
    MatrixInvert(&toPlank.m_matrix);
    Vector3 playerPositions[2];
    for (int i = 0; i < ARRAY_SIZE(m_rig.m_players); i++) {
        GameObject* player = GetObject(m_rig.m_players[i]);
        if (player != 0) {
            playerPositions[i] = player->m_frame->modelling.pos;
            TransformInPlace(&playerPositions[i], toPlank.m_matrix);
            playerPositions[i].y = 0.1f;
        }
    }
    // Its middle is halfway between its ends
    Vector3 leftEnd = m_rig.m_leftTop;
    leftEnd.y -= m_rig.m_leftDrop;
    Vector3 rightEnd = m_rig.m_rightTop;
    rightEnd.y -= m_rig.m_rightDrop;
    Vector3 middle;
    SetVector(middle, (leftEnd + rightEnd) * 0.5f);
    m_matrix.SetIdentity();
    // It tilts to the ends' heights, and sways
    float sway = m_rig.m_swayAmount * (float)cos(m_swayPhase);
    float quarter = 0.25f * sway;
#if AVOID_UB
    // the drops can differ by the whole length, and the sway adds to that
    float tilt = ArcSin(Clamp(((m_rig.m_rightDrop + quarter) - (m_rig.m_leftDrop - quarter)) / m_rig.m_length,
                              -1.0f, 1.0f));
#else
    float tilt = ArcSin(((m_rig.m_rightDrop + quarter) - (m_rig.m_leftDrop - quarter)) / m_rig.m_length);
#endif
    TurnAboutZ(m_matrix.m_matrix, tilt);
    middle.x += sway;
    // The pulleys
    GameObject* pulley = GetObject(m_rig.m_leftPulley);
    if (pulley != 0) {
        Vector3 position = m_rig.m_leftPulleyOffset;
        TransformInPlace(&position, m_matrix.m_matrix);
        position += middle;
        Matrix matrix = pulley->GetMatrix();
        SetMatrixPos(matrix, position);
        PlaceObject(pulley, &matrix);
    }
    pulley = GetObject(m_rig.m_rightPulley);
    if (pulley != 0) {
        Vector3 position = m_rig.m_rightPulleyOffset;
        TransformInPlace(&position, m_matrix.m_matrix);
        position += middle;
        Matrix matrix = pulley->GetMatrix();
        SetMatrixPos(matrix, position);
        PlaceObject(pulley, &matrix);
    }
    // The bucket, turned and rocking
    GameObject* bucket = GetObject(m_rig.m_bucketObject);
    if (bucket != 0) {
        Vector3 position = m_rig.m_bucketOffset;
        position.x += m_bucket.m_offset;
        TransformInPlace(&position, m_matrix.m_matrix);
        position += middle;
        RenderMatrix spin;
        Vector3 scale;
        MatrixGetScale(&bucket->m_frame->modelling, &scale);
        SetRotationY(spin, m_bucket.m_turn);
        RenderMatrix rock;
        float angle = m_bucket.m_wobble * (float)cos(m_bucket.m_wobblePhase);
        SetRotationZ(rock, angle);
        position.y += 0.2f * fabsf(angle);
        MatrixAppend(&spin.m_matrix, &rock.m_matrix);
        MatrixAppend(&spin.m_matrix, &m_matrix.m_matrix);
        SetMatrixPos(spin.m_matrix, position);
        ScaleAxes(spin.m_matrix, scale);
        PlaceObject(bucket, &spin.m_matrix);
    }
    // Its own frame, and the players on it
    SetMatrixPos(m_matrix.m_matrix, middle);
    PlaceObject(owner, &m_matrix.m_matrix);
    for (int i = 0; i < ARRAY_SIZE(m_rig.m_players); i++) {
        GameObject* player = GetObject(m_rig.m_players[i]);
        if (player != 0) {
            TransformPoint(&playerPositions[i], playerPositions[i], m_matrix.m_matrix);
            Matrix matrix = player->GetMatrix();
            SetMatrixPos(matrix, playerPositions[i]);
            PlaceObject(player, &matrix);
        }
    }
}

// 0x800EADF0
bool IThink_BB_Plank::PullLeft(const char* a_soundPrefix, float a_pull, float a_dt) {
    float oldDrop = m_rig.m_leftDrop;
    bool canMove = true;
    m_sounds.m_leftPull = a_pull;
    m_sounds.m_leftPrefix = a_soundPrefix;
    float distance = a_pull * a_dt;
    m_rig.m_leftDrop += distance * m_rig.m_pullSpeed;
    if (m_rig.m_leftDrop > m_rig.m_leftMaxDrop) {
        m_rig.m_leftDrop = m_rig.m_leftMaxDrop;
        canMove = false;
    } else if (m_rig.m_leftDrop < 0.0f) {
        canMove = false;
        m_rig.m_leftDrop = 0.0f;
    }
    if (fabsf(m_rig.m_leftDrop - m_rig.m_rightDrop) > m_rig.m_maxDropDifference) {
        canMove = false;
        m_rig.m_leftDrop = oldDrop;
    }
    if (!canMove) {
        m_sounds.m_leftPull = 0.0f;
    }
    return canMove;
}

// 0x800EAEEC
bool IThink_BB_Plank::PullRight(const char* a_soundPrefix, float a_pull, float a_dt) {
    float oldDrop = m_rig.m_rightDrop;
    bool canMove = true;
    m_sounds.m_rightPull = a_pull;
    m_sounds.m_rightPrefix = a_soundPrefix;
    float distance = a_pull * a_dt;
    m_rig.m_rightDrop += distance * m_rig.m_pullSpeed;
    if (m_rig.m_rightDrop > m_rig.m_rightMaxDrop) {
        m_rig.m_rightDrop = m_rig.m_rightMaxDrop;
        canMove = false;
    } else if (m_rig.m_rightDrop < 0.0f) {
        canMove = false;
        m_rig.m_rightDrop = 0.0f;
    }
    if (fabsf(m_rig.m_leftDrop - m_rig.m_rightDrop) > m_rig.m_maxDropDifference) {
        canMove = false;
        m_rig.m_rightDrop = oldDrop;
    }
    if (!canMove) {
        m_sounds.m_rightPull = 0.0f;
    }
    return canMove;
}

// 0x800EAFE8
void IThink_BB_Plank::UpdateBucket(float a_dt) {
    float impact = 0.0f;
    float rockStart = 0.0f;
    m_bucket.m_offset += m_bucket.m_speed * a_dt;
    if (m_bucket.m_offset > m_bucket.m_maxOffset) {
        m_bucket.m_offset = m_bucket.m_maxOffset;
        if (m_bucket.m_speed > 0.0f) {
            SpillBarnacles(m_bucket.m_speed);
            impact = m_bucket.m_speed;
            rockStart = 3.14159f;
            m_bucket.m_speed = impact * -m_bucket.m_bounce;
        }
    } else if (m_bucket.m_offset < -m_bucket.m_maxOffset) {
        m_bucket.m_offset = -m_bucket.m_maxOffset;
        if (m_bucket.m_speed < 0.0f) {
            SpillBarnacles(m_bucket.m_speed);
            impact = -m_bucket.m_speed;
            m_bucket.m_speed = m_bucket.m_speed * -m_bucket.m_bounce;
        }
    }
    m_bucket.m_turn += a_dt * fabsf(m_bucket.m_speed);
    if (m_bucket.m_turn > 6.29f) {
        m_bucket.m_turn -= 6.29f;
    }
    m_bucket.m_wobblePhase += 3.0f * a_dt;
    if (m_bucket.m_wobblePhase > 6.29f) {
        m_bucket.m_wobblePhase -= 6.29f;
    }
    float rocking = impact / 10.0f;
    if (rocking > m_bucket.m_wobble) {
        m_bucket.m_wobble = rocking;
        m_bucket.m_wobblePhase = rockStart;
    }
    if (m_bucket.m_wobble > 0.0f) {
        m_bucket.m_wobble -= a_dt;
        if (m_bucket.m_wobble < 0.0f) {
            m_bucket.m_wobble = 0.0f;
        }
    }
    float slide = IComponent::m_owner->m_frame->modelling.right.y * m_bucket.m_slideForce;
    m_bucket.m_speed += slide * a_dt;
    float drag = m_bucket.m_friction * a_dt;
    if (m_bucket.m_speed > drag) {
        m_bucket.m_speed -= drag;
    } else if (m_bucket.m_speed < -drag) {
        m_bucket.m_speed += drag;
    } else {
        m_bucket.m_speed = 0.0f;
    }
}

// 0x800EB1C0
void IThink_BB_Plank::SpillBarnacles(float a_speed) {
    float speed = fabs(a_speed);
    int count = (int)(m_bucket.m_spillPerSpeed * speed);
    if (count != 0) {
        GetSoundPart()->Play("bucket_hitL", false, 0.0f);
    } else if (speed > 0.25f) {
        SoundInstance* sound = GetSoundPart()->Play("bucket_hitS", false, 0.0f);
        if (sound != 0) {
            if (speed > 1.0f) {
                speed = 1.0f;
            }
            sound->SetVolume(speed);
        }
    }
    if (count > m_bucket.m_barnacleCount) {
        count = m_bucket.m_barnacleCount;
    }
    m_bucket.m_barnacleCount -= count;
    if (count != 0) {
        IScript* script = IComponent::m_owner->m_script;
        if (script != 0 && gmCallScript::BeginObject("OnLoseBarnacles", &script->m_table,
                                                     script->GetUserObject(), true)) {
            gmCallScript::Thread()->m_user = (int)IComponent::m_owner;
            gmCallScript::AddParamInt(count);
            gmCallScript::End();
        }
        GameObject* bucket = GetObject(m_rig.m_bucketObject);
        if (bucket != 0) {
            RenderMatrix matrix = GetRenderMatrix(bucket);
            Vector3 up(matrix.m_matrix.up);
            Vector3 position(matrix.m_matrix.pos);
            position += up * 0.3f;
            SetMatrixPos(matrix.m_matrix, position);
            for (int i = 0; i < count; i++) {
                BB_Barnacle* barnacle = CreateBarnacle(&matrix, BARNACLE_FALLING, m_rig.m_barnacleName, 0);
                if (barnacle != 0) {
                    float launchSpeed = RandRange(3.0f, 6.0f);
                    barnacle->m_velocity = up * launchSpeed;
                    barnacle->m_velocity.x += RandRange(-2.0f, 2.0f);
                    barnacle->m_velocity.z -= RandRange(1.0f, 2.0f);
                    barnacle->m_angle = RandRange(0.0f, 6.28f);
                    barnacle->m_spinSpeed = RandRange(2.0f, 4.0f);
                }
            }
        }
    }
}

// 0x800EB7B0
float IThink_BB_Plank::GetSlope() {
    return IComponent::m_owner->m_frame->modelling.right.y;
}

// 0x800EB7C0
BB_Barnacle* IThink_BB_Plank::CreateBarnacle(RenderMatrix* a_matrix, int a_kind, const char* a_name,
                                             GameObject* a_scraper) {
    GameObject* owner = IComponent::m_owner;
    GameObject* object = owner->m_world->CreateObject(a_name, 0, owner->m_zones[0]->m_data->m_name, false);
    BB_Barnacle* barnacle = 0;
    if (object != 0) {
        barnacle = new BB_Barnacle;
        barnacle->m_object = object;
        barnacle->m_scraper = a_scraper;
        if (a_kind == BARNACLE_FLYING) {
            m_flyingBarnacles.Add(barnacle);
            barnacle->m_start = a_matrix->m_matrix.pos;
            GameObject* bucket = GetObject(m_rig.m_bucketObject);
#if AVOID_UB
            barnacle->m_target = barnacle->m_start;  // else unset if there's no bucket
#endif
            if (bucket != 0) {
                barnacle->m_target = PositionOf(bucket);
                if (m_bucket.m_offset < 0.0f) {
                    barnacle->m_target.x += 1.0f;
                } else {
                    barnacle->m_target.x -= 1.0f;
                }
                barnacle->m_target.y += 0.3f * m_rig.m_barnacleRadius;
            }
            PlaceObject(object, &a_matrix->m_matrix);
        } else {
            RenderMatrix matrix = *a_matrix;
            Vector3 position(matrix.m_matrix.pos);
            matrix.SetIdentity();
            SetMatrixPos(matrix.m_matrix, position);
            PlaceObject(object, &matrix.m_matrix);
            m_fallingBarnacles.Add(barnacle);
        }
        if (a_scraper != 0) {
            IScript* script = a_scraper->m_script;
            if (script != 0 && gmCallScript::BeginObject("OnBarnacleOffHull", &script->m_table,
                                                         script->GetUserObject(), true)) {
                gmCallScript::Thread()->m_user = (int)a_scraper;
                AddObjectParam(object);
                gmCallScript::End();
            }
        }
    }
    return barnacle;
}

// 0x800EBDF0
void IThink_BB_Plank::UpdateFallingBarnacles(float a_dt) {
    for (int i = 0; i < (int)m_fallingBarnacles.m_size; i++) {
        BB_Barnacle* barnacle = m_fallingBarnacles[i];
        GameObject* object = GetObject(barnacle->m_object);
        barnacle->m_velocity.y += -10.0f * a_dt;
        barnacle->m_time += a_dt;
        if (barnacle->m_time > 5.0f) {
            m_fallingBarnacles.RemoveAt(i);
            if (object != 0) {
                object->Destroy();
            }
            delete barnacle;
            i--;
        } else if (object != 0) {
            RenderMatrix matrix = GetRenderMatrix(object);
            Vector3 position(matrix.m_matrix.pos);
            position += barnacle->m_velocity * a_dt;
            barnacle->m_angle += barnacle->m_spinSpeed * a_dt;
            if (barnacle->m_angle > 6.29f) {
                barnacle->m_angle -= 6.29f;
            }
            SetRotationX(matrix, barnacle->m_angle);
            SetMatrixPos(matrix.m_matrix, position);
            PlaceObject(object, &matrix.m_matrix);
        }
    }
}

// 0x800EC118
void IThink_BB_Plank::UpdateFlyingBarnacles(float a_dt) {
    for (int i = 0; i < (int)m_flyingBarnacles.m_size; i++) {
        BB_Barnacle* barnacle = m_flyingBarnacles[i];
        GameObject* object = LookUpHandle(barnacle->m_object);
        barnacle->m_velocity.y += -10.0f * a_dt;
        barnacle->m_time += a_dt;
        if (barnacle->m_time > 1.5f) {
            m_flyingBarnacles.RemoveAt(i);
            if (barnacle->m_isCaught) {
                m_bucket.m_barnacleCount++;
                IScript* script = IComponent::m_owner->m_script;
                if (script != 0 && gmCallScript::BeginObject("OnWinBarnacles", &script->m_table,
                                                             script->GetUserObject(), true)) {
                    gmCallScript::Thread()->m_user = (int)IComponent::m_owner;
                    gmCallScript::AddParamInt(1);
                    gmCallScript::End();
                }
                GameObject* scraper = LookUpHandle(barnacle->m_scraper);
                if (scraper != 0) {
                    IScript* script = scraper->m_script;
                    if (script != 0 && gmCallScript::BeginObject("OnBarnacleInBucket", &script->m_table,
                                                                 script->GetUserObject(), false)) {
                        gmCallScript::Thread()->m_user = (int)scraper;
                        AddObjectParam(GetObject(barnacle->m_object));
                        AddObjectParam(GetObject(m_rig.m_bucketObject));
                        gmCallScript::AddParamInt(barnacle->m_points);
                        gmCallScript::End();
                    }
                }
                if (object != 0) {
                    object->Destroy();
                }
                delete barnacle;
            } else {
                m_fallingBarnacles.Add(barnacle);
                barnacle->m_velocity = barnacle->m_target - barnacle->m_start;
                barnacle->m_velocity *= 0.6666667f;
                barnacle->m_velocity.y = 4.0f;
                barnacle->m_velocity.z -= RandRange(1.0f, 2.0f);
                IScript* script = IComponent::m_owner->m_script;
                if (script != 0 && gmCallScript::BeginObject("OnBarnacleMissBucket", &script->m_table,
                                                             script->GetUserObject(), true)) {
                    gmCallScript::Thread()->m_user = (int)IComponent::m_owner;
                    AddObjectParam(GetObject(barnacle->m_object));
                    gmCallScript::End();
                }
                GameObject* scraper = LookUpHandle(barnacle->m_scraper);
                if (scraper != 0) {
                    IScript* script = scraper->m_script;
                    if (script != 0 && gmCallScript::BeginObject("OnBarnacleMissBucket", &script->m_table,
                                                                 script->GetUserObject(), true)) {
                        gmCallScript::Thread()->m_user = (int)scraper;
                        //! @bug: passes the barnacle twice where the player's script takes
                        //! (barnacle, bucket). Nothing uses this: the script reads neither.
                        AddObjectParam(GetObject(barnacle->m_object));
#if FIX_BUGS
                        AddObjectParam(GetObject(m_rig.m_bucketObject));
#else
                        AddObjectParam(GetObject(barnacle->m_object));
#endif
                        gmCallScript::End();
                    }
                }
            }
            i--;
        } else if (object != 0) {
            RenderMatrix matrix = GetRenderMatrix(object);
            float progress = barnacle->m_time / 1.5f;
            Vector3 position = barnacle->m_start * (1.0f - progress);
            if (barnacle->m_isCaught) {
                GameObject* bucket = GetObject(m_rig.m_bucketObject);
                if (bucket != 0) {
                    barnacle->m_target = PositionOf(bucket);
                    barnacle->m_target.y += 0.2f;
                }
            } else {
                barnacle->m_target = barnacle->m_missTarget;
                TransformPoint(&barnacle->m_target, barnacle->m_target, IComponent::m_owner->m_frame->modelling);
            }
            position += barnacle->m_target * progress;
            float height = 4.0f * (float)sin(3.1415927f * progress);
            position.y += height;
            barnacle->m_angle += barnacle->m_spinSpeed * a_dt;
            if (barnacle->m_angle > 6.29f) {
                barnacle->m_angle -= 6.29f;
            }
            SetRotationX(matrix, barnacle->m_angle);
            TransformRemoveScale(reinterpret_cast<Transform*>(&matrix), 0);
            Vector3 scale(1.0f, 1.0f, 1.0f);
            scale *= barnacle->m_endScale * progress + (1.0f - progress);
            ScaleAxes(matrix.m_matrix, scale);
            SetMatrixPos(matrix.m_matrix, position);
            RwMatrixOptimize(&matrix.m_matrix, 0);
            PlaceObject(object, &matrix.m_matrix);
        }
    }
}

static inline IScript* GetScript(GameObject* a_object) {
    return a_object->m_script;
}

// 0x800ED598
void IThink_BB_Plank::Scrape(const Vector3* a_position, GameObject* a_scraper, float a_radius, float a_scrapePower) {
    for (unsigned int i = 0; i < m_hullBarnacles.m_size; i++) {
        BB_Barnacle* barnacle = m_hullBarnacles.m_data[i];
        GameObject* object = LookUpHandle(barnacle->m_object);
        if (object != 0) {
            Vector3 offset;
            GetWorldPosition(&offset, object);
            offset -= *a_position;
            offset.z = 0.0f;
            float reach = m_rig.m_barnacleRadius * barnacle->m_reachScale + a_radius;
            float distance = sqrtf(offset.x * offset.x + offset.y * offset.y + offset.z * offset.z);
            if (distance <= reach) {
                IScript* barnacleScript = GetScript(object);
                IScript* plankScript = GetScript(IComponent::m_owner);
                if (barnacleScript != 0 && plankScript != 0) {
                    if (gmCallScript::BeginObject("OnScrape", &barnacleScript->m_table,
                                                  barnacleScript->GetUserObject(), true)) {
                        gmCallScript::Thread()->m_user = (int)object;
                        gmCallScript::AddParamUser(plankScript->GetUserObject());
                        gmCallScript::AddParamFloat(a_scrapePower);
                        if (a_scraper->m_script != 0) {
                            gmCallScript::AddParamUser(a_scraper->m_script->GetUserObject());
                        } else {
                            gmCallScript::AddParamNull();
                        }
                        gmCallScript::End();
                    }
                }
            }
        }
    }
}

// 0x800EDAF0
void IThink_BB_Plank::FindBarnaclesInReach(float a_low, float a_high) {
    Matrix toPlank = m_matrix.m_matrix;
    MatrixInvert(&toPlank);
    m_barnaclesBelow = 0;
    m_barnaclesAbove = 0;
    m_barnaclesInReach.Resize(0);
    for (unsigned int i = 0; i < m_hullBarnacles.m_size; i++) {
        GameObject* object = GetObject(m_hullBarnacles.m_data[i]->m_object);
        if (object != 0) {
            Vector3 position;
            GetWorldPosition(&position, object);
            float height = toPlank.pos.y + (position.z * toPlank.at.y +
                                            (position.x * toPlank.right.y + position.y * toPlank.up.y));
            if (height < a_low) {
                m_barnaclesBelow++;
            } else if (height > a_high) {
                m_barnaclesAbove++;
            } else {
                Append(m_barnaclesInReach, object);
            }
        }
    }
}

// 0x800EDD5C
bool IThink_BB_Plank::IsBarnacleInReach(GameObject* a_barnacle, float a_low, float a_high) {
    Matrix toPlank = m_matrix.m_matrix;
    MatrixInvert(&toPlank);
    Vector3 position;
    GetWorldPosition(&position, a_barnacle);
    float height = toPlank.pos.y + (position.z * toPlank.at.y +
                                    (position.x * toPlank.right.y + position.y * toPlank.up.y));
    if (height < a_low) {
        return false;
    }
    return !(height > a_high);
}

// 0x800EDEEC
// Forgets a sound that has stopped
static void BB_OnPlankSoundDone(SoundInstance* a_sound, void* a_data, int a_event) {
    IThink_BB_Plank* plank = static_cast<IThink_BB_Plank*>(a_data);
    if (a_event == SOUND_STOPPED && plank != 0) {
        if (a_sound == plank->m_sounds.m_leftPulley) {
            plank->m_sounds.m_leftPulley = 0;
        }
        if (a_sound == plank->m_sounds.m_leftUp) {
            plank->m_sounds.m_leftUp = 0;
        }
        if (a_sound == plank->m_sounds.m_leftDown) {
            plank->m_sounds.m_leftDown = 0;
        }
        if (a_sound == plank->m_sounds.m_rightPulley) {
            plank->m_sounds.m_rightPulley = 0;
        }
        if (a_sound == plank->m_sounds.m_rightUp) {
            plank->m_sounds.m_rightUp = 0;
        }
        if (a_sound == plank->m_sounds.m_rightDown) {
            plank->m_sounds.m_rightDown = 0;
        }
        if (a_sound == plank->m_sounds.m_slide) {
            plank->m_sounds.m_slide = 0;
        }
    }
}

// 0x800EDF8C
void IThink_BB_Plank::UpdateSounds() {
    GameObject* owner = IComponent::m_owner;
    if (m_sounds.m_leftPull != m_sounds.m_leftLevel) {
        m_sounds.m_leftLevel *= 0.9f;
        m_sounds.m_leftLevel += 0.1f * m_sounds.m_leftPull;
        m_sounds.m_leftPull = 0.0f;
        float level = fabsf(m_sounds.m_leftLevel);
        if (level > 0.05f) {
            if (m_sounds.m_leftPulley == 0) {
                char name[64];
                sprintf(name, "%spulley", m_sounds.m_leftPrefix.m_chars);
                m_sounds.m_leftPulley = GetSoundPart()->Play(name, false, 0.0f);
                SetDoneCallback(m_sounds.m_leftPulley, this);
            }
            if (m_sounds.m_leftPulley != 0) {
                m_sounds.m_leftPulley->SetVolume(level);
            }
            if (m_sounds.m_leftLevel < 0.0f) {
                if (m_sounds.m_leftUp == 0) {
                    m_sounds.m_leftUp = GetSoundPart()->Play("plat_up01", false, 0.0f);
                    SetDoneCallback(m_sounds.m_leftUp, this);
                }
                if (m_sounds.m_leftUp != 0) {
                    m_sounds.m_leftUp->SetVolume(level);
                }
                if (m_sounds.m_leftDown != 0) {
                    m_sounds.m_leftDown->Stop(0.1f, false);
                    m_sounds.m_leftDown = 0;
                }
            } else {
                if (m_sounds.m_leftDown == 0) {
                    m_sounds.m_leftDown = GetSoundPart()->Play("plat_down01", false, 0.0f);
                    SetDoneCallback(m_sounds.m_leftDown, this);
                }
                if (m_sounds.m_leftDown != 0) {
                    m_sounds.m_leftDown->SetVolume(level);
                }
                if (m_sounds.m_leftUp != 0) {
                    m_sounds.m_leftUp->Stop(0.1f, false);
                    m_sounds.m_leftUp = 0;
                }
            }
        } else {
            m_sounds.m_leftLevel = m_sounds.m_leftPull;
            if (m_sounds.m_leftPulley != 0) {
                m_sounds.m_leftPulley->Stop(0.1f, false);
                m_sounds.m_leftPulley = 0;
            }
            if (m_sounds.m_leftUp != 0) {
                m_sounds.m_leftUp->Stop(0.1f, false);
                m_sounds.m_leftUp = 0;
            }
            if (m_sounds.m_leftDown != 0) {
                m_sounds.m_leftDown->Stop(0.1f, false);
                m_sounds.m_leftDown = 0;
            }
        }
    }
    if (m_sounds.m_rightPull != m_sounds.m_rightLevel) {
        m_sounds.m_rightLevel *= 0.9f;
        m_sounds.m_rightLevel += 0.1f * m_sounds.m_rightPull;
        m_sounds.m_rightPull = 0.0f;
        float level = fabsf(m_sounds.m_rightLevel);
        if (level > 0.05f) {
            if (m_sounds.m_rightPulley == 0) {
                char name[64];
                sprintf(name, "%spulley", m_sounds.m_rightPrefix.m_chars);
                m_sounds.m_rightPulley = GetSoundPart()->Play(name, false, 0.0f);
                SetDoneCallback(m_sounds.m_rightPulley, this);
            }
            if (m_sounds.m_rightPulley != 0) {
                m_sounds.m_rightPulley->SetVolume(level);
            }
            if (m_sounds.m_rightLevel < 0.0f) {
                if (m_sounds.m_rightUp == 0) {
                    m_sounds.m_rightUp = GetSoundPart()->Play("plat_up02", false, 0.0f);
                    SetDoneCallback(m_sounds.m_rightUp, this);
                }
                if (m_sounds.m_rightUp != 0) {
                    m_sounds.m_rightUp->SetVolume(level);
                }
                if (m_sounds.m_rightDown != 0) {
                    m_sounds.m_rightDown->Stop(0.1f, false);
                    m_sounds.m_rightDown = 0;
                }
            } else {
                if (m_sounds.m_rightDown == 0) {
                    m_sounds.m_rightDown = GetSoundPart()->Play("plat_down02", false, 0.0f);
                    SetDoneCallback(m_sounds.m_rightDown, this);
                }
                if (m_sounds.m_rightDown != 0) {
                    m_sounds.m_rightDown->SetVolume(level);
                }
                if (m_sounds.m_rightUp != 0) {
                    m_sounds.m_rightUp->Stop(0.1f, false);
                    m_sounds.m_rightUp = 0;
                }
            }
        } else {
            m_sounds.m_rightLevel = m_sounds.m_rightPull;
            if (m_sounds.m_rightPulley != 0) {
                m_sounds.m_rightPulley->Stop(0.1f, false);
                m_sounds.m_rightPulley = 0;
            }
            if (m_sounds.m_rightUp != 0) {
                m_sounds.m_rightUp->Stop(0.1f, false);
                m_sounds.m_rightUp = 0;
            }
            if (m_sounds.m_rightDown != 0) {
                m_sounds.m_rightDown->Stop(0.1f, false);
                m_sounds.m_rightDown = 0;
            }
        }
    }
    float speed = fabsf(m_bucket.m_speed);
    if (speed > 0.05f) {
        if (speed > 1.0f) {
            speed = 1.0f;
        }
        if (m_sounds.m_slide == 0) {
            m_sounds.m_slide = GetSoundPart()->Play("bucket_slide", false, 0.0f);
            SetDoneCallback(m_sounds.m_slide, this);
        }
        if (m_sounds.m_slide != 0) {
            m_sounds.m_slide->SetVolume(speed);
        }
    } else if (m_sounds.m_slide != 0) {
        m_sounds.m_slide->Stop(0.1f, false);
    }
}

// a_object's think part (NULL if it isn't the plank's object)
static inline IThink_BB_Plank* GetPlank(GameObject* a_object) {
    if (a_object == 0) {
        return 0;
    }
    if (a_object->GetType() != GOT_BB_PLANK) {
        return 0;
    }
    return static_cast<IThink_BB_Plank*>(a_object->m_think);
}

// Named after their script functions (real); the gmf prefix is made up

// 0x800EE594
// BlisteringBarnacles_RegisterBarnacle(barnacle, reachScale = 1): it's on the wall
int gmfBlisteringBarnacles_RegisterBarnacle(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GameObject* self = (GameObject*)a_thread->ThisUser_NoChecks();
    IThink_BB_Plank* plank = GetPlank(self);
    if (plank == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_USER_PARAM(GameObject*, GM_GAMEOBJECT, barnacle, 0);
    if (barnacle != 0) {
        BB_Barnacle* entry = new BB_Barnacle;
        entry->m_object = barnacle;
        entry->m_reachScale = a_thread->ParamFloat(1, 1.0f);
        plank->m_hullBarnacles.Add(entry);
    }
    return GM_OK;
}

// 0x800EE7A0
// BlisteringBarnacles_UnregisterBarnacle(barnacle)
int gmfBlisteringBarnacles_UnregisterBarnacle(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GameObject* self = (GameObject*)a_thread->ThisUser_NoChecks();
    IThink_BB_Plank* plank = GetPlank(self);
    if (plank == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_USER_PARAM(GameObject*, GM_GAMEOBJECT, barnacle, 0);
    for (unsigned int i = 0; i < plank->m_hullBarnacles.m_size; i++) {
        BB_Barnacle* entry = plank->m_hullBarnacles.m_data[i];
        if (GetObject(entry->m_object) == barnacle) {
            plank->m_hullBarnacles.RemoveAt(i);
            delete entry;
            break;
        }
    }
    return GM_OK;
}

// 0x800EE91C
// BlisteringBarnacles_GotBarnacle(object, scraper, template, points = 1, size = 1): a barnacle
// flies from the object to the bucket; returns it
int gmfBlisteringBarnacles_GotBarnacle(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    GameObject* self = (GameObject*)a_thread->ThisUser_NoChecks();
    IThink_BB_Plank* plank = GetPlank(self);
    if (plank == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_USER_PARAM(GameObject*, GM_GAMEOBJECT, object, 0);
    GM_CHECK_USER_PARAM(GameObject*, GM_GAMEOBJECT, scraper, 1);
    const char* name = a_thread->ParamString(2, plank->m_rig.m_barnacleName);
    int points = a_thread->ParamInt(3, 1);
    float endScale = a_thread->ParamFloat(4, 1.0f);
    if (object != 0) {
        RenderMatrix matrix = GetRenderMatrix(object);
        IHierarchy* node = object->m_hierarchy;
        if (node != 0 && node->GetParent() != 0) {
            Matrix parentMatrix = node->GetParent()->GetOwner()->GetMatrix();
            Vector3 position(matrix.m_matrix.pos);
            position += parentMatrix.pos;
            SetMatrixPos(matrix.m_matrix, position);
        }
        BB_Barnacle* entry = plank->CreateBarnacle(&matrix, IThink_BB_Plank::BARNACLE_FLYING, name, scraper);
        if (entry != 0) {
            entry->m_points = points;
            entry->m_endScale = endScale;
            entry->m_spinSpeed = RandRange(2.0f, 4.0f);
            if (fabsf(plank->m_bucket.m_speed) > plank->m_bucket.m_maxCatchSpeed) {
                entry->m_isCaught = false;
                Matrix toPlank = plank->IComponent::m_owner->GetMatrix();
                MatrixInvert(&toPlank);
                entry->m_missTarget = entry->m_target;
                TransformPoint(&entry->m_missTarget, entry->m_missTarget, toPlank);
            }
            GameObject* barnacle = GetObject(entry->m_object);
            if (barnacle != 0 && barnacle->m_script != 0) {
                a_thread->PushUser(barnacle->m_script->GetUserObject());
            }
        }
    }
    return GM_OK;
}

gmFunctionEntry s_blisteringBarnaclesLib[] = {
    {"BlisteringBarnacles_RegisterBarnacle", gmfBlisteringBarnacles_RegisterBarnacle},
    {"BlisteringBarnacles_UnregisterBarnacle", gmfBlisteringBarnacles_UnregisterBarnacle},
    {"BlisteringBarnacles_GotBarnacle", gmfBlisteringBarnacles_GotBarnacle},
};

// 0x800EEE68
void BindBlisteringBarnaclesLib(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_blisteringBarnaclesLib, ARRAY_SIZE(s_blisteringBarnaclesLib));
}
