#ifndef GAME_FXEFFECT_H
#define GAME_FXEFFECT_H

// The file name is made up (the original's isn't known).
// The base of the effects read from fx files (FxEffect.cpp). The names are made up; unknown ones
// keep their addresses.

struct RwStream;

// What GetType returns, and what an fx file starts an effect with
enum FxType { FX_TYPE_P2P = 1, FX_TYPE_MESH = 2 };

class FxEffect {
public:
    // How long it has played (declared before the virtuals: the vtable pointer comes after it)
    /* 0x00 */ float m_time;

    FxEffect() : m_time(0.0f) {}
    // 0x80021CCC
    virtual ~FxEffect() {}
    // Makes a new effect of the same type
    virtual FxEffect* Clone();
    // Its FxType
    virtual int GetType() = 0;
    // Updates it
    virtual void Update(float a_dt) = 0;
    // Draws it
    virtual void Draw() = 0;
    // Reads it from an fx file
    virtual bool Read(RwStream* a_stream, bool a_unused);
};

// Reads the next effect of an fx file (NULL if it can't be read)
FxEffect* ReadFxEffect(RwStream* a_stream);

#endif
