// The file name is made up (the original's isn't known).
// The camera's free mode: the left stick flies the camera along its view and across it (faster
// with two buttons held) and the right stick turns it and looks up and down. The names are made
// up.
#include "engine/camera/FreeCameraMode.h"
#include "engine/input/Gamepad.h"
#include "engine/memory/EngineHeap.h"
#include "engine/system/GameLoop.h"
#include <math.h>

inline Vector3::Vector3() {}

// a_matrix made a turn by a_angle about y
inline void MakeYaw(Transform* a_matrix, float a_angle) {
    a_matrix->m_right.x = 1.0f;
    a_matrix->m_up.x = 0.0f;
    a_matrix->m_at.x = 0.0f;
    a_matrix->m_pos.x = 0.0f;
    a_matrix->m_right.y = 0.0f;
    a_matrix->m_up.y = 1.0f;
    a_matrix->m_at.y = 0.0f;
    a_matrix->m_pos.y = 0.0f;
    a_matrix->m_right.z = 0.0f;
    a_matrix->m_up.z = 0.0f;
    a_matrix->m_at.z = 1.0f;
    a_matrix->m_pos.z = 0.0f;
    a_matrix->m_flags = 0;
    a_matrix->m_pad1 = 0;
    a_matrix->m_pad2 = 0;
    a_matrix->m_pad3 = 0;
    float sine = sinf(a_angle);
    float cosine = cosf(a_angle);
    a_matrix->m_at.x = sine;
    a_matrix->m_right.x = cosine;
    a_matrix->m_at.z = cosine;
    a_matrix->m_right.z = -sine;
}

// 0x80052338
CameraMode* CreateFreeCameraMode(Camera* a_camera, PartData* a_data) {
    FreeCameraMode* mode = new (MemAlloc(sizeof(FreeCameraMode), 0)) FreeCameraMode;
    mode->SetOwner(a_camera);
    return mode;
}

// 0x800523BC
void FreeCameraMode::Update(float a_dt) {
    CameraMode::Update(a_dt);
    Camera* camera = GetCamera();
    Gamepad* pad = g_input->GetPad(0, INPUT_ALL);
    RwMatrixTag* matrix = &camera->m_frame->modelling;
    m_position.x = matrix->pos.x;
    m_position.y = matrix->pos.y;
    m_position.z = matrix->pos.z;
    Vector3 last = m_position;
    if (pad != 0) {
        float stickX = pad->m_axes[0] / 127.0f;
        float stickY = pad->m_axes[1] / 127.0f;
        float speed = 30.0f;
        if (pad->m_buttons & (1 << GAMEPAD_L_CLICK)) {
            speed += 70.0f;
        }
        if (pad->m_buttons & (1 << GAMEPAD_R_CLICK)) {
            speed += 500.0f;
        }
        Vector3 move = matrix->at;
        move *= speed * (-stickY * a_dt);
        m_position += move;
        move = matrix->right;
        move *= speed * (-stickX * a_dt);
        m_position += move;
        float turn = pad->m_axes[2] / 127.0f;
        float look = pad->m_axes[3] / 127.0f;
        m_yaw -= 3.1415927f * (turn * a_dt);
        // 6.29 is a little over a full turn: the view slips 0.4 degrees as it wraps. Nothing uses the
        // free mode
        if (m_yaw > 6.2831855f) {
            m_yaw -= 6.29f;
        } else if (m_yaw < -6.2831855f) {
            m_yaw += 6.2831855f;
        }
        m_pitch -= 3.1415927f * (look * a_dt);
        if (m_pitch > 1.5707954f) {
            m_pitch = 1.5707954f;
        } else if (m_pitch < -1.5707973f) {
            m_pitch = -1.5707973f;
        }
    }
    // Face the way it's turned, then look up
    Transform view;
    view.m_flags = 0;
    MakeYaw(&view, m_yaw);
    float pitch = m_pitch;
    // Turn it by the pitch about its own x axis
    float sine = sinf(pitch);
    float cosine = cosf(pitch);
    float upX = view.m_up.x;
    float upY = view.m_up.y;
    float minus = -sine;
    float upZ = view.m_up.z;
    view.m_up.x = upX * cosine + view.m_at.x * sine;
    view.m_at.x = upX * minus + view.m_at.x * cosine;
    view.m_up.y = upY * cosine + view.m_at.y * sine;
    view.m_at.y = upY * minus + view.m_at.y * cosine;
    view.m_up.z = upZ * cosine + view.m_at.z * sine;
    view.m_at.z = upZ * minus + view.m_at.z * cosine;
    view.m_pos.x = m_position.x;
    view.m_pos.y = m_position.y;
    view.m_pos.z = m_position.z;
    view.m_flags &= ~MATRIX_IDENTITY;
    RwFrameTransform(camera->m_frame, (RwMatrixTag*)&view, 0);
    m_target.x = view.m_at.x;
    m_target.y = view.m_at.y;
    m_target.z = view.m_at.z;
    m_target *= 3.0f;
    m_target += m_position;
    Zone* room = camera->m_zones[0];
    Zone* newRoom = camera->m_world->m_collisionWorld->FindZoneAfterMove(room, last, m_position);
    if (newRoom != room) {
        camera->SetZones(&newRoom, 1);
    }
}
