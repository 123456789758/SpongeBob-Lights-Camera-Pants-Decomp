// Goo-ladiators: the goo stream's object (type 0x4E), which makes the IThink_GL_Stream think part.
// The file name is made up (the original's isn't known). The names are made up.
#include "game/minigames/boatingschool/gooladiators/GLStream.h"
#include "game/minigames/boatingschool/gooladiators/IThink_GL_Stream.h"
#include "game/minigames/boatingschool/gooladiators/GL_ComputerPlayer.h"

// 0x8016CE00
GLStream::GLStream(const GameObjectHandle& a_handle, int a_type) : AnimControlObject(a_handle, a_type) {
    m_streamName = "";
}

// 0x8016CE50
GLStream::~GLStream() {
}

// 0x8016CEB8
bool GLStream::Init(World* a_world, ObjectData* a_data) {
    ScriptedObject::Init(a_world, a_data);
    m_streamName = static_cast<GLStreamData*>(a_data)->m_streamName;
    m_think = CreateIThink_GL_Stream(this, static_cast<GLStreamData*>(a_data));
    return true;
}

// 0x8016CF0C
void GLStream::OnLoaded() {
    Matrix matrix = GetMatrix();
    matrix.pos.x = 0.0f;
    matrix.pos.y = 0.0f;
    matrix.pos.z = 0.0f;
    matrix.flags &= ~MATRIX_IDENTITY;
    RwFrameTransform(m_frame, &matrix, 0);
    AnimControlObject::OnLoaded();
}

// 0x8016CFF8
IThink_GL_Stream* GL_GetStreamPart(GameObject* a_object) {
    return static_cast<IThink_GL_Stream*>(a_object->m_think);
}
