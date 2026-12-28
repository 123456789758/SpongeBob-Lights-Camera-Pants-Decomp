#ifndef ENGINE_PARTICLEEMITTERCLASS_H
#define ENGINE_PARTICLEEMITTERCLASS_H

// The file name is made up (the original's isn't known).
// RenderWare's particle emitter class (only the parts used). The names are made up; unknown things
// keep their address names.

struct ParticleEmitterClass {
    /* 0x00 */ ParticleEmitterClass* m_next;
    /* 0x04 */ int m_id;
    /* 0x08 */ int m_refCount;  // how many hold it
    /* 0x0C */ int m_emitterSize;  // the size of its emitters' properties
    /* 0x10 */ void* m_properties;  // its property table
};

#endif
