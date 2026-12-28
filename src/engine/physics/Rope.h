#ifndef ENGINE_ROPE_H
#define ENGINE_ROPE_H

// The file name is made up (the original's isn't known).
// A rope of points joined by links (Rope.cpp). The names are made up; unknown things keep their address
// names.

#include "engine/EngineTypes.h"

// A link of a rope: the two points it joins and the length it keeps between them
struct RopeLink {
    /* 0x00 */ unsigned int m_first;
    /* 0x04 */ unsigned int m_second;
    /* 0x08 */ float m_length;  // the length it keeps
};

// Points joined by links, moved by Verlet integration under a constant force. Its first point is held
// at m_start and, if m_holdEnd is set, its last at m_end.
class Rope {
public:
    // A rope of a_linkCount links, each a_length long, solved a_iterations times a step
    Rope(unsigned int a_linkCount, const Vector3* a_force, float a_length, int a_iterations);
    ~Rope();
    // Holds the ends at a_start and a_end and lays the rope out straight between them
    void Reset(Vector3* a_start, Vector3* a_end);
    // Steps the rope on
    void Step(float a_deltaTime);

    // Moves each point on by its velocity (from its last position) and force
    void Integrate(float a_deltaTime);
    // Pulls the points back to their links' lengths and holds the ends
    void SatisfyLinks();
    // Sets every point's force to m_force
    void ApplyForce();

    /* 0x00 */ Array<Vector3> m_points;  // the points
    /* 0x10 */ Array<Vector3> m_oldPoints; // where they were a step ago
    /* 0x20 */ Array<Vector3> m_forces; // the force on each
    /* 0x30 */ Array<RopeLink> m_links; // the links
    /* 0x40 */ Vector3 m_force;
    /* 0x4C */ Vector3 m_start;
    /* 0x58 */ Vector3 m_end;
    /* 0x64 */ int m_iterations;
    /* 0x68 */ bool m_holdEnd;
};

#endif
