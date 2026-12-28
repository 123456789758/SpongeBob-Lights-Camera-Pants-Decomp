#ifndef GAME_SETPARTICLETRAIL_H
#define GAME_SETPARTICLETRAIL_H

// The file name is made up (the original's isn't known).
// Putting a trail on an atomic's particles (SetParticleTrail.cpp). The names are made up.

struct RpAtomic;

// Sets the trail of the atomic's emitter to *a_data positions long (takes it off for 0)
RpAtomic* SetAtomicTrailLength(RpAtomic* a_atomic, void* a_data);

#endif
