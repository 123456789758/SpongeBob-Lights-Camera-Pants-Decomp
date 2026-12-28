#ifndef ENGINE_TEXTURELOADER_H
#define ENGINE_TEXTURELOADER_H

// The file name is made up (the original's isn't known).
// The textures' loader and their dictionary (TextureLoader.cpp). The names are made up; the
// functions not named yet keep their address names.

#include "engine/util/SharedString.h"

struct RwTexDictionary;

RwTexDictionary* GetTextureDictionary();
// Makes the dictionary and registers the textures' loader
void InitTextures();
// Frees the dictionary
void ShutdownTextures();
// The texture's other name ("" if nothing gives them)
String GetOtherTextureName(const char* a_name);

// Gives a texture's other name (NULL if nothing does)
extern String (*g_getOtherTextureName)(const char* a_name);

#endif
