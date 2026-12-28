#ifndef GAME_FXMESH_H
#define GAME_FXMESH_H

// The file name is made up (the original's isn't known).
// The effect that plays a model's animation and fades it (FxMesh.cpp). The names are made up;
// unknown ones keep their addresses.

#include "engine/EngineTypes.h"
#include "game/effects/FxEffect.h"

struct RpClump;
struct RpHAnimHierarchy;
struct RtAnimAnimation;

// How the alpha goes from m_startAlpha to m_endAlpha
enum FadeCurve { FADE_LINEAR = 0, FADE_SINE_OUT = 1, FADE_SINE_IN = 2 };

// Plays a clone of a clump with its animation, fading it
class FxMesh : public FxEffect {
public:
    FxMesh();
    virtual ~FxMesh();
    virtual FxEffect* Clone();
    virtual int GetType();
    virtual void Update(float a_dt);
    virtual void Draw();
    virtual bool Read(RwStream* a_stream, bool a_unused);

    // Takes a clone of the clump (and lets go of the one it had)
    void SetClump(RpClump* a_clump);
    // Plays an animation on the clone, and works out how far it reaches
    void SetAnim(RtAnimAnimation* a_anim);
    // How long it lasts, in seconds
    float GetLength();

    // The clone, and its bounding sphere over the animation
    /* 0x08 */ RpClump* m_clump;
    /* 0x0C */ RwSphere m_sphere;
    /* 0x1C */ RtAnimAnimation* m_anim;
    /* 0x20 */ RpHAnimHierarchy* m_hierarchy;
    /* 0x24 */ float m_particleLife;  // the longest of its emitters'
    /* 0x28 */ float m_startAlpha;
    /* 0x2C */ float m_endAlpha;
    /* 0x30 */ int m_fadeCurve;       // a FadeCurve
    /* 0x34 */ int m_srcBlend;
    /* 0x38 */ int m_destBlend;
    /* 0x3C */ bool m_bendFade;       // the alpha is multiplied by exp(1 - alpha)
    /* 0x3D */ bool m_fadeParticles;  // the particles' alpha too
    /* 0x3E */ bool m_oneShot;            // stops at its end instead of looping
};

#endif
