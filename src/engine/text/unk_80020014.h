#ifndef ENGINE_UNK_80020014_H
#define ENGINE_UNK_80020014_H

// The font cache (unk_80020014.cpp): the fonts' raw files and the fonts made from them, and the
// font files' loader. Placeholder names throughout.

// Empties the cache, lets go of every font held, frees it, lets go of a font, starts one loading
// into it, and waits for those
void fn_80020014();
void fn_80020030();
void fn_800200B0();
void fn_800200FC(const char* name);
void fn_8002018C(const char* name);
void fn_80020288();
// Loads the font with the given name (false if it can't)
bool fn_80020510(const char* name);
// Lets go of the font with the given name
bool fn_8002084C(const char* name);
// Registers the font files' loader
void fn_80020910();

#endif
