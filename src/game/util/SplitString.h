#ifndef GAME_SPLITSTRING_H
#define GAME_SPLITSTRING_H

#include "engine/sound/StringArray.h"
#include "engine/util/SharedString.h"

// The file name is made up (the original's isn't known).
// Splitting a string at a separator (SplitString.cpp). The names are made up.

// Adds the pieces of a_text between the separators to a_pieces
void SplitString(String a_text, StringArray* a_pieces, const char* a_separator);

#endif
