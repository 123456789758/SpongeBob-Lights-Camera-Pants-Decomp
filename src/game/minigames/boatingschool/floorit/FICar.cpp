// Floor It: The player object of a boatcar (type 0x69), which is given the car's think part.
// The file name is made up (the original's isn't known), as are the names.

#include "game/minigames/boatingschool/floorit/FICar.h"
#include "game/minigames/boatingschool/floorit/IThink_FI_Car.h"
#include "engine/objects/GameObject.h"
#include "engine/camera/CameraMode.h"
#include "game/players/PlayerObject.h"
#include "engine/input/Gamepad.h"
#include "engine/world/World.h"
#include "engine/world/Zone.h"

// 0x80201508
FICar::FICar(const GameObjectHandle& a_handle) : GenericPlayer(a_handle, 0)
{
}

// 0x80201550
FICar::~FICar()
{
}

// 0x802015B8
bool FICar::Init(World* a_world, ObjectData* a_data)
{
    PlayerObject::Init(a_world, a_data);
    m_think = CreateIThink_FI_Car(this, reinterpret_cast<IThink_FI_CarData*>(a_data));
    return true;
}
