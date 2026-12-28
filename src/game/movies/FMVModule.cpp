// The file name is made up (the original's isn't known).
// The movies' module: updates and draws the movie screen each frame. The names are made up; unknown
// ones keep their addresses.
#include "game/movies/FMVModule.h"
#include "game/movies/HVQM4PlayerEx.h"
#include "dolphin/gx.h"
#include "dolphin/mtx.h"

// 0x800B18E0
FMVModule::FMVModule() {
}

// 0x800B1928
FMVModule::~FMVModule() {
    if (g_moviePlayer != 0) {
        g_moviePlayer->Close();
    }
}

// 0x800B19BC
// Closes the movie screen when its movie has just ended
bool FMVModule::Update(float a_dt) {
    if (g_moviePlayer != 0) {
        int before = g_moviePlayer->GetState();
        g_moviePlayer->Update();
        int after = g_moviePlayer->GetState();
        if (before != after && after == MOVIE_ENDED) {
            g_moviePlayer->Close();
        }
    }
    return true;
}

// 0x800B1A50
bool FMVModule::Draw(float a_dt) {
    g_moviePlayer->Draw();
    return true;
}

// 0x800B1A84
bool FMVModule::PlayMovie(const char* a_name, bool a_loop, int a_unused) {
    if (g_moviePlayer->Open(a_name)) {
        if (a_loop) {
            g_moviePlayer->PlayLooping(a_unused);
        } else {
            g_moviePlayer->Play(a_unused);
        }
        return true;
    }
    return false;
}

// 0x800B1B1C
bool FMVModule::StopMovie(bool a_unused) {
    g_moviePlayer->Stop(a_unused);
    return true;
}

// 0x800B1B50
bool FMVModule::Start() {
    return true;
}

// 0x800B1B58
bool FMVModule::Stop() {
    return true;
}
