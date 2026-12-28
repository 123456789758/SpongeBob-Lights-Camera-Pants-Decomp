// Rope Burn: the winch object, and angle and rotation helpers that other files use too.
// The file name is made up (the original's isn't known). The names are made up.

#include "game/minigames/downtown/ropeburn/RBWinch.h"
#include "game/minigames/downtown/ropeburn/IThink_RB_Winch.h"
#include "engine/objects/GameObject.h"
#include "engine/camera/Camera.h"
#include "engine/input/Gamepad.h"
#include "engine/objects/parts/IMoveBiPed.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/sound/SoundManager.h"
#include "engine/world/World.h"
#include <math.h>

inline Vector3::Vector3()
{
}

// Into -pi to pi. Only in the game as part of GetTurnAngle2D.
float WrapAngle(float a_angle)
{
    while (a_angle > 3.1415927f) {
        a_angle -= 6.2831855f;
    }
    while (a_angle < -3.1415927f) {
        a_angle += 6.2831855f;
    }
    return a_angle;
}

// 0x8018D284
float GetHeading2D(float a_dirX, float a_dirY)
{
    return fmod(6.2831855f + (float)atan2(a_dirY, a_dirX), 6.2831855f);
}

// 0x8018D2C8
float GetTurnAngle2D(float a_fromX, float a_fromY, float a_toX, float a_toY)
{
    float fromHeading = GetHeading2D(a_fromX, a_fromY);
    return WrapAngle(GetHeading2D(a_toX, a_toY) - fromHeading);
}

// 0x8018D39C
void RotateVectorAboutX(Vector3* a_out, const Vector3* a_vector, float a_angle)
{
    float sine = sinf(a_angle);
    float cosine = cosf(a_angle);
    Vector3 result;
    result.x = a_vector->x;
    result.y = a_vector->y * cosine - a_vector->z * sine;
    result.z = a_vector->y * sine + a_vector->z * cosine;
    *a_out = result;
}

// 0x8018D430
void RotateVectorAboutY(Vector3* a_out, const Vector3* a_vector, float a_angle)
{
    float sine = sinf(a_angle);
    float cosine = cosf(a_angle);
    Vector3 result;
    result.x = a_vector->z * sine + a_vector->x * cosine;
    result.y = a_vector->y;
    result.z = a_vector->z * cosine - a_vector->x * sine;
    *a_out = result;
}

// 0x8018D4C4
void RotateVectorAboutZ(Vector3* a_out, const Vector3* a_vector, float a_angle)
{
    float sine = sinf(a_angle);
    float cosine = cosf(a_angle);
    Vector3 result;
    result.x = a_vector->x * cosine - a_vector->y * sine;
    result.y = a_vector->x * sine + a_vector->y * cosine;
    result.z = a_vector->z;
    *a_out = result;
}

// 0x8018D558
RBWinch::RBWinch(const GameObjectHandle& a_handle) : ScriptedObject(a_handle, 0)
{
}

// 0x8018D5A0
RBWinch::~RBWinch()
{
}

// 0x8018D608
bool RBWinch::Init(World* a_world, ObjectData* a_data)
{
    ScriptedObject::Init(a_world, a_data);
    m_think = CreateIThink_RB_Winch(this, static_cast<RBWinchData*>(a_data));
    if (m_render != 0) {
        m_render->m_preDraw = RB_DrawRope;
    }
    return true;
}

// 0x8018D66C
bool RBWinch::Unload()
{
    return GameObject::Unload();
}

// 0x8018D68C
void RBWinch::OnLoaded()
{
    GameObject::OnLoaded();
}
