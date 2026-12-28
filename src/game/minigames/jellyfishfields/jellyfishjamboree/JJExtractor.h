#ifndef GAME_JJEXTRACTOR_H
#define GAME_JJEXTRACTOR_H

#include "engine/objects/GameObject.h"
#include "engine/objects/ScriptedObject.h"
#include "engine/objects/parts/IRenderPart.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/IThink_JJ_Player.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/JJBot.h"

// Jellyfish Jamboree: An extractor's object, the machine that catches jellyfish and squeezes them for
// jelly (JJExtractor.cpp).
// The file name is made up (the original's isn't known). The names are made up, except the names of
// the values read from the script (real (script)); unknown things keep their address names.

class IThink_JJ_Extractor;

// What an extractor is made from
struct JJExtractorData : public ScriptedObjectData {
    /* 0x78 */ const char* m_animSetName;
};

// An extractor's object (GOT_JJ_EXTRACTOR): its arm is turned by hand before it's drawn
class JJExtractor : public ScriptedObject {
public:
    JJExtractor(const GameObjectHandle& a_handle);
    virtual ~JJExtractor();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual bool Unload();
    virtual void OnLoaded();
    virtual void OnPostLoaded();
    virtual unsigned int GetType();

    // Turns the arm's bones to m_armAngle, once between updates
    void SwivelArm();

    /* 0x70 */ const char* m_animSetName;
    // Bone numbers (-1 if not found). The left hand's is never used.
    /* 0x74 */ int m_leftHandBone;
    /* 0x78 */ int m_rightHandBone;
    /* 0x7C */ int m_jamLevelAttach;
    /* 0x80 */ int m_armBaseBone;  // the first and last of the arm's bones
    /* 0x84 */ int m_armLastBone;
    // The jar's full height and the gauge needle's angles: read, never used
    /* 0x88 */ float m_jamJarjellyHeightMax;
    /* 0x8C */ float m_gaugeNeedleMinDeg;
    /* 0x90 */ float m_gaugeNeedleMaxDeg;
    /* 0x94 */ Vector3 m_homeDirection;  // the way it faces
    /* 0xA0 */ Vector3 m_jarOffset;  // the jam level bone's position: where the arm turns to
    /* 0xAC */ float m_armAngle;  // in degrees
    /* 0xB0 */ bool m_isArmSwivelled;
};

// The think part of an extractor
IThink_JJ_Extractor* JJ_GetExtractorThink(GameObject* a_object);
// Swivels the arm before the extractor's model is drawn
void JJ_PreDrawExtractor(IRender* a_render);

#endif
