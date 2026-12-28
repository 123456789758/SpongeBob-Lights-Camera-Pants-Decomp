#ifndef GAME_ITHINKPLAYERPROBE_H
#define GAME_ITHINKPLAYERPROBE_H

// The file name is made up (the original's isn't known).
// IThinkPlayer's wall probes. The names are made up.

#include "engine/EngineTypes.h"

// A direction, how close it is to the way to the target, how far it's clear and whether all the way
struct IThinkPlayerProbe {
    // 0x800C25D8
    IThinkPlayerProbe() {}
    void GetDirection(Vector3* a_direction) const {
        a_direction->x = m_dirX;
        a_direction->y = m_dirY;
        a_direction->z = m_dirZ;
    }
    /* 0x00 */ float m_dirX;
    /* 0x04 */ float m_dirY;
    /* 0x08 */ float m_dirZ;
    /* 0x0C */ float m_dot;
    /* 0x10 */ float m_clearDistance;
    /* 0x14 */ bool m_isClear;
};

#endif
