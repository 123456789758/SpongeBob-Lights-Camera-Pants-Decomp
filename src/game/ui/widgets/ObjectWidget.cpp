// The file name is made up (the original's isn't known).
// A widget that shows a game object's model on a screen: every frame it animates the model, places
// the object where the widget is (scaled, rotated and offset) and draws it. The names are made up,
// and unknown things keep their address names.
#include "game/ui/widgets/ObjectWidget.h"
#include "game/ui/widgets/TextWidget.h"
#include "engine/objects/parts/IMoveFrame.h"
#include "engine/objects/parts/IRenderPart.h"
#include <math.h>
#include <new>

inline Vector3::Vector3() {}

// 0x80212DD4
ObjectWidget::ObjectWidget(const String& a_name) : Widget(a_name) {
    m_objectOffset.x = m_objectOffset.y = m_objectOffset.z = 0.0f;
    m_objectRot.x = m_objectRot.y = m_objectRot.z = 0.0f;
    m_objectRotSpeed.x = m_objectRotSpeed.y = m_objectRotSpeed.z = 0.0f;
}

// 0x80212E40
ObjectWidget::~ObjectWidget() {
}

// 0x80212EA0
bool ObjectWidget::Init() {
    if (m_isInitialised) {
        return true;
    }
    return Widget::Init();
}

// 0x80212ED4
// Animates the model (only render types 3 and 4) and spins it
bool ObjectWidget::Update(float a_dt) {
    if (!m_disabled) {
        GameObject* object = GetObject(m_object);
        if (object != 0) {
            if (object->GetRender() != 0) {
                IRender* model = object->GetRender();
                int type = model->GetType();
                if (type == 4 || type == 3) {
                    model->m_enabled = 1;
                    model->Update(a_dt);
                    model->m_enabled = 0;
                }
            }
        }
    }
    m_objectRot.x += m_objectRotSpeed.x * a_dt;
    m_objectRot.y += m_objectRotSpeed.y * a_dt;
    m_objectRot.z += m_objectRotSpeed.z * a_dt;
    return Widget::Update(a_dt);
}

// Whether an angle is far enough from 0 to count
static inline bool IsNonZero(const float& a_angle) {
    return fabsf(a_angle) > 1e-6f;
}

// 0x80213004
// Puts the object where the widget is and draws its model
bool ObjectWidget::Draw(RwMatrixTag* a_matrix, unsigned int a_depth) {
    if (m_object.m_value == 0) {
        return false;
    }
    GameObject* object = GetObject(m_object);
    if (object == 0) {
        m_object.m_value = 0;
        return false;
    }
    if (HasParent() && m_parent->m_disabled) {
        return Widget::Draw(a_matrix, 0);
    }
    if (!m_disabled && m_isVisible) {
        IRender* model = object->m_render;
        if (model != 0) {
            Matrix matrix = *a_matrix;
            MoveMatrix(matrix, m_drawX, m_drawY, 0.0f);
            if (a_depth != 0) {
                SetV3d(matrix.pos, matrix.pos.x, matrix.pos.y, matrix.pos.z + 0.5f * a_depth);
            }
            ScaleAxes(matrix, m_scaleX, -m_scaleY, -m_scaleX);
            if (fabsf(m_rotation) > 1e-6f) {
                TurnAboutZ(matrix, m_rotation);
            }
            if (IsNonZero(m_objectRot.x)) {
                TurnAboutX(matrix, m_objectRot.x);
            }
            if (IsNonZero(m_objectRot.y)) {
                float angle = m_objectRot.y;
                TurnAboutY(matrix, angle);
            }
            if (IsNonZero(m_objectRot.z)) {
                TurnAboutZ(matrix, m_objectRot.z);
            }
            if (m_objectOffset.LengthSquared() > 1e-6f) {
                MoveMatrix(matrix, m_objectOffset.x, m_objectOffset.y, m_objectOffset.z);
            }
            matrix.flags &= ~MATRIX_IDENTITY;
            RwFrameTransform(object->m_frame, &matrix, 0);
            model->m_enabled = 1;
            model->PrepareDraw();
            model->m_enabled = 0;
        }
    }
    return Widget::Draw(a_matrix, 0);
}

// 0x80213624
bool ObjectWidget::Release() {
    m_object.m_value = 0;
    return Widget::Release();
}

// 0x8021364C
bool ObjectWidget::CopyTo(Widget* a_dest) {
    if (Widget::CopyTo(a_dest)) {
        if (a_dest != 0 && a_dest->GetType() == WT_OBJECT) {
            ObjectWidget* dest = static_cast<ObjectWidget*>(a_dest);
            if (dest != 0) {
                dest->SetObject(m_object);
                dest->SetObjectOffset(m_objectOffset.x, m_objectOffset.y, m_objectOffset.z);
                dest->SetObjectRot(m_objectRot.x, m_objectRot.y, m_objectRot.z);
                dest->SetObjectRotSpeed(m_objectRotSpeed.x, m_objectRotSpeed.y, m_objectRotSpeed.z);
                return true;
            }
        }
    }
    return false;
}

// 0x8021370C
// Also stops the object being drawn where it is
void ObjectWidget::SetObject(const GameObjectHandle& a_handle) {
    m_object = a_handle;
    GameObject* object = GetObject(m_object);
    if (object != 0 && object->m_render != 0) {
        object->m_render->m_enabled = 0;
    }
}

// 0x8021376C
void ObjectWidget::SetObjectOffset(float a_x, float a_y, float a_z) {
    m_objectOffset.x = a_x;
    m_objectOffset.y = a_y;
    m_objectOffset.z = a_z;
}

// 0x8021377C
void ObjectWidget::SetObjectRot(float a_x, float a_y, float a_z) {
    m_objectRot.x = a_x;
    m_objectRot.y = a_y;
    m_objectRot.z = a_z;
}

// 0x8021378C
void ObjectWidget::SetObjectRotSpeed(float a_x, float a_y, float a_z) {
    m_objectRotSpeed.x = a_x;
    m_objectRotSpeed.y = a_y;
    m_objectRotSpeed.z = a_z;
}

// 0x8021379C
int ObjectWidget::GetType() {
    return WT_OBJECT;
}
