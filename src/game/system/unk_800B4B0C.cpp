// The file name is made up (the original's isn't known).
// The text drawn straight into a frame buffer, and the memory manager (pools of fixed-size slots, and
// the heap that holds them). The names are made up.
#include "game/movies/unk_800B3784.h"
#include "engine/animation/unk_8001C9D4.h"
#include "dolphin/os.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// A colour text is drawn in (as Y, U and V)
struct Struct_800B4BD4_Colour {
    /* 0x00 */ int unk0;
    /* 0x04 */ int unk4;
    /* 0x08 */ int unk8;
};

// Draws text at a place (in characters) in the text colour
void fn_800B4C64(const unsigned short& x, const unsigned short& y, const char* text, const unsigned int* font);

// The characters' shapes, from the space on: a word for each of the 8 rows, a nibble a pixel
unsigned int lbl_803961C0[96][8] ATTRIBUTE_ALIGN(32) = {
    // space
    {0x00000000, 0x00000000, 0x00000000, 0x00000000,
     0x00000000, 0x00000000, 0x00000000, 0x00000000},
    // '!'
    {0x00000000, 0x000FF000, 0x000FF000, 0x000FF000,
     0x000FF000, 0x000FF000, 0x00000000, 0x000FF000},
    // '"'
    {0x00000000, 0x00F00F00, 0x00F00F00, 0x00000000,
     0x00000000, 0x00000000, 0x00000000, 0x00000000},
    // '#'
    {0x00000000, 0x00F00F00, 0x00F00F00, 0x0FFFFFF0,
     0x00F00F00, 0x0FFFFFF0, 0x00F00F00, 0x00F00F00},
    // '$'
    {0x00000000, 0x0000F000, 0x00FFFFF0, 0x0F00F000,
     0x00FFFF00, 0x0000F0F0, 0x0FFFFF00, 0x0000F000},
    // '%'
    {0x00000000, 0x0FF000F0, 0x0FF00F00, 0x0000F000,
     0x000F0000, 0x00F00FF0, 0x0F000FF0, 0x00000000},
    // '&'
    {0x00000000, 0x000F0000, 0x00F0F000, 0x00F0F000,
     0x00FF0000, 0x0F000FF0, 0x0F0000F0, 0x00FFFF00},
    // the apostrophe
    {0x00000000, 0x000FF000, 0x000FF000, 0x0000F000,
     0x000F0000, 0x00000000, 0x00000000, 0x00000000},
    // '('
    {0x00000000, 0x0000F000, 0x000F0000, 0x00F00000,
     0x00F00000, 0x00F00000, 0x000F0000, 0x0000F000},
    // ')'
    {0x00000000, 0x000F0000, 0x0000F000, 0x00000F00,
     0x00000F00, 0x00000F00, 0x0000F000, 0x000F0000},
    // '*'
    {0x00000000, 0x00000000, 0x00F000F0, 0x000F0F00,
     0x00FFFFF0, 0x000F0F00, 0x00F000F0, 0x00000000},
    // '+'
    {0x00000000, 0x00000000, 0x0000F000, 0x0000F000,
     0x00FFFFF0, 0x0000F000, 0x0000F000, 0x00000000},
    // ','
    {0x00000000, 0x00000000, 0x00000000, 0x00000000,
     0x000FF000, 0x000FF000, 0x0000F000, 0x000F0000},
    // '-'
    {0x00000000, 0x00000000, 0x00000000, 0x00000000,
     0x00FFFFF0, 0x00000000, 0x00000000, 0x00000000},
    // '.'
    {0x00000000, 0x00000000, 0x00000000, 0x00000000,
     0x00000000, 0x00000000, 0x000FF000, 0x000FF000},
    // '/'
    {0x00000000, 0x000000F0, 0x00000F00, 0x0000F000,
     0x000F0000, 0x00F00000, 0x0F000000, 0x00000000},
    // '0'
    {0x00000000, 0x000FF000, 0x00F00F00, 0x0F0000F0,
     0x0F0000F0, 0x0F0000F0, 0x00F00F00, 0x000FF000},
    // '1'
    {0x00000000, 0x0000F000, 0x000FF000, 0x0000F000,
     0x0000F000, 0x0000F000, 0x0000F000, 0x000FFF00},
    // '2'
    {0x00000000, 0x00FFFF00, 0x0F0000F0, 0x000000F0,
     0x00000F00, 0x0000F000, 0x000F0000, 0x0FFFFFF0},
    // '3'
    {0x00000000, 0x00FFFF00, 0x0F0000F0, 0x000000F0,
     0x0000FF00, 0x000000F0, 0x0F0000F0, 0x00FFFF00},
    // '4'
    {0x00000000, 0x00000F00, 0x0000FF00, 0x000F0F00,
     0x00F00F00, 0x0FFFFFF0, 0x00000F00, 0x00000F00},
    // '5'
    {0x00000000, 0x0FFFFFF0, 0x0F000000, 0x0F000000,
     0x0FFFFF00, 0x000000F0, 0x0F0000F0, 0x00FFFF00},
    // '6'
    {0x00000000, 0x000FFF00, 0x00F00000, 0x0F000000,
     0x0FFFFF00, 0x0F0000F0, 0x0F0000F0, 0x00FFFF00},
    // '7'
    {0x00000000, 0x0FFFFFF0, 0x0F0000F0, 0x00000F00,
     0x0000F000, 0x0000F000, 0x0000F000, 0x0000F000},
    // '8'
    {0x00000000, 0x00FFFF00, 0x0F0000F0, 0x0F0000F0,
     0x00FFFF00, 0x0F0000F0, 0x0F0000F0, 0x00FFFF00},
    // '9'
    {0x00000000, 0x00FFFF00, 0x0F0000F0, 0x0F0000F0,
     0x00FFFFF0, 0x000000F0, 0x000000F0, 0x00FFFF00},
    // ':'
    {0x00000000, 0x00000000, 0x000FF000, 0x000FF000,
     0x00000000, 0x000FF000, 0x000FF000, 0x00000000},
    // ';'
    {0x00000000, 0x000FF000, 0x000FF000, 0x00000000,
     0x000FF000, 0x000FF000, 0x0000F000, 0x000F0000},
    // '<'
    {0x00000000, 0x00000F00, 0x0000F000, 0x000F0000,
     0x00F00000, 0x000F0000, 0x0000F000, 0x00000F00},
    // '='
    {0x00000000, 0x00000000, 0x00000000, 0x0FFFFFF0,
     0x00000000, 0x0FFFFFF0, 0x00000000, 0x00000000},
    // '>'
    {0x00000000, 0x00F00000, 0x000F0000, 0x0000F000,
     0x00000F00, 0x0000F000, 0x000F0000, 0x00F00000},
    // '?'
    {0x00000000, 0x00FFFF00, 0x0F0000F0, 0x0F0000F0,
     0x0000FF00, 0x000FF000, 0x00000000, 0x000FF000},
    // '@'
    {0x00000000, 0x00FFFF00, 0x0F0000F0, 0x0F000FF0,
     0x0F00F0F0, 0x0F00FFF0, 0x0F000000, 0x00FFFFF0},
    // 'A'
    {0x00000000, 0x000FF000, 0x00F00F00, 0x0F0000F0,
     0x0F0000F0, 0x0FFFFFF0, 0x0F0000F0, 0x0F0000F0},
    // 'B'
    {0x00000000, 0x0FFFFF00, 0x0F0000F0, 0x0F0000F0,
     0x0FFFFF00, 0x0F0000F0, 0x0F0000F0, 0x0FFFFF00},
    // 'C'
    {0x00000000, 0x000FFF00, 0x00F000F0, 0x0F000000,
     0x0F000000, 0x0F000000, 0x00F000F0, 0x000FFF00},
    // 'D'
    {0x00000000, 0x0FFFF000, 0x0F000F00, 0x0F0000F0,
     0x0F0000F0, 0x0F0000F0, 0x0F000F00, 0x0FFFF000},
    // 'E'
    {0x00000000, 0x0FFFFFF0, 0x0F000000, 0x0F000000,
     0x0FFFFF00, 0x0F000000, 0x0F000000, 0x0FFFFFF0},
    // 'F'
    {0x00000000, 0x0FFFFFF0, 0x0F000000, 0x0F000000,
     0x0FFFFF00, 0x0F000000, 0x0F000000, 0x0F000000},
    // 'G'
    {0x00000000, 0x000FFF00, 0x00F00000, 0x0F000000,
     0x0F00FFF0, 0x0F0000F0, 0x00F000F0, 0x000FFF00},
    // 'H'
    {0x00000000, 0x0F0000F0, 0x0F0000F0, 0x0F0000F0,
     0x0FFFFFF0, 0x0F0000F0, 0x0F0000F0, 0x0F0000F0},
    // 'I'
    {0x00000000, 0x000FFF00, 0x0000F000, 0x0000F000,
     0x0000F000, 0x0000F000, 0x0000F000, 0x000FFF00},
    // 'J'
    {0x00000000, 0x0000FFF0, 0x00000F00, 0x00000F00,
     0x00000F00, 0x00000F00, 0x0F000F00, 0x00FFF000},
    // 'K'
    {0x00000000, 0x0F0000F0, 0x0F000F00, 0x0F00F000,
     0x0FFF0000, 0x0F00F000, 0x0F000F00, 0x0F0000F0},
    // 'L'
    {0x00000000, 0x0F000000, 0x0F000000, 0x0F000000,
     0x0F000000, 0x0F000000, 0x0F000000, 0x0FFFFFF0},
    // 'M'
    {0x00000000, 0x0F00000F, 0x0FF000FF, 0x0F0F0F0F,
     0x0F00F00F, 0x0F00F00F, 0x0F00000F, 0x0F00000F},
    // 'N'
    {0x00000000, 0x0F0000F0, 0x0FF000F0, 0x0F0F00F0,
     0x0F00F0F0, 0x0F00F0F0, 0x0F000FF0, 0x0F0000F0},
    // 'O'
    {0x00000000, 0x00FFFF00, 0x0F0000F0, 0x0F0000F0,
     0x0F0000F0, 0x0F0000F0, 0x0F0000F0, 0x00FFFF00},
    // 'P'
    {0x00000000, 0x0FFFFF00, 0x0F0000F0, 0x0F0000F0,
     0x0FFFFF00, 0x0F000000, 0x0F000000, 0x0F000000},
    // 'Q'
    {0x00000000, 0x00FFFF00, 0x0F0000F0, 0x0F0000F0,
     0x0F0000F0, 0x0F00F0F0, 0x0F000F00, 0x00FFF0F0},
    // 'R'
    {0x00000000, 0x0FFFFF00, 0x0F0000F0, 0x0F0000F0,
     0x0FFFFF00, 0x0F00F000, 0x0F000F00, 0x0F0000F0},
    // 'S'
    {0x00000000, 0x00FFFF00, 0x0F0000F0, 0x0F000000,
     0x00FFFF00, 0x000000F0, 0x0F0000F0, 0x00FFFF00},
    // 'T'
    {0x00000000, 0x0FFFFFFF, 0x0000F000, 0x0000F000,
     0x0000F000, 0x0000F000, 0x0000F000, 0x0000F000},
    // 'U'
    {0x00000000, 0x0F0000F0, 0x0F0000F0, 0x0F0000F0,
     0x0F0000F0, 0x0F0000F0, 0x0F0000F0, 0x00FFFF00},
    // 'V'
    {0x00000000, 0x0F0000F0, 0x0F0000F0, 0x0F0000F0,
     0x0F0000F0, 0x00F00F00, 0x00F00F00, 0x000FF000},
    // 'W'
    {0x00000000, 0x0F00000F, 0x0F00000F, 0x0F00000F,
     0x0F00F00F, 0x0F00F00F, 0x0F00F00F, 0x00FF0FF0},
    // 'X'
    {0x00000000, 0x0F0000F0, 0x0F0000F0, 0x00F00F00,
     0x000FF000, 0x00F00F00, 0x0F0000F0, 0x0F0000F0},
    // 'Y'
    {0x00000000, 0x0F00000F, 0x00F000F0, 0x000F0F00,
     0x0000F000, 0x0000F000, 0x0000F000, 0x0000F000},
    // 'Z'
    {0x00000000, 0x0FFFFFF0, 0x000000F0, 0x00000F00,
     0x000FF000, 0x00F00000, 0x0F000000, 0x0FFFFFF0},
    // '['
    {0x00000000, 0x000FFF00, 0x000F0000, 0x000F0000,
     0x000F0000, 0x000F0000, 0x000F0000, 0x000FFF00},
    // backslash
    {0x00000000, 0x0F000000, 0x00F00000, 0x000F0000,
     0x0000F000, 0x00000F00, 0x000000F0, 0x00000000},
    // ']'
    {0x00000000, 0x00FFF000, 0x0000F000, 0x0000F000,
     0x0000F000, 0x0000F000, 0x0000F000, 0x00FFF000},
    // '^'
    {0x00000000, 0x000FF000, 0x00F00F00, 0x0F0000F0,
     0x00000000, 0x00000000, 0x00000000, 0x00000000},
    // '_'
    {0x00000000, 0x00000000, 0x00000000, 0x00000000,
     0x00000000, 0x00000000, 0x00000000, 0x0FFFFFF0},
    // '`'
    {0x00000000, 0x000FF000, 0x000FF000, 0x000F0000,
     0x0000F000, 0x00000000, 0x00000000, 0x00000000},
    // 'a'
    {0x00000000, 0x00000000, 0x00000000, 0x00FFFF00,
     0x0F000F00, 0x0F000F00, 0x0F000F00, 0x00FFFFF0},
    // 'b'
    {0x00000000, 0x00F00000, 0x00F00000, 0x00F00000,
     0x00FFFF00, 0x00F000F0, 0x00F000F0, 0x00FFFF00},
    // 'c'
    {0x00000000, 0x00000000, 0x00000000, 0x00FFFF00,
     0x0F000000, 0x0F000000, 0x0F000000, 0x00FFFF00},
    // 'd'
    {0x00000000, 0x000000F0, 0x000000F0, 0x000000F0,
     0x000FFFF0, 0x00F000F0, 0x00F000F0, 0x000FFFF0},
    // 'e'
    {0x00000000, 0x00000000, 0x00000000, 0x00FFFF00,
     0x0F0000F0, 0x0FFFFFF0, 0x0F000000, 0x00FFFF00},
    // 'f'
    {0x00000000, 0x0000FF00, 0x000F0000, 0x000F0000,
     0x0FFFFF00, 0x000F0000, 0x000F0000, 0x000F0000},
    // 'g'
    {0x00000000, 0x00000000, 0x000FFFF0, 0x00F000F0,
     0x00F000F0, 0x000FFFF0, 0x000000F0, 0x000FFF00},
    // 'h'
    {0x00000000, 0x00F00000, 0x00F00000, 0x00F00000,
     0x00F0FF00, 0x00FF00F0, 0x00F000F0, 0x00F000F0},
    // 'i'
    {0x00000000, 0x00000000, 0x0000F000, 0x00000000,
     0x0000F000, 0x0000F000, 0x0000F000, 0x0000F000},
    // 'j'
    {0x00000000, 0x00000F00, 0x00000000, 0x00000F00,
     0x00000F00, 0x00000F00, 0x00F00F00, 0x000FF000},
    // 'k'
    {0x00000000, 0x00000000, 0x00F00000, 0x00F00000,
     0x00F00F00, 0x00F0F000, 0x00FFF000, 0x00F00F00},
    // 'l'
    {0x00000000, 0x0000F000, 0x0000F000, 0x0000F000,
     0x0000F000, 0x0000F000, 0x0000F000, 0x00000F00},
    // 'm'
    {0x00000000, 0x00000000, 0x00000000, 0x00F0FF00,
     0x0F0F00F0, 0x0F0F00F0, 0x0F0F00F0, 0x0F0F00F0},
    // 'n'
    {0x00000000, 0x00000000, 0x00000000, 0x00F0FF00,
     0x00FF00F0, 0x00F000F0, 0x00F000F0, 0x00F000F0},
    // 'o'
    {0x00000000, 0x00000000, 0x00000000, 0x000FFF00,
     0x00F000F0, 0x00F000F0, 0x00F000F0, 0x000FFF00},
    // 'p'
    {0x00000000, 0x00000000, 0x00FFF000, 0x00F00F00,
     0x00F00F00, 0x00FFF000, 0x00F00000, 0x00F00000},
    // 'q'
    {0x00000000, 0x00000000, 0x000FFF00, 0x00F00F00,
     0x00F00F00, 0x000FFF00, 0x00000F00, 0x00000FF0},
    // 'r'
    {0x00000000, 0x00000000, 0x00000000, 0x00F0FFF0,
     0x00FF0000, 0x00F00000, 0x00F00000, 0x00F00000},
    // 's'
    {0x00000000, 0x00000000, 0x00000000, 0x000FFFF0,
     0x00F00000, 0x000FFF00, 0x000000F0, 0x00FFFF00},
    // 't'
    {0x00000000, 0x00000000, 0x0000F000, 0x00FFFFF0,
     0x0000F000, 0x0000F000, 0x0000F000, 0x00000FF0},
    // 'u'
    {0x00000000, 0x00000000, 0x00000000, 0x00F000F0,
     0x00F000F0, 0x00F000F0, 0x00F000F0, 0x000FFFF0},
    // 'v'
    {0x00000000, 0x00000000, 0x00000000, 0x00F000F0,
     0x00F000F0, 0x00F000F0, 0x000F0F00, 0x0000F000},
    // 'w'
    {0x00000000, 0x00000000, 0x00000000, 0x0F0000F0,
     0x0F00F0F0, 0x0F00F0F0, 0x0F00F0F0, 0x00FF0F00},
    // 'x'
    {0x00000000, 0x00000000, 0x00000000, 0x00F000F0,
     0x000F0F00, 0x0000F000, 0x000F0F00, 0x00F000F0},
    // 'y'
    {0x00000000, 0x00000000, 0x0F000F00, 0x0F000F00,
     0x00F00F00, 0x000FFF00, 0x00000F00, 0x00FFF000},
    // 'z'
    {0x00000000, 0x00000000, 0x00000000, 0x00FFFFF0,
     0x00000F00, 0x0000F000, 0x000F0000, 0x00FFFFF0},
    // '{'
    {0x00000000, 0x00000F00, 0x0000F000, 0x0000F000,
     0x00FF0000, 0x0000F000, 0x0000F000, 0x00000F00},
    // '|'
    {0x00000000, 0x0000F000, 0x0000F000, 0x0000F000,
     0x0000F000, 0x0000F000, 0x0000F000, 0x0000F000},
    // '}'
    {0x00000000, 0x000F0000, 0x0000F000, 0x0000F000,
     0x00000FF0, 0x0000F000, 0x0000F000, 0x000F0000},
    // '~'
    {0x00000000, 0x00FF00FF, 0x0F00FF00, 0x00000000,
     0x00000000, 0x00000000, 0x00000000, 0x00000000},
    // 0x7F
    {0x00000000, 0x00FF0000, 0x0FF00000, 0xFFFFFFFF,
     0xFFFFF000, 0xFFFFF000, 0xFFF00000, 0x00000000},
};

// The colours text can be drawn in
Struct_800B4BD4_Colour lbl_80396DC0[8] = {
    {180, 128, 128},
    {162, 44, 142},
    {131, 156, 44},
    {112, 72, 58},
    {84, 184, 198},
    {65, 100, 212},
    {35, 212, 114},
    {16, 128, 128},
};

// The colours text is drawn in, the frame buffer it's drawn into (and its width and size), and
// whether the heap is in use
unsigned short lbl_804E6978;
unsigned short lbl_804E697A;
int lbl_804E697C;
unsigned char* lbl_804E6980;
int lbl_804E6984;
char lbl_804E6988;

// 0x800B4B0C
// Sets the frame buffer's width and its size in bytes
void fn_800B4B0C(int width, int size) {
    lbl_804E697C = width;
    lbl_804E6984 = size;
}

// 0x800B4B18
// Sets the frame buffer text is drawn into
void fn_800B4B18(unsigned char* buffer) {
    lbl_804E6980 = buffer;
}

// 0x800B4B20
// Draws formatted text at a place
void fn_800B4B20(unsigned short x, unsigned short y, const char* format, ...) {
    char buffer[256];
    va_list args;
    va_start(args, format);
    vsprintf(buffer, format, args);
    va_end(args);
    fn_800B4C64(x, y, buffer, lbl_803961C0[0]);
}

// 0x800B4BD4
// Sets the colour text is drawn in
void fn_800B4BD4(int colour) {
    int y = lbl_80396DC0[colour].unk0 << 8;
    lbl_804E697A = y + lbl_80396DC0[colour].unk4;
    lbl_804E6978 = y + lbl_80396DC0[colour].unk8;
}

// 0x800B4C08
// Fills the frame buffer with a colour
void fn_800B4C08(int colour) {
    int y = lbl_80396DC0[colour].unk0;
    int u = lbl_80396DC0[colour].unk4;
    int v = lbl_80396DC0[colour].unk8;
    unsigned int pixel = (y << 24) + (u << 16) + (y << 8) + v;
    for (unsigned int* p = (unsigned int*)lbl_804E6980; p < (unsigned int*)(lbl_804E6980 + lbl_804E6984); p++) {
        *p = pixel;
    }
}

// 0x800B4C64
// Draws text into the frame buffer: each character is 8 by 8 pixels of the font, each drawn as 2 by
// 2 on the screen. Hand-written assembly in the original.
#ifdef __MWERKS__  // clang (the editor) can't parse CodeWarrior's asm functions
asm void fn_800B4C64(const unsigned short& x, const unsigned short& y, const char* text, const unsigned int* font) {
    nofralloc
    stwu r1, -0x60(r1)
    mr r8, r5
    lis r7, lbl_804E697C@ha
    stmw r14, 0x18(r1)
    subi r8, r8, 0x1
    stw r6, 0xc(r1)
    stw r5, 0x8(r1)
    lhz r6, 0x0(r4)
    lwz r9, lbl_804E697C@l(r7)
    lis r7, lbl_804E6980@ha
    slwi r6, r6, 5
    lhz r5, 0x0(r3)
    mullw r9, r6, r9
    lwz r10, lbl_804E6980@l(r7)
    lis r7, lbl_804E697A@ha
    slwi r5, r5, 5
    lhz r6, lbl_804E697A@l(r7)
    mr r7, r6
    add r9, r5, r9
    rlwimi r7, r6, 16, 0, 15
    add r9, r9, r10
    // the next character
nextChar:
    lbzu r12, 0x1(r8)
    lwz r6, 0xc(r1)
    cmpwi r12, 0x0
    beq done
    subi r12, r12, 0x20
    li r16, 0x8
    slwi r12, r12, 5
    li r15, 0x1
    add r10, r12, r6
    subi r10, r10, 0x4
    // a row of it: a nibble a pixel, drawn if its top bit is set
nextRow:
    lwzu r14, 0x4(r10)
    cmpwi r14, 0x0
    bge skip0
    stw r7, 0x0(r9)
    stw r7, 0x500(r9)
skip0:
    slwi. r14, r14, 4
    addi r9, r9, 0x4
    bge skip1
    stw r7, 0x0(r9)
    stw r7, 0x500(r9)
skip1:
    slwi. r14, r14, 4
    addi r9, r9, 0x4
    bge skip2
    stw r7, 0x0(r9)
    stw r7, 0x500(r9)
skip2:
    slwi. r14, r14, 4
    addi r9, r9, 0x4
    bge skip3
    stw r7, 0x0(r9)
    stw r7, 0x500(r9)
skip3:
    slwi. r14, r14, 4
    addi r9, r9, 0x4
    bge skip4
    stw r7, 0x0(r9)
    stw r7, 0x500(r9)
skip4:
    slwi. r14, r14, 4
    addi r9, r9, 0x4
    bge skip5
    stw r7, 0x0(r9)
    stw r7, 0x500(r9)
skip5:
    slwi. r14, r14, 4
    addi r9, r9, 0x4
    bge skip6
    stw r7, 0x0(r9)
    stw r7, 0x500(r9)
skip6:
    slwi. r14, r14, 4
    addi r9, r9, 0x4
    bge skip7
    stw r7, 0x0(r9)
    stw r7, 0x500(r9)
skip7:
    subf. r16, r15, r16
    addi r9, r9, 0x9e4
    bne nextRow
    subi r9, r9, 0x4fe0
    b nextChar
done:
    lmw r14, 0x18(r1)
    addi r1, r1, 0x60
    blr
}
#endif

// 0x800B4DA0
// The heap: its pools set up, with no regions yet
Struct_800B4DA0::Struct_800B4DA0() {
    unk0 = 0;
    fn_800B4F20();
}

// 0x800B4E3C
Struct_800B4E78::~Struct_800B4E78() {
}

// 0x800B4E78
// The pools: their rings and lists start out empty
Struct_800B4E78::Struct_800B4E78() {
    unk4.unk0 = &unk4;
    unk4.unk4 = &unk4;
}

// 0x800B4E88
// Frees its chunks
Struct_800B4DA0::~Struct_800B4DA0() {
    fn_800B4F20();
}

// 0x800B4F20
// Frees all the chunks and sets the pools up with their sizes
void Struct_800B4DA0::fn_800B4F20() {
    if (unk0 != 0) {
        for (int i = 0; i < unk8; i++) {
            free((void*)unk0[i].unk0);
        }
        free(unk0);
        unk0 = 0;
    }
    unk4 = 0;
    unk8 = 0;
    unk178[0].fn_init(8);
    unk178[1].fn_init(0x10);
    unk178[2].fn_init(0x20);
    unk178[3].fn_init(0x30);
    unk178[4].fn_init(0x40);
    unkD0[0].fn_800B5CA4(0x60);
    unkD0[1].fn_800B5CA4(0x80);
    unkD0[2].fn_800B5CA4(0xC0);
    unkD0[3].fn_800B5CA4(0x100);
    unkD0[4].fn_800B5CA4(0x180);
    unkD0[5].fn_800B5CA4(0x200);
    unkC[0].fn_800B5AD4(0x300);
    unkC[1].fn_800B5AD4(0x400);
    unkC[2].fn_800B5AD4(0x600);
    unkC[3].fn_800B5AD4(0x800);
    unkC[4].fn_800B5AD4(0xC00);
    unkC[5].fn_800B5AD4(0x1000);
    unkC[6].fn_800B5AD4(0x1800);
}

// 0x800B50C0
// Allocates size bytes from a heap: from the pool for the size, or (for big sizes, or when flags is
// 0 for the large sizes) from the system with a header in front
void* Struct_800B4DA0::fn_800B50C0(unsigned long size, int flags) {
    void* p;
    lbl_804E6988 = 1;
    if (size == 0) {
        size = 1;
    }
    int n = size - 1;
    if (n & ~0x3F) {
        if (n & ~0xFF) {
            if (n > 0x17F) {
                if (n & ~0x1FF) {
                    if (flags == 0 || n > 0x17FF) {
                        char* raw = (char*)malloc(size + 0x28);
                        char* aligned = (char*)(((unsigned int)raw + 0x27) & ~0x1F);
                        Struct_800B50C0* header = (Struct_800B50C0*)aligned - 1;
                        header->unk4 = raw;
                        header->unk0 = size;
                        p = aligned;
                    } else if (n > 0x7FF) {
                        if (n > 0xFFF) {
                            p = fn_takeLarge(&unkC[6]);
                        } else if (n > 0xBFF) {
                            p = fn_takeLarge(&unkC[5]);
                        } else {
                            p = fn_takeLarge(&unkC[4]);
                        }
                    } else if (n > 0x3FF) {
                        if (n > 0x5FF) {
                            p = fn_takeLarge(&unkC[3]);
                        } else {
                            p = fn_takeLarge(&unkC[2]);
                        }
                    } else if (n > 0x2FF) {
                        p = fn_takeLarge(&unkC[1]);
                    } else {
                        p = fn_takeLarge(&unkC[0]);
                    }
                } else {
                    p = fn_takeMedium(&unkD0[5]);
                }
            } else {
                p = fn_takeMedium(&unkD0[4]);
            }
        } else if (n & ~0x7F) {
            if (n > 0xBF) {
                p = fn_takeMedium(&unkD0[3]);
            } else {
                p = fn_takeMedium(&unkD0[2]);
            }
        } else if (n > 0x5F) {
            p = fn_takeMedium(&unkD0[1]);
        } else {
            p = fn_takeMedium(&unkD0[0]);
        }
    } else if (n & ~0x1F) {
        if (n > 0x2F) {
            p = fn_takeSmall(&unk178[4]);
        } else {
            p = fn_takeSmall(&unk178[3]);
        }
    } else if (n & ~0xF) {
        p = fn_takeSmall(&unk178[2]);
    } else if (n & ~0x7) {
        p = fn_takeSmall(&unk178[1]);
    } else {
        p = fn_takeSmall(&unk178[0]);
    }
    lbl_804E6988 = 0;
    return p;
}

// 0x800B576C
// Resizes a block: the same block if it still fits, otherwise a new one with the old contents (size
// 0 frees it)
void* Struct_800B4DA0::fn_800B576C(void* p, int size, int flags) {
    lbl_804E6988 = 1;
    Struct_800B5A34* region = fn_800B5A34((unsigned int)p);
    if (region != 0) {
        int kind = region->unkC;
        int capacity;
        if (kind == 0) {
            capacity = region->unk8_small->unkC->unk0;
        } else if (kind == 1) {
            capacity = region->unk8->unk10->unk0;
        } else {
            capacity = region->unk8->unk10->unk0;
        }
        if (size == 0) {
            if (kind == 0) {
                fn_800B5E74(region->unk8_small, p);
            } else if (kind == 1) {
                fn_800B5CD0(region->unk8, p);
            } else {
                fn_800B5B00(region->unk8, p);
            }
            lbl_804E6988 = 0;
            return 0;
        }
        if (size <= capacity) {
            lbl_804E6988 = 0;
            return p;
        }
        lbl_804E6988 = 0;
        void* q = fn_800B50C0(size, flags);
        lbl_804E6988 = 1;
        memcpy(q, p, capacity < size ? capacity : size);
        lbl_804E6988 = 0;
        fn_800B5974(p);
        return q;
    }
    // A block from the system
    int capacity = 0;
    char* raw = 0;
    if (p != 0) {
        raw = ((Struct_800B50C0*)p - 1)->unk4;
        capacity = ((Struct_800B50C0*)p - 1)->unk0;
    }
    if (size == 0) {
        if (raw != 0) {
            free(raw);
        }
        lbl_804E6988 = 0;
        return 0;
    }
    if (size <= capacity) {
        lbl_804E6988 = 0;
        return p;
    }
    lbl_804E6988 = 0;
    void* q = fn_800B50C0(size, flags);
    lbl_804E6988 = 1;
    memcpy(q, p, capacity < size ? capacity : size);
    if (raw != 0) {
        free(raw);
    }
    lbl_804E6988 = 0;
    return q;
}

// 0x800B5974
// Frees a block
void Struct_800B4DA0::fn_800B5974(void* p) {
    if (p == 0) {
        return;
    }
    lbl_804E6988 = 1;
    Struct_800B5A34* region = fn_800B5A34((unsigned int)p);
    if (region != 0) {
        if (region->unkC == 0) {
            fn_800B5E74(region->unk8_small, p);
        } else if (region->unkC == 1) {
            fn_800B5CD0(region->unk8, p);
        } else {
            fn_800B5B00(region->unk8, p);
        }
    } else {
        free(((Struct_800B50C0*)p - 1)->unk4);
    }
    lbl_804E6988 = 0;
}

// 0x800B5A20
// Checks the heap (nothing to check)
void Struct_800B4DA0::fn_800B5A20() {
}

// 0x800B5A24
// Compares two regions by where they start
static int fn_800B5A24(const void* a, const void* b) {
    return *(const int*)a - *(const int*)b;
}

// 0x800B5A34
// The region an address is in, by a binary search of the table
Struct_800B5A34* Struct_800B4DA0::fn_800B5A34(unsigned int p) {
    int lo = 0;
    int hi = unk8 - 1;
    if (unk8 == 0) {
        return 0;
    }
    if (p < unk0[0].unk0) {
        return 0;
    }
    if (p >= unk0[hi].unk4) {
        return 0;
    }
    while (hi >= lo) {
        int mid = (lo + hi) >> 1;
        Struct_800B5A34* r = &unk0[mid];
        if (p >= r->unk0 && p < r->unk4) {
            return r;
        }
        if (p < r->unk0) {
            hi = mid - 1;
        } else {
            lo = mid + 1;
        }
    }
    return 0;
}

// 0x800B5AD4
// Sets a large pool's slot size
void Struct_800B6070::fn_800B5AD4(int size) {
    unk0 = size;
    unk4.unk0 = &unk4;
    unk4.unk4 = &unk4;
    unk18 = 0x6000 / size;
    unkC.unk0 = &unkC;
    unkC.unk4 = &unkC;
}

// 0x800B5B00
// Gives a slot back to its large pool
void Struct_800B4DA0::fn_800B5B00(Struct_800B5B34* chunk, void* p) {
    Struct_800B5B34_Slot* slot = (Struct_800B5B34_Slot*)p;
    Struct_800B5B00* pool = chunk->unk10;
    slot->unk8 = chunk;
    slot->unk4 = pool->unkC.unk4;
    slot->unk0 = &pool->unkC;
    pool->unkC.unk4->unk0 = slot;
    pool->unkC.unk4 = slot;
    chunk->unkC--;
}

// Adds a region to the table (making room for 0x80 more when it's full), and keeps it in order
inline void Struct_800B4DA0::fn_addRegion(const Struct_800B5A34& r) {
    if (unk8 >= unk4) {
        int capacity = unk4 + 0x80;
        Struct_800B5A34* grown = (Struct_800B5A34*)malloc(capacity * sizeof(Struct_800B5A34));
        memcpy(grown, unk0, unk4 * sizeof(Struct_800B5A34));
        unk4 = capacity;
        if (unk0 != 0) {
            free(unk0);
        }
        unk0 = grown;
    }
    unk0[unk8++] = r;
    if (unk8 > 1) {
        qsort(unk0, unk8, sizeof(Struct_800B5A34), fn_800B5A24);
    }
}

// 0x800B5B34
// Gets a chunk for a large pool and puts its slots in the pool's ring of free ones
void Struct_800B4DA0::fn_800B5B34(Struct_800B6070* pool) {
    char* mem = (char*)malloc(0x6033);
    Struct_800B5B34* chunk = (Struct_800B5B34*)mem;
    chunk->unk8 = (char*)(((unsigned int)mem + 0x33) & ~0x1F);
    chunk->unk0.unk4 = pool->unk4.unk4;
    chunk->unk0.unk0 = &pool->unk4;
    pool->unk4.unk4->unk0 = &chunk->unk0;
    pool->unk4.unk4 = &chunk->unk0;
    chunk->unk10 = pool;
    chunk->unkC = 0;
    for (int i = 0; i < 0x6000; i += pool->unk0) {
        Struct_800B5B34_Slot* slot = (Struct_800B5B34_Slot*)(chunk->unk8 + i);
        slot->unk8 = chunk;
        slot->unk4 = pool->unkC.unk4;
        slot->unk0 = &pool->unkC;
        pool->unkC.unk4->unk0 = slot;
        pool->unkC.unk4 = slot;
    }
    Struct_800B5A34 region;
    fn_addRegion(region.fn_set(mem, 0x6033, chunk, 2));
}

// 0x800B5CA4
// Sets a medium pool's slot size
void Struct_800B6018::fn_800B5CA4(int size) {
    unk0 = size;
    unk4.unk0 = &unk4;
    unk4.unk4 = &unk4;
    unk18 = 0x3000 / size;
    unkC.unk0 = &unkC;
    unkC.unk4 = &unkC;
}

// 0x800B5CD0
// Gives a slot back to its medium pool
void Struct_800B4DA0::fn_800B5CD0(Struct_800B5B34* chunk, void* p) {
    Struct_800B5B34_Slot* slot = (Struct_800B5B34_Slot*)p;
    Struct_800B5B00* pool = chunk->unk10;
    slot->unk8 = chunk;
    slot->unk4 = pool->unkC.unk4;
    slot->unk0 = &pool->unkC;
    pool->unkC.unk4->unk0 = slot;
    pool->unkC.unk4 = slot;
    chunk->unkC--;
}

// 0x800B5D04
// Gets a chunk for a medium pool and puts its slots in the pool's ring of free ones
void Struct_800B4DA0::fn_800B5D04(Struct_800B6018* pool) {
    char* mem = (char*)malloc(0x3033);
    Struct_800B5B34* chunk = (Struct_800B5B34*)mem;
    chunk->unk8 = (char*)(((unsigned int)mem + 0x33) & ~0x1F);
    chunk->unk0.unk4 = pool->unk4.unk4;
    chunk->unk0.unk0 = &pool->unk4;
    pool->unk4.unk4->unk0 = &chunk->unk0;
    pool->unk4.unk4 = &chunk->unk0;
    chunk->unk10 = pool;
    chunk->unkC = 0;
    for (int i = 0; i < 0x3000; i += pool->unk0) {
        Struct_800B5B34_Slot* slot = (Struct_800B5B34_Slot*)(chunk->unk8 + i);
        slot->unk8 = chunk;
        slot->unk4 = pool->unkC.unk4;
        slot->unk0 = &pool->unkC;
        pool->unkC.unk4->unk0 = slot;
        pool->unkC.unk4 = slot;
    }
    Struct_800B5A34 region;
    fn_addRegion(region.fn_set(mem, 0x3033, chunk, 1));
}

// 0x800B5E74
// Gives a slot back to its small pool
void Struct_800B4DA0::fn_800B5E74(Struct_800B5E88* chunk, void* p) {
    Struct_800B4E78* pool = chunk->unkC;
    *static_cast<void**>(p) = pool->unkC;
    pool->unkC = p;
}

// 0x800B5E88
// Gets a chunk for a small pool and puts its slots in the pool's list of free ones
void Struct_800B4DA0::fn_800B5E88(Struct_800B4E78* pool) {
    char* mem = (char*)malloc(0x182F);
    Struct_800B5E88* chunk = (Struct_800B5E88*)mem;
    chunk->unk8 = (char*)(((unsigned int)mem + 0x2F) & ~0x1F);
    chunk->unk0.unk4 = pool->unk4.unk4;
    chunk->unk0.unk0 = &pool->unk4;
    pool->unk4.unk4->unk0 = &chunk->unk0;
    pool->unk4.unk4 = &chunk->unk0;
    chunk->unkC = pool;
    for (int i = 0; i < 0x1800; i += pool->unk0) {
        void** slot = (void**)(chunk->unk8 + i);
        *slot = pool->unkC;
        pool->unkC = slot;
    }
    Struct_800B5A34 region;
    fn_addRegion(region.fn_set(mem, 0x182F, chunk, 0));
}

// 0x800B5FDC
Struct_800B6018::~Struct_800B6018() {
}

// 0x800B6018
Struct_800B6018::Struct_800B6018() {
    unk4.unk0 = &unk4;
    unk4.unk4 = &unk4;
    unkC.unk0 = &unkC;
    unkC.unk4 = &unkC;
}

// 0x800B6034
Struct_800B6070::~Struct_800B6070() {
}

// 0x800B6070
Struct_800B6070::Struct_800B6070() {
    unk4.unk0 = &unk4;
    unk4.unk4 = &unk4;
    unkC.unk0 = &unkC;
    unkC.unk4 = &unkC;
}
