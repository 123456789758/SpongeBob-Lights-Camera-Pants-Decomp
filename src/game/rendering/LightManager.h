#ifndef GAME_LIGHTMANAGER_H
#define GAME_LIGHTMANAGER_H

// The file name is made up (the original's isn't known).
// The world's lights: 255 slots that Light fills, and the sets of up to four that light an atomic.
// The names are made up; unknown things keep their address names.

struct RpLight;
struct RpAtomic;

// A light and, for a point light, the directional light that stands in for it
struct LightSlot {
    /* 0x00 */ RpLight* m_light;
    /* 0x04 */ RpLight* m_standIn; // aimed from the light at each atomic, dimmed with distance
    /* 0x08 */ bool m_isLighting;  // switched on for the atomic being drawn
};

// The world's lights, by slot
class LightManager {
public:
    LightManager();
    ~LightManager();
    // Adds a light to the world and returns its slot's number (0xFF if all are taken);
    // a_slotOut, unless NULL, is a LightSlot** that gets the slot
    unsigned char AddLight(RpLight* a_light, int a_slotOut);
    // Removes a slot's light (false for slot 0xFF)
    bool RemoveLight(unsigned char a_slot);
    // Switches on an atomic's lights, aiming and dimming the stand-ins
    void LightAtomic(RpAtomic* a_atomic);
    void UnlightAtomic(RpAtomic* a_atomic);
    bool UsesStandIn(RpAtomic* a_atomic);
    // Switches the ambient light on or off, and returns the kind of lighting a set of slots makes
    // with it: 3 one point light, 1 one directional light, 2 several, 0 anything else
    int SetUpAmbient(const unsigned char* a_slots, unsigned char a_isPointLit);
    void SetAmbientLight(unsigned char a_slot); // makes a slot's light the ambient one

    /* 0x00 */ LightSlot m_slots[255];
    /* 0xBF4 */ unsigned char m_lightCount;
    /* 0xBF5 */ unsigned char m_ambientSlot;      // the ambient light's slot (0xFF for none)
    /* 0xBF8 */ RpLight* m_blackLight;     // a black light that's never added to the world
};

// Up to four light slots (0xFF for none), also read as one word
union LightSet {
    // Index of a slot in the set (-1 if it isn't there)
    int FindSlot(unsigned char a_slot) const;

    /* 0x00 */ unsigned int m_all;
    /* 0x00 */ unsigned char m_slots[4];
};

// Registers the game's UV animation key frames with RenderWare (false if it fails)
bool RegisterScaleKeyScheme();

#endif
