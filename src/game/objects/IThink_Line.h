#ifndef GAME_ITHINK_LINE_H
#define GAME_ITHINK_LINE_H

// The file name is made up (the original's isn't known).
// Line, a rope drawn between two objects, and IThink_Line, its think part. The names are made up;
// unknown things keep their address names.

#include "engine/objects/GameObject.h"
#include "engine/physics/Rope.h"
#include "engine/objects/parts/IRenderPart.h"
#include "game/effects/FxP2P.h"
#include "engine/macros.h"
#include "game/system/GameObjectType.h"

struct LineData : public ObjectData {
    /* 0x60 */ const char* m_meshName;
    /* 0x64 */ Vector3 m_force;
    /* 0x70 */ int m_iterations;  // of the solver, each step
    /* 0x74 */ unsigned int m_linkCount;
    /* 0x78 */ float m_linkLength;
    /* 0x7C */ float m_lengthScale;  // of the distance between the ends; 0 keeps the link length
    /* 0x80 */ const char* m_startName;  // the objects it hangs between
    /* 0x84 */ const char* m_endName;
};

// A rope held at two objects' positions (or one, and a length away from it), kept inside a box
class IThink_Line : public IThink, public Rope {
public:
    IThink_Line(GameObject* a_object, unsigned int a_links, const Vector3* a_force, float a_length,
                float a_scale, int a_iterations)
        : IThink(a_object, UPDATE_IN_SHOWN_ZONE, 0), Rope(a_links, a_force, a_length, a_iterations) {
        m_linkLength = a_length;
        m_lengthScale = a_scale;
        for (int i = 0; i < ARRAY_SIZE(m_hasMax); i++) {
            m_hasMax[i] = false;
            m_hasMin[i] = false;
        }
        m_stepOnDraw = 0;
        m_pendingDt = 0.0f;
    }
    // 0x800B8150
    virtual ~IThink_Line() {}
    virtual bool Activate();
    virtual void Update(float a_dt);
    // 0x800B8118
    virtual void Release() { delete this; }
    // 0x800B8114
    virtual void Deactivate() {}

    // The step Update left for now
    void StepPending();
    // Sets or clears the box's sides on an axis; a_limit goes to each side that's set
    void SetLimit(int a_axis, bool a_min, bool a_max, float a_limit);
    void StepRope();

    /* 0x94 */ unsigned char m_stepOnDraw;  // step before drawing, not in Update
    /* 0x98 */ float m_pendingDt;
    /* 0x9C */ float m_linkLength;
    /* 0xA0 */ float m_lengthScale;
    /* 0xA4 */ RwV3d m_boxMin;
    /* 0xB0 */ RwV3d m_boxMax;
    /* 0xBC */ bool m_hasMin[3];
    /* 0xBF */ bool m_hasMax[3];
};

// Object type 0x25: draws a mesh through the points of its IThink_Line's rope
class Line : public GameObject {
public:
    Line(const GameObjectHandle& a_handle);
    virtual ~Line();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual bool Unload();
    virtual void OnLoaded();
    // 0x800B810C
    virtual unsigned int GetType() { return GOT_LINE; }

    void UpdateMesh();
    // 0x800B80E8
    static void PreDraw(IRender* a_render) {
        static_cast<Line*>(a_render->IComponent::m_owner)->UpdateMesh();
    }

    /* 0x70 */ GameObjectHandle m_startObject;  // the objects at its ends
    /* 0x74 */ GameObjectHandle m_endObject;
    /* 0x78 */ String m_startName;
    /* 0x7C */ String m_endName;
    /* 0x80 */ int m_meshIndex;  // among its resources
    /* 0x84 */ FxP2P* m_mesh;
};

#endif
