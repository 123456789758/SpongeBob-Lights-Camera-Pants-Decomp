#ifndef ENGINE_RENDERWARESTARTUP_H
#define ENGINE_RENDERWARESTARTUP_H

// The file name is made up (the original's isn't known).
// Starting RenderWare up, and the screen's size. The names are made up; unknown things keep their
// address names.

// The screen's size
extern unsigned int g_screenWidth;
extern unsigned int g_screenHeight;

// The memory RenderWare uses
extern "C" {
void* EngineMalloc(unsigned int a_size, unsigned int a_hint);
void EngineFree(void* a_block);
void* EngineRealloc(void* a_block, unsigned int a_size, unsigned int a_hint);
void* EngineCalloc(unsigned int a_count, unsigned int a_size, unsigned int a_hint);
}

// Start RenderWare up (attaching its plugins) and shut it down
bool StartRenderWare();
void StopRenderWare();

#endif
