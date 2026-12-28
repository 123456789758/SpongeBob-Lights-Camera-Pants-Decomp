#ifndef GAME_OBJECTWIDGET_H
#define GAME_OBJECTWIDGET_H

// The file name is made up (the original's isn't known).
// ObjectWidget, a widget that shows an object's model on a screen (ObjectWidget.cpp). The names are
// made up, and unknown things keep their address names.

#include "game/ui/widgets/Widget.h"
#include "engine/objects/GameObject.h"

class ObjectWidget : public Widget {
public:
    ObjectWidget(const String& a_name);
    virtual ~ObjectWidget();
    virtual bool Init();
    // Animates the model and spins it
    virtual bool Update(float a_dt);
    virtual bool Draw(RwMatrixTag* a_matrix, unsigned int a_depth);
    virtual bool Release();
    virtual bool CopyTo(Widget* a_dest);
    virtual int GetType();

    void SetObject(const GameObjectHandle& a_handle);
    void SetObjectOffset(float a_x, float a_y, float a_z);
    void SetObjectRot(float a_x, float a_y, float a_z);
    void SetObjectRotSpeed(float a_x, float a_y, float a_z);

    /* 0x74 */ GameObjectHandle m_object;
    /* 0x78 */ Vector3 m_objectOffset;
    /* 0x84 */ Vector3 m_objectRot;
    /* 0x90 */ Vector3 m_objectRotSpeed;  // added to m_objectRot every second
};

#endif
