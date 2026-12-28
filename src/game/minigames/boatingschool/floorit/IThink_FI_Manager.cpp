// Floor It: The race manager's think part: it follows the racers along the track's nodes, counts
// laps, works out places, guides the computer's cars and has the manager's script functions.
// The file name is made up (the original's isn't known). The FI_Manager_ script functions' names are
// real; the rest are made up.

#include "game/minigames/boatingschool/floorit/IThink_FI_Manager.h"
#include "game/minigames/boatingschool/floorit/IThink_FI_Car.h"
#include "engine/EngineTypes.h"
#include "engine/physics/Transform.h"
#include "engine/objects/GameObject.h"
#include "game/camera/CameraTrack.h"
#include "game/players/StartPosition.h"  // unused here, but the object has its -1 constant
#include "engine/world/World.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/math/MatrixUtil.h"
#include "engine/memory/EngineHeap.h"
#include "engine/macros.h"
#include "game/system/GameObjectType.h"
#include "gmCallScript.h"

inline Vector3::Vector3() {}

static inline IThink_FI_Car* GetCar(GameObject* object) {
    return static_cast<IThink_FI_Car*>(object->m_think);
}

// Moves an object to a node, keeping its height
static inline void PlaceAt(GameObject* object, GameObject* node) {
    float height = object->GetMatrix().pos.y;
    Matrix matrix = node->m_frame->modelling;
    Vector3& position = reinterpret_cast<Vector3&>(matrix.pos);
    position = Vector3(position.x, height, position.z);
    matrix.flags &= ~MATRIX_IDENTITY;
    RwFrameTransform(object->m_frame, &matrix, 0);
}

// The think part of the object a script function was called on (NULL if it isn't the manager)
static inline IThink_FI_Manager* GetThisManager(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object == 0) {
        return 0;
    }
    if (object->GetType() != GOT_FI_MANAGER) {
        return 0;
    }
    return static_cast<IThink_FI_Manager*>(object->m_think);
}

// Zero stays zero
static inline void MakeUnitVector(Vector3* vector) {
    float length = vector->Magnitude();
    if (length == 0.0f) {
        vector->x = vector->y = vector->z = 0.0f;
    } else {
        *vector *= 1.0f / length;
    }
}

static inline Vector3 Normalized(Vector3 vector) {
    MakeUnitVector(&vector);
    return vector;
}

static inline const Matrix& AsMatrix(const Transform& transform) {
    return reinterpret_cast<const Matrix&>(transform);
}

// Adds a node at the end, copying its matrix in one piece
static inline void AddNode(Array<Transform>& nodes, const Matrix& matrix) {
    if (nodes.m_size >= nodes.m_capacity) {
        nodes.Reserve(nodes.m_size + 1, false);
    }
    reinterpret_cast<MatrixData&>(nodes.m_data[nodes.m_size++]) = reinterpret_cast<const MatrixData&>(matrix);
}

// Wraps an index into a ring of a_count
static inline void WrapIndex(int& a_index, int a_count) {
    a_index %= a_count;
    if (a_index < 0) {
        a_index = a_count - labs(a_index);
    }
}

// How far a position is past a node, along its forward axis
static inline float GetDistancePast(const Matrix& node, const Vector3& position) {
    float offsetX = position.x - node.pos.x;
    float offsetY = position.y - node.pos.y;
    float offsetZ = position.z - node.pos.z;
    return node.at.x * offsetX + node.at.y * offsetY + node.at.z * offsetZ;
}

static inline bool IsPast(const Matrix& node, Vector3 position) {
    position.x -= node.pos.x;
    position.y -= node.pos.y;
    position.z -= node.pos.z;
    return node.at.x * position.x + node.at.y * position.y + node.at.z * position.z > 0.0f;
}

// 0x80210378
IThink_FI_Manager::~IThink_FI_Manager() {
}

// Inline in the factory
inline IThink_FI_Manager::IThink_FI_Manager() : IThink(0, UPDATE_IN_SHOWN_ZONE, 0), m_wrongWayDelay(2.0f) {
    m_racerCount = 0;
    m_lapCount = 10;
    m_finishedCount = 0;
}

// 0x802103FC
IThink_FI_Manager* CreateIThink_FI_Manager(GameObject* a_object, IThink_FI_ManagerData* a_data) {
    IThink_FI_Manager* manager = (IThink_FI_Manager*)MemAlloc(sizeof(IThink_FI_Manager), 0);
    new (manager) IThink_FI_Manager;
    manager->SetOwner(a_object);
    manager->m_wrongWayDelay = a_data->m_wrongWayDelay;
    BindFIManagerLib(g_scriptMachine);
    return manager;
}

// 0x802104F4
void IThink_FI_Manager::Release() {
    this->~IThink_FI_Manager();
    MemFree(this);
}

// 0x80210538
bool IThink_FI_Manager::Activate() {
    return true;
}

// 0x80210540
void IThink_FI_Manager::AddRacer(const GameObjectHandle& a_object) {
    if (m_racerCount >= ARRAY_SIZE(m_racers)) {
        return;
    }
    m_racers[m_racerCount].m_object = a_object;
    m_racerCount++;
}

// 0x8021056C
GameObject* IThink_FI_Manager::GetRacer(int a_index) {
    if (a_index >= 0 && a_index < m_racerCount) {
        return GetObject(m_racers[a_index].m_object);
    }
    return 0;
}

// 0x802105C8
void IThink_FI_Manager::Update(float a_dt) {
    UpdateRacers(a_dt);
    UpdatePlaces();
}

// 0x802105FC
// The nodes are the objects DUM_<track>_Node_<n>. Racers go to DUM_<track>_Start_<n> in the order
// of their race times; a heavy one goes to start place 4.
void IThink_FI_Manager::SetTrack(const char* a_track) {
    m_nodes.Clear();
    World* world = GetOwnerObject()->m_world;
    int i;
    if (world != 0) {
        for (i = 0;; i++) {
            char name[32];
            sprintf(name, "DUM_%s_Node_%d", a_track, i);
            GameObject* node = world->FindObject(name);
            if (node == 0) {
                break;
            }
            Matrix matrix = node->m_frame->modelling;
            TransformRemoveScale(reinterpret_cast<Transform*>(&matrix), 0);
            AddNode(m_nodes, matrix);
        }
    }
    for (int j = 0; j < m_racerCount; j++) {
        m_racers[j].m_isPlaced = false;
    }
    for (int start = 0; start < 4; start++) {
        int fastest = -1;
        float bestTime = 10000.0f;
        for (i = 0; i < m_racerCount; i++) {
            if (!m_racers[i].m_isPlaced) {
                GameObject* object = GetObject(m_racers[i].m_object);
                if (object != 0 && GetCar(object)->m_isHeavy == 0 && m_racers[i].m_raceTime < bestTime) {
                    bestTime = m_racers[i].m_raceTime;
                    fastest = i;
                }
            }
        }
        if (fastest >= 0) {
            m_racers[fastest].m_isPlaced = true;
            GameObject* object = GetObject(m_racers[fastest].m_object);
            if (object != 0) {
                IThink_FI_Car* car = static_cast<IThink_FI_Car*>(object->m_think);
                char name[32];
                sprintf(name, "DUM_%s_Start_%d", a_track, start);
                GameObject* node = world->FindObject(name);
                if (node != 0) {
                    PlaceAt(object, node);
                    car->ResetMotion();
                }
            }
        }
    }
    for (i = 0; i < m_racerCount; i++) {
        GameObject* object = GetObject(m_racers[i].m_object);
        if (object != 0) {
            IThink_FI_Car* car = static_cast<IThink_FI_Car*>(object->m_think);
            if (car->m_isHeavy != 0) {
                char name[32];
                sprintf(name, "DUM_%s_Start_4", a_track);
                GameObject* node = world->FindObject(name);
                if (node != 0) {
                    PlaceAt(object, node);
                    car->ResetMotion();
                    break;
                }
            }
        }
    }
    for (i = 0; i < m_racerCount; i++) {
        m_racers[i].m_lap = -1;
        m_racers[i].m_bestLap = 0;
        m_racers[i].m_nextNode = 0;
        m_racers[i].m_direction = 1;
        m_racers[i].m_raceTime = 0.0f;
        m_racers[i].m_distance = 0.0f;
        m_racers[i].m_place = 0;
        m_racers[i].m_wrongWayTime = 0.0f;
    }
    m_finishedCount = 0;
}

// 0x80210BCC
// Moves each racer's next node on or back, counts its laps, and tells the script when it finishes
// or goes the wrong way
void IThink_FI_Manager::UpdateRacers(float a_dt) {
    if (m_nodes.m_size <= 1) {
        return;
    }
    for (int i = 0; i < m_racerCount; i++) {
        FI_Racer& racer = m_racers[i];
        if (racer.m_lap < m_lapCount) {
            racer.m_raceTime += a_dt;
        }
        int next = racer.m_nextNode;
        int prev = racer.m_nextNode - 1;
        WrapIndex(next, m_nodes.m_size);
        WrapIndex(prev, m_nodes.m_size);
        Matrix nextNode;
        nextNode = AsMatrix(m_nodes.m_data[next]);
        Matrix prevNode;
        prevNode = AsMatrix(m_nodes.m_data[prev]);
        Vector3 position(0.0f, 0.0f, 0.0f);
        GameObject* object = GetObject(racer.m_object);
        if (object != 0) {
            position = object->m_frame->modelling.pos;
        }
        if (IsPast(AsMatrix(m_nodes.m_data[next]), position)) {
            racer.m_nextNode++;
            if (prev >= static_cast<int>(m_nodes.m_size) - 1) {
                racer.m_nextNode = 1;
                racer.m_sideOffset = RandRange(-1.5f, 1.5f);
                if (object != 0 && GetCar(object)->m_isHeavy != 0) {
                    racer.m_sideOffset = 0.0f;
                }
                if (racer.m_direction > 0 && racer.m_lap < m_lapCount) {
                    racer.m_lap++;
                    if (racer.m_lap > racer.m_bestLap) {
                        racer.m_bestLap = racer.m_lap;
                        if (object != 0) {
                            GetCar(object)->OnNewLap();
                        }
                    }
                    if (racer.m_lap < m_lapCount) {
                        CallScriptWithInt("OnLapChange", GetObject(racer.m_object), racer.m_lap + 1);
                    } else {
                        CallScriptWithFloat("OnRaceComplete", GetObject(racer.m_object), racer.m_raceTime);
                        m_finishedCount++;
                        racer.m_place = m_finishedCount;
                    }
                }
                racer.m_direction = 1;
            }
        } else if (!IsPast(AsMatrix(m_nodes.m_data[prev]), position)) {
            racer.m_nextNode--;
            if (prev == 0) {
                racer.m_direction = -1;
                racer.m_nextNode = 0;
            }
        } else if (object != 0) {
            Vector3 trackDirection(nextNode.pos);
            trackDirection -= AsVector3(prevNode.pos);
            MakeUnitVector(&trackDirection);
            if (Dot(AsVector3(object->m_frame->modelling.at), trackDirection) < 0.0f) {
                float previousTime = racer.m_wrongWayTime;
                racer.m_wrongWayTime += a_dt;
                if (previousTime <= m_wrongWayDelay && racer.m_wrongWayTime > m_wrongWayDelay) {
                    CallScript("OnWrongWay", GetObject(racer.m_object));
                }
            } else {
                if (racer.m_wrongWayTime >= m_wrongWayDelay) {
                    CallScript("OnRightWay", GetObject(racer.m_object));
                }
                racer.m_wrongWayTime = 0.0f;
            }
        }
    }
}

// 0x80211300
void IThink_FI_Manager::UpdatePlaces() {
    if (m_nodes.m_size <= 1) {
        return;
    }
    bool changed[16];
    bool anyChanged = false;
    for (int i = 0; i < m_racerCount; i++) {
        changed[i] = false;
        FI_Racer& racer = m_racers[i];
        GameObject* object = GetObject(racer.m_object);
        if (object != 0 && racer.m_lap < m_lapCount) {
            int next = racer.m_nextNode;
            int prev = racer.m_nextNode - 1;
            WrapIndex(next, m_nodes.m_size);
            WrapIndex(prev, m_nodes.m_size);
            if (racer.m_lap < 0) {
                racer.m_distance = 0.0f;
            } else if (racer.m_direction < 0) {
                racer.m_distance = static_cast<float>(racer.m_lap) * m_nodes.m_size;
            } else {
                racer.m_distance = static_cast<float>(racer.m_lap) * m_nodes.m_size + static_cast<float>(prev);
                Matrix nextNode = AsMatrix(m_nodes.m_data[next]);
                Matrix prevNode = AsMatrix(m_nodes.m_data[prev]);
                Vector3 position(object->m_frame->modelling.pos);
                float past = GetDistancePast(prevNode, position);
                float remaining = -1.0f * GetDistancePast(nextNode, position);
                racer.m_distance += past / (past + remaining);
            }
        } else {
            float raceDistance = static_cast<float>(m_lapCount) * m_nodes.m_size;
            racer.m_distance = raceDistance * (5.0f - racer.m_place) + raceDistance;
        }
    }
    for (int i = 0; i < m_racerCount; i++) {
        if (m_racers[i].m_lap < m_lapCount) {
            int place = 1;
            for (int j = 0; j < m_racerCount; j++) {
                if (i != j) {
                    if (fabsf(m_racers[j].m_distance - m_racers[i].m_distance) < 1e-6f) {
                        if (i > j) {
                            place++;
                        }
                    } else if (m_racers[j].m_distance > m_racers[i].m_distance) {
                        place++;
                    }
                }
            }
            if (place != m_racers[i].m_place) {
                m_racers[i].m_place = place;
                anyChanged = true;
                changed[i] = true;
            }
        }
    }
    if (anyChanged) {
        for (int i = 0; i < m_racerCount; i++) {
            if (changed[i]) {
                GameObject* object = GetObject(m_racers[i].m_object);
                if (object != 0) {
                    printf("%s is in position %d\n", object->m_name.m_chars, m_racers[i].m_place);
                    CallScriptWithInt("OnChangePosition", object, m_racers[i].m_place);
                }
            }
        }
    }
}

static inline void GetRight(Vector3* out, Matrix& node) {
    out->x = node.right.x;
    out->y = node.right.y;
    out->z = node.right.z;
}

// 0x80211860
// Along the stretch of the racer's line it's on, turning into the next one the further it gets
bool IThink_FI_Manager::GetSteering(GameObject* a_object, Vector3* a_direction, float* a_side) {
    if (m_nodes.m_size > 1) {
#if AVOID_UB
        bool isRacing = false;  // if not, a_direction and a_side stay unset
#endif
        for (int i = 0; i < m_racerCount; i++) {
            FI_Racer& racer = m_racers[i];
            if (a_object == GetObject(racer.m_object)) {
                int next = racer.m_nextNode;
                int prev = racer.m_nextNode - 1;
                WrapIndex(next, m_nodes.m_size);
                WrapIndex(prev, m_nodes.m_size);
                Matrix nextNode = AsMatrix(m_nodes.m_data[next]);
                Matrix prevNode = AsMatrix(m_nodes.m_data[prev]);
                Vector3 position(a_object->m_frame->modelling.pos);
                Vector3 to(nextNode.pos);
                Vector3 from(prevNode.pos);
                Vector3 right;
                GetRight(&right, nextNode);
                to += right * racer.m_sideOffset;
                GetRight(&right, prevNode);
                from += right * racer.m_sideOffset;
                *a_direction = to - from;
                MakeUnitVector(a_direction);
                position -= from;
                Vector3 along(*a_direction);
                Vector3 across = Cross(along, Vector3(0.0f, 1.0f, 0.0f));
                *a_side = Dot(across, position);
                float fraction = Dot(*a_direction, position) / Length(to - from);
                int afterNext = racer.m_nextNode + 1;
                WrapIndex(afterNext, m_nodes.m_size);
                Matrix afterNextNode = AsMatrix(m_nodes.m_data[afterNext]);
                from = nextNode.pos;
                to = afterNextNode.pos;
                GetRight(&right, nextNode);
                from += right * racer.m_sideOffset;
                GetRight(&right, afterNextNode);
                to += right * racer.m_sideOffset;
                to = Normalized(to - from);
                *a_direction *= 1.0f - fraction;
                *a_direction += to * fraction;
#if AVOID_UB
                isRacing = true;
#endif
            }
        }
#if AVOID_UB
        return isRacing;
#else
        return true;
#endif
    }
    return false;
}

// 0x8021201C
void IThink_FI_Manager::CallScript(const char* a_name, GameObject* a_racer) {
    IScript* racerScript = a_racer->m_script;
    IScript* script = GetOwnerObject()->m_script;
    if (script != 0 &&
        gmCallScript::BeginObject(a_name, &script->m_table, script->GetUserObject(), true)) {
        gmCallScript::Thread()->m_user = (int)GetOwnerObject();
        if (racerScript != 0) {
            gmCallScript::AddParamUser(racerScript->GetUserObject());
        } else {
            gmCallScript::AddParamNull();
        }
        gmCallScript::End();
    }
}

// 0x802122DC
void IThink_FI_Manager::CallScriptWithInt(const char* a_name, GameObject* a_racer, int a_value) {
    IScript* racerScript = a_racer->m_script;
    IScript* script = GetOwnerObject()->m_script;
    if (script != 0 &&
        gmCallScript::BeginObject(a_name, &script->m_table, script->GetUserObject(), true)) {
        gmCallScript::Thread()->m_user = (int)GetOwnerObject();
        if (racerScript != 0) {
            gmCallScript::AddParamUser(racerScript->GetUserObject());
        } else {
            gmCallScript::AddParamNull();
        }
        gmCallScript::AddParamInt(a_value);
        gmCallScript::End();
    }
}

// 0x802125DC
void IThink_FI_Manager::CallScriptWithFloat(const char* a_name, GameObject* a_racer, float a_value) {
    IScript* racerScript = a_racer->m_script;
    IScript* script = GetOwnerObject()->m_script;
    if (script != 0 &&
        gmCallScript::BeginObject(a_name, &script->m_table, script->GetUserObject(), true)) {
        gmCallScript::Thread()->m_user = (int)GetOwnerObject();
        if (racerScript != 0) {
            gmCallScript::AddParamUser(racerScript->GetUserObject());
        } else {
            gmCallScript::AddParamNull();
        }
        gmCallScript::AddParamFloat(a_value);
        gmCallScript::End();
    }
}

// The script functions, named after their script names (real); the gmf prefix is made up

// 0x802128E4
// FI_Manager_SetTrack(name, laps)
static int gmfFI_Manager_SetTrack(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    IThink_FI_Manager* manager = GetThisManager(a_thread);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_STRING_PARAM(track, 0);
    GM_CHECK_INT_PARAM(laps, 1);
    manager->m_lapCount = laps;
    manager->SetTrack(track);
    return GM_OK;
}

// 0x802129DC
// FI_Manager_GetPosition(object)
static int gmfFI_Manager_GetPosition(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    IThink_FI_Manager* manager = GetThisManager(a_thread);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_USER_PARAM(GameObject*, GM_GAMEOBJECT, racer, 0);
    for (int i = 0; i < manager->m_racerCount; i++) {
        if (racer == GetObject(manager->m_racers[i].m_object)) {
            a_thread->PushInt(manager->m_racers[i].m_place);
        }
    }
    return GM_OK;
}

// 0x80212B48
// FI_Manager_GetRaceDistance(object)
static int gmfFI_Manager_GetRaceDistance(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    IThink_FI_Manager* manager = GetThisManager(a_thread);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_USER_PARAM(GameObject*, GM_GAMEOBJECT, racer, 0);
    for (int i = 0; i < manager->m_racerCount; i++) {
        if (racer == GetObject(manager->m_racers[i].m_object)) {
            a_thread->PushFloat(manager->m_racers[i].m_distance);
        }
    }
    return GM_OK;
}

static gmFunctionEntry s_FI_ManagerLib[] = {
    { "FI_Manager_SetTrack", gmfFI_Manager_SetTrack },
    { "FI_Manager_GetPosition", gmfFI_Manager_GetPosition },
    { "FI_Manager_GetRaceDistance", gmfFI_Manager_GetRaceDistance },
};

// 0x80212CB4
void BindFIManagerLib(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_FI_ManagerLib, ARRAY_SIZE(s_FI_ManagerLib));
}
