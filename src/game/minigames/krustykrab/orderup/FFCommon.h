#ifndef GAME_FFCOMMON_H
#define GAME_FFCOMMON_H

// Order Up: What the cooks, the waiters and their managers share: the foods, the buttons, and the
// places that marker objects give.
// The file name is made up (the original's isn't known). The names are made up.

#include "engine/objects/GameObject.h"
#include "engine/world/World.h"
#include "game/util/RenderMatrix.h"
#include "game/util/MatrixRotate.h"

// The foods, as an order counts them
enum FF_Food {
    FF_BURGER,
    FF_FRIES,
    FF_DRINK,
    FF_FOOD_COUNT
};

// Tables A to C, one tray colour each
enum { FF_TABLE_COUNT = 3 };

// Button numbers, looked up in the pad's button map
enum FF_Button {
    FF_BUTTON_ACTION = 0x43,   // A
    FF_BUTTON_ORDER_1 = 0x43,  // A; the three buttons of an order, 1 to 3 in the scripts
    FF_BUTTON_ORDER_2 = 0x45,  // B
    FF_BUTTON_ORDER_3 = 0x47,  // X
    FF_BUTTON_CANCEL = 0x48    // Y
};

// A place to walk to or put a tray: the object that marks it and that object's transform
struct FF_Place {
    // At the origin until the object is found
    FF_Place(const char* a_name) {
        m_name = a_name;
        m_transform.Set(0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
        m_transform.SetFlags(0);
    }

    /* 0x00 */ const char* m_name;
    /* 0x10 */ RenderMatrix m_transform;
};

// Takes the place's transform from its object
inline void FF_FindPlace(FF_Place* a_place) {
    GameObject* object = g_world->FindObject(a_place->m_name);
    if (object != 0) {
        a_place->m_transform = RenderMatrix(*RwFrameGetLTM(object->m_frame));
    }
}

// Turns two axes of a matrix round each other
static inline void FF_TurnAxes(RwV3d& a_first, RwV3d& a_second, float a_cos, float a_sin) {
    TurnAxis(a_first.x, a_second.x, a_cos, a_sin);
    TurnAxis(a_first.y, a_second.y, a_cos, a_sin);
    TurnAxis(a_first.z, a_second.z, a_cos, a_sin);
}

#endif
