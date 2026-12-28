#ifndef ENGINE_IRENDERMODEL_H
#define ENGINE_IRENDERMODEL_H

#include "engine/objects/parts/IRenderPart.h"

// The file name is made up (the original's isn't known).
// The model render part, whose code is in the game's files (only what's used is declared). The
// names are made up; unknown things keep their address names.

struct RpClump;

// A render part drawing a model loaded from the object's resources (type 1)
class IRenderModel : public IRender {
public:
    IRenderModel(GameObject* a_object, int a_type);
    virtual ~IRenderModel();
    virtual bool Activate();
    virtual void Release();
    // 0x8011BEB4
    virtual int GetType() { return 1; }
    virtual bool PrepareDraw();
    virtual bool GetBoundingSphere(IRenderSphere* a_sphere);
    virtual void SetTint(bool a_isTinted, unsigned char* a_rgba);
    // Makes its model from its data
    virtual bool SetModel(void* a_data);
    // 0x80043184
    virtual RpClump* GetClump() { return m_clump; }
    virtual void Deactivate();
    // Unloads its model
    virtual void Unload();

    // Sets it up from its data
    bool SetupModel(GameObject* a_object, PartData* a_data);
    // Moves the model by an offset
    void MoveModel(const Vector3* a_offset);
    // NULL if none
    const char* GetClumpResourceName() const;

    /* 0x3C:0 */ signed char m_hasOwnFrame : 1;  // the model has a frame of its own
    /* 0x3C:1 */ signed char m_isLitModel : 1;  // lit
    /* 0x40 */ int m_modelResource;
    /* 0x44 */ RpClump* m_clump;  // the model, or NULL until it's loaded
};

#endif
