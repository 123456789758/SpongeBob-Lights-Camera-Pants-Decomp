#ifndef ENGINE_IFX_H
#define ENGINE_IFX_H

#include "engine/objects/parts/IRenderPart.h"
#include "game/effects/FxP2P.h"

class gmMachine;
class gmThread;

// The file name is made up (the original's isn't known).
// The effect part (IFx.cpp). The names are made up, apart from the gmf function's script name
// (real); unknown things keep their address names.

// What the part keeps for its effect
struct IFxData {
    IFxData(int a_type) { m_type = a_type; }

    /* 0x00 */ int m_type;
};

struct IFxBeamData : public IFxData {
    IFxBeamData() : IFxData(1) {}

    /* 0x04 */ GameObjectHandle m_objects[2];
    /* 0x0C */ RwV3d m_fromOffset;
    /* 0x18 */ RwV3d m_toOffset;
    /* 0x24 */ const char* m_fromName;
    /* 0x28 */ const char* m_toName;
#if AVOID_UB || FIX_BUGS
    // copies of the names P2PSetParams is given, which may not last (Release frees them)
    String m_fromNameCopy;
    String m_toNameCopy;
#endif
};

struct IFxMeshData : public IFxData {
    IFxMeshData() : IFxData(2) {}

    /* 0x04 */ bool m_isOneShot;
    /* 0x08 */ float m_time;
};

// A change to a beam's width over time
struct IFxWidthKey {
    /* 0x00 */ float m_width;  // the width it goes to
    /* 0x04 */ float m_rate;
    /* 0x08 */ int m_end;  // 1 the start, 2 the end
};

// The effect part (type 3)
class IFx : public IRender {
public:
    IFx(GameObject* a_object);
    // 0x800448F4
    virtual ~IFx() {}
    virtual void Update(float a_dt);
    virtual bool Activate();
    virtual void Release();
    // 0x80044994
    virtual int GetType() { return 3; }
    virtual bool PrepareDraw();
    virtual void SetTint(bool a_isTinted, unsigned char* a_rgba);
    virtual void Deactivate();

    bool Setup(GameObject* a_object, PartData* a_data);
    // Returns false once it's done
    bool UpdateEffect(float a_dt);
    // Change the beam's width at its end, and at its start, over a_time
    void P2PSetWidthEnd(float a_width, float a_time);
    IFxWidthKey& NewWidthKey() {
        if (m_widthKeys.m_size >= m_widthKeys.m_capacity) {
            m_widthKeys.Reserve(m_widthKeys.m_size + 1, false);
        }
        return m_widthKeys.m_data[m_widthKeys.m_size++];
    }
    void P2PSetWidthStart(float a_width, float a_time) {
        if (m_effect->GetType() == 1) {
            FxP2P* beam = static_cast<FxP2P*>(m_effect);
            IFxWidthKey& key = NewWidthKey();
            key.m_end = 1;
            key.m_width = a_width;
            key.m_rate = (a_width - beam->m_startWidth) / a_time;
        }
    }
    void P2PSetParams(const char* a_from, const char* a_to, const RwV3d* a_fromOffset,
                      const RwV3d* a_toOffset);

    /* 0x3C */ int m_effectResource;     // -1 for none
    /* 0x40 */ FxEffect* m_effect;  // the effect
    /* 0x44 */ float m_playTime;
    /* 0x48 */ float unk48;             // set to 0, never read
    /* 0x4C */ IRenderSphere m_sphere;  // bounding sphere
    /* 0x5C */ IFxData* m_data;
    /* 0x60 */ Array<IFxWidthKey> m_widthKeys;
};

int gmfIFxP2PSetParams(gmThread* a_thread);

#endif
