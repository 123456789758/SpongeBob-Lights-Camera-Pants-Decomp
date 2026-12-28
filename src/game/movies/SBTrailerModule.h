#ifndef GAME_SBTRAILERMODULE_H
#define GAME_SBTRAILERMODULE_H

#include "engine/files/ResourceSystem.h"
#include "engine/sound/StringArray.h"
#include "game/movies/FMVModule.h"
#include "gmThread.h"
#include "gmMachine.h"

// The header's name is made up to go with SBTrailerModule.cpp (a real name, from a script comment).
// The trailer module (SBTrailerModule.cpp). The names are made up except the script functions' after
// the gmf prefix (real); unknown ones keep their addresses.

// Plays the trailer movies the scripts ask for
class SBTrailerModule : public FMVModule, public Signal {
public:
    SBTrailerModule();
    virtual ~SBTrailerModule();
    virtual bool Start();
    virtual bool Update(float a_dt);
    virtual bool Stop();

    void AddTrailers();
    void EndTrailer();
    // Puts the front end back into its state 3
    void LeaveTrailers();
    // Starts or stops the title music
    void SetTitleMusic(bool a_isOn);
    inline bool PlayTrailer(unsigned int a_index);

    /* 0x28 */ int m_isPlaying;
    /* 0x2C */ StringArray m_trailers;  // their file names, in the order of the scripts' indices
};

// Named after their script functions (real); the gmf prefix is made up
int gmfSBPlayFMV(gmThread* a_thread);
int gmfSBIsFMVPlaying(gmThread* a_thread);

extern gmFunctionEntry s_FMVLib[2];

#endif
