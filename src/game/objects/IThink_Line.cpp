// The file name is made up (the original's isn't known).
// Line and IThink_Line: a rope held at two objects' positions (found by name), kept inside a box,
// with a mesh drawn through it. The names are made up; unknown things keep their address names.
#include "game/objects/IThink_Line.h"
#include "game/players/PlayerObject.h"
#include "engine/objects/parts/Module.h"
#include "engine/animation/AnimControllerEntry.h"
#include "engine/objects/parts/IRenderPart.h"
#include "engine/math/Vector3Normalize.h"
#include "engine/memory/EngineHeap.h"
#include "engine/files/ResourceSystem.h"
#include "engine/world/World.h"
#include <math.h>
#include <new>

inline Vector3::Vector3() {}

extern "C" {
RwMatrixTag* RwFrameGetLTM(RwFrame* frame);
}

static inline void CopyFramePosition(GameObject* a_object, Vector3* a_position) {
    RwV3d* position = &RwFrameGetLTM(a_object->m_frame)->pos;
    a_position->x = position->x;
    a_position->y = position->y;
    a_position->z = position->z;
}

template <class T>
static inline float& GetAxis(T& a_vector, int a_axis) {
#if AVOID_UB
    // x, y and z are separate members, not an array to index
    return a_axis == 0 ? a_vector.x : a_axis == 1 ? a_vector.y : a_vector.z;
#else
    float* components = &a_vector.x;
    return components[a_axis];
#endif
}

// 0x800B768C
// Without an end object the rope hangs from the start along the force. It's stepped 10 times to
// let it settle
bool IThink_Line::Activate() {
    Line* line = static_cast<Line*>(IComponent::m_owner);
    GameObject* startObject = GetObject(line->m_startObject);
    GameObject* endObject = GetObject(line->m_endObject);
    Vector3 start;
    Vector3 end;
    start.x = start.y = start.z = 0.0f;
    end.x = end.y = end.z = 0.0f;
    if (startObject != 0) {
        CopyFramePosition(startObject, &start);
    }
    if (endObject != 0) {
        CopyFramePosition(endObject, &end);
    } else if (startObject != 0) {
        Vector3 direction = m_force;
        Normalize(direction);
        end = start + direction * (m_linkLength * (float)Rope::m_points.m_size);
    }
    Reset(&start, &end);
    for (int i = 0; i < 10; i++) {
        Update(0.05f);
    }
    return true;
}

// 0x800B7948
void IThink_Line::Update(float a_dt) {
    if (m_stepOnDraw != 0) {
        m_pendingDt = a_dt;
        return;
    }
    StepRope();
}

// 0x800B797C
void IThink_Line::StepPending() {
    if (m_pendingDt > 0.0f) {
        StepRope();
        m_pendingDt = 0.0f;
    }
}

// 0x800B79C0
void IThink_Line::SetLimit(int a_axis, bool a_min, bool a_max, float a_limit) {
    m_hasMin[a_axis] = a_min;
    m_hasMax[a_axis] = a_max;
    if (a_min) {
        GetAxis(m_boxMin, a_axis) = a_limit;
    }
    if (a_max) {
        GetAxis(m_boxMax, a_axis) = a_limit;
    }
}

static inline void FollowObject(const GameObjectHandle& a_handle, Vector3* a_end) {
    GameObject* object = GetObject(a_handle);
    if (object != 0) {
        CopyFramePosition(object, a_end);
    }
}

static inline void KeepInBox(IThink_Line* a_rope) {
    for (int axis = 0; axis < ARRAY_SIZE(a_rope->m_hasMin); axis++) {
        if (a_rope->m_hasMin[axis]) {
            for (unsigned int i = 0; i < a_rope->m_links.m_size; i++) {
                if (GetAxis(a_rope->Rope::m_points.m_data[i], axis) < GetAxis(a_rope->m_boxMin, axis)) {
                    GetAxis(a_rope->Rope::m_points.m_data[i], axis) = GetAxis(a_rope->m_boxMin, axis);
                }
            }
        }
        if (a_rope->m_hasMax[axis]) {
            for (unsigned int i = 0; i < a_rope->m_links.m_size; i++) {
                if (GetAxis(a_rope->Rope::m_points.m_data[i], axis) > GetAxis(a_rope->m_boxMax, axis)) {
                    GetAxis(a_rope->Rope::m_points.m_data[i], axis) = GetAxis(a_rope->m_boxMax, axis);
                }
            }
        }
    }
}

// 0x800B79F8
void IThink_Line::StepRope() {
    Line* line = static_cast<Line*>(IComponent::m_owner);
    FollowObject(line->m_startObject, &m_start);
    FollowObject(line->m_endObject, &m_end);
    if (m_lengthScale > 0.0f) {
        m_linkLength = m_lengthScale * (Distance(m_start, m_end) / (float)(Rope::m_points.m_size - 1));
        for (unsigned int j = 0; j < m_links.m_size; j++) {
            m_links.m_data[j].m_length = m_linkLength;
        }
    }
    Step(0.022222223f);
    KeepInBox(this);
}

// 0x800B7D34
Line::Line(const GameObjectHandle& a_handle) : GameObject(a_handle, 0) {
    m_startObject.m_value = 0;
    m_endObject.m_value = 0;
    m_meshIndex = -1;
    m_mesh = 0;
}

// 0x800B7DCC
Line::~Line() {
}

// 0x800B7E50
bool Line::Init(World* a_world, ObjectData* a_data) {
    LineData* lineData = static_cast<LineData*>(a_data);
    GameObject::Init(a_world, a_data);
    m_meshIndex = FindResourceIndex(lineData->m_meshName);
    m_startName = lineData->m_startName;
    m_endName = lineData->m_endName;
    m_render = CreateIRender(this, PreDraw);
    m_think = new IThink_Line(this, lineData->m_linkCount, &lineData->m_force, lineData->m_linkLength,
                              lineData->m_lengthScale, lineData->m_iterations);
    return true;
}

// 0x800B7F70
bool Line::Unload() {
    m_mesh = 0;
    return GameObject::Unload();
}

// 0x800B7F98
void Line::OnLoaded() {
    m_mesh = static_cast<FxP2P*>(GetResourceData(m_meshIndex));
    GameObject* startObject = m_world->FindObject(m_startName.CStr());
    if (startObject != 0) {
        m_startObject = startObject->GetHandle();
    }
    GameObject* endObject = m_world->FindObject(m_endName.CStr());
    if (endObject != 0) {
        m_endObject = endObject->GetHandle();
    }
    GameObject::OnLoaded();
    if (m_mesh != 0) {
        m_mesh->SetSegmentCount(static_cast<IThink_Line*>(m_think)->Rope::m_points.m_size - 1);
        m_mesh->m_keepPoints = 1;
    }
}

// 0x800B8040
void Line::UpdateMesh() {
    IThink_Line* part = static_cast<IThink_Line*>(m_think);
    part->StepPending();
    if (m_mesh != 0) {
        FxP2PPoint* points = m_mesh->GetPoints(0);
        for (unsigned int i = 0; i < part->Rope::m_points.m_size; i++) {
            points[i] = part->Rope::m_points.m_data[i];
        }
        m_mesh->Draw();
    }
}
