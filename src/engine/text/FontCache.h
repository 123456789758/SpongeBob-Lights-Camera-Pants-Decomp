#ifndef ENGINE_FONTCACHE_H
#define ENGINE_FONTCACHE_H

// The file name is made up (the original's isn't known).
// The font cache and the font files' loader (FontCache.cpp). The names are made up; the functions
// not named yet keep their address names.

// Sets the cache up as empty, lets go of every font in it, and frees it
void InitFontCache();
void ReleaseAllFonts();
void FreeFontCache();
// Lets go of the font with the given name in the cache
void ReleaseCachedFont(const char* a_name);
// Starts a font loading into the cache, and waits for those started
void StartLoadingFont(const char* a_name);
void WaitForFonts();
// Gets the font with the given name ready to draw with (false if it can't)
bool LoadFont(const char* a_name);
// Lets go of it
bool UnloadFont(const char* a_name);
// Registers the font files' loader
void RegisterFontLoader();

#endif
