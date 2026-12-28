// The file name is made up (the original's isn't known).
// ModelObject, an object of type 1: makes the movement, model and collision parts its data asks
// for. The names are made up; unknown things keep their address names.
#include "engine/objects/GameObject.h"
#include "engine/world/World.h"
#include "engine/objects/ModelObject.h"

// 0x8002780C
ModelObject::ModelObject(const GameObjectHandle& a_handle, int a_typeFlags)
    : GameObject(a_handle, a_typeFlags | TYPE_FLAG_MODEL_OBJECT) {}

// 0x80027854
ModelObject::~ModelObject() {}

// 0x800278BC
bool ModelObject::Init(World* a_world, ObjectData* a_data) {
    ModelObjectData* data = static_cast<ModelObjectData*>(a_data);
    GameObject::Init(a_world, a_data);
    ReleaseMove();
    if (data->m_moveData != 0) {
        if (data->m_moveData->m_kind == 0) {
            m_move = CreateIMovePhysics(this, data->m_moveData);
        } else if (data->m_moveData->m_kind == 1) {
            m_move = CreateIMoveFrame(this, data->m_moveData, data);
        } else if (data->m_moveData->m_kind == 3) {
            m_move = CreateIMoveSpline(this, data->m_moveData);
        }
    }
    ReleaseRender();
    ReleaseAnimate();
    if (data->m_renderData != 0) {
        switch (data->m_renderData->m_kind) {
        case 0:
            m_render = CreateRenderModel(this, data->m_renderData);
            break;
        case 1:
            m_render = CreateIRenderAnimModel(this, data->m_renderData);
            break;
        case 2:
            m_render = CreateIPfx(this, data->m_renderData);
            break;
        case 3:
            m_render = CreateIFx(this, data->m_renderData);
            break;
        }
    }
    ReleaseCollide();
    if (data->m_collideData != 0) {
        m_collide = CreateICollide(this, data->m_collideData, &m_frame->modelling);
    }
    return true;
}
