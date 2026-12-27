// The file name is made up (the original's isn't known).
// The function that splits a string at a separator. The names are made up.
#include "game/util/unk_80117940.h"

// 0x80117940
// Splits text at each sep and adds the pieces to out
void fn_80117940(Struct_8009A2A8 text, Struct_8004C728* out, const char* sep) {
    Struct_8009A2A8 piece;
    Struct_8009A2A8 rest = text;
    while (true) {
        int at = rest.fn_8009B408(sep);
        if (at > -1) {
            piece = rest.fn_8009AC64(at);
            out->fn_add(piece);
            if (rest.fn_length() < at + 1) {
                break;
            }
            rest = rest.fn_8009AD08(rest.fn_length() - (at + 1));
        } else {
            if (rest.fn_length() > 0) {
                piece = rest;
                out->fn_add(piece);
            }
            break;
        }
    }
}
