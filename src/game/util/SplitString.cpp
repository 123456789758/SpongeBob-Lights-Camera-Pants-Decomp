// The file name is made up (the original's isn't known).
// Splitting a string at a separator. The names are made up.
#include "game/util/SplitString.h"

// 0x80117940
// Adds the pieces of a_text between the separators to a_pieces
void SplitString(String a_text, StringArray* a_pieces, const char* a_separator) {
    String piece;
    String rest = a_text;
    while (true) {
        int separatorIndex = rest.FindFirst(a_separator);
        if (separatorIndex > -1) {
            piece = rest.Left(separatorIndex);
            a_pieces->Add(piece);
            if (rest.Length() < separatorIndex + 1) {
                break;
            }
            rest = rest.Right(rest.Length() - (separatorIndex + 1));
        } else {
            if (rest.Length() > 0) {
                piece = rest;
                a_pieces->Add(piece);
            }
            break;
        }
    }
}
