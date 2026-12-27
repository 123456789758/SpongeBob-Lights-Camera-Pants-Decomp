#ifndef GAME_UNK_800B04CC_H
#define GAME_UNK_800B04CC_H

// The console's reset button and disc errors, and the texture file reader (unk_800B04CC.cpp). Placeholder
// names throughout.

struct RwStream;
struct RwTexture;

// The reset button and the disc: sets them up, shuts them down, whether a reset is going on, and waits
// while the disc isn't right
void fn_800B05AC();
void fn_800B0630();
bool fn_800B0690();
void fn_800B0698(float dt);

// Reads a texture file (a DDS file) into a RenderWare texture (0 if it can't; size is how many
// bytes it takes)
RwTexture* fn_800B0F58(RwStream* stream, int* size);

#endif
