// The file name is made up (the original's isn't known).
// Text drawn straight into a frame buffer, and the memory manager (pools of fixed-size slots and the
// heap holding them, declared in HVQM4PlayerEx.h). The names are made up; unknown things keep their
// address names.
#include "game/movies/HVQM4PlayerEx.h"
#include "engine/animation/AnimControllerEntry.h"
#include "dolphin/os.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// A colour as Y, U and V
struct TextColor {
    /* 0x00 */ int m_y;
    /* 0x04 */ int m_u;
    /* 0x08 */ int m_v;
};

// a_column and a_row are in characters
void DrawTextToFrameBuffer(const unsigned short& a_column, const unsigned short& a_row, const char* a_text,
                           const unsigned int* a_font);

// Glyphs from the space on: a word per row, a nibble per pixel
unsigned int g_frameBufferFont[96][8] ATTRIBUTE_ALIGN(32) = {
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

TextColor g_textColors[8] = {
    {180, 128, 128},
    {162, 44, 142},
    {131, 156, 44},
    {112, 72, 58},
    {84, 184, 198},
    {65, 100, 212},
    {35, 212, 114},
    {16, 128, 128},
};

// The text colour as two YUV422 words, the frame buffer and its width and size
unsigned short g_textPixelYV;
unsigned short g_textPixelYU;
int g_textBufferWidth;
unsigned char* g_textBuffer;
int g_textBufferSize;
char g_isHeapBusy;  // set while the heap is at work

// 0x800B4B0C
// The size is in bytes
void SetTextBufferSize(int a_width, int a_size) {
    g_textBufferWidth = a_width;
    g_textBufferSize = a_size;
}

// 0x800B4B18
void SetTextBuffer(unsigned char* a_buffer) {
    g_textBuffer = a_buffer;
}

// 0x800B4B20
void DrawFrameBufferText(unsigned short a_column, unsigned short a_row, const char* a_format, ...) {
    char buffer[256];
    va_list args;
    va_start(args, format);
    vsprintf(buffer, a_format, args);
    va_end(args);
    DrawTextToFrameBuffer(a_column, a_row, buffer, g_frameBufferFont[0]);
}

// 0x800B4BD4
void SetFrameBufferTextColor(int a_color) {
    int luma = g_textColors[a_color].m_y << 8;
    g_textPixelYU = luma + g_textColors[a_color].m_u;
    g_textPixelYV = luma + g_textColors[a_color].m_v;
}

// 0x800B4C08
void ClearFrameBuffer(int a_color) {
    int luma = g_textColors[a_color].m_y;
    int chromaU = g_textColors[a_color].m_u;
    int chromaV = g_textColors[a_color].m_v;
    unsigned int pixel = (luma << 24) + (chromaU << 16) + (luma << 8) + chromaV;
    for (unsigned int* cursor = (unsigned int*)g_textBuffer;
         cursor < (unsigned int*)(g_textBuffer + g_textBufferSize); cursor++) {
        *cursor = pixel;
    }
}

// 0x800B4C64
// Draws 8x8 glyphs, each pixel as 2x2 on the screen. Hand-written assembly in the original.
#ifdef __MWERKS__  // clang (the editor) can't parse CodeWarrior's asm functions
asm void DrawTextToFrameBuffer(const unsigned short& a_column, const unsigned short& a_row, const char* a_text,
                               const unsigned int* a_font) {
    nofralloc
    stwu r1, -0x60(r1)
    mr r8, r5
    lis r7, g_textBufferWidth@ha
    stmw r14, 0x18(r1)
    subi r8, r8, 0x1
    stw r6, 0xc(r1)
    stw r5, 0x8(r1)
    lhz r6, 0x0(r4)
    lwz r9, g_textBufferWidth@l(r7)
    lis r7, g_textBuffer@ha
    slwi r6, r6, 5
    lhz r5, 0x0(r3)
    mullw r9, r6, r9
    lwz r10, g_textBuffer@l(r7)
    lis r7, g_textPixelYU@ha
    slwi r5, r5, 5
    lhz r6, g_textPixelYU@l(r7)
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
MemoryManager::MemoryManager() {
    m_regions = 0;
    Reset();
}

// 0x800B4E3C
SmallPool::~SmallPool() {
}

// 0x800B4E78
SmallPool::SmallPool() {
    m_chunks.m_next = &m_chunks;
    m_chunks.m_prev = &m_chunks;
}

// 0x800B4E88
MemoryManager::~MemoryManager() {
    Reset();
}

// 0x800B4F20
// Frees all chunks and sets the pools' slot sizes
void MemoryManager::Reset() {
    if (m_regions != 0) {
        for (int i = 0; i < m_regionCount; i++) {
            free((void*)m_regions[i].m_start);
        }
        free(m_regions);
        m_regions = 0;
    }
    m_regionCapacity = 0;
    m_regionCount = 0;
    m_smallPools[0].Init(8);
    m_smallPools[1].Init(0x10);
    m_smallPools[2].Init(0x20);
    m_smallPools[3].Init(0x30);
    m_smallPools[4].Init(0x40);
    m_mediumPools[0].Init(0x60);
    m_mediumPools[1].Init(0x80);
    m_mediumPools[2].Init(0xC0);
    m_mediumPools[3].Init(0x100);
    m_mediumPools[4].Init(0x180);
    m_mediumPools[5].Init(0x200);
    m_largePools[0].Init(0x300);
    m_largePools[1].Init(0x400);
    m_largePools[2].Init(0x600);
    m_largePools[3].Init(0x800);
    m_largePools[4].Init(0xC00);
    m_largePools[5].Init(0x1000);
    m_largePools[6].Init(0x1800);
}

// 0x800B50C0
// From the pool for the size; from malloc (with a header) over 0x1800 bytes, or over 0x200 if
// a_flags lacks MEM_LARGE_POOLS
void* MemoryManager::Alloc(unsigned long a_size, int a_flags) {
    void* block;
    g_isHeapBusy = 1;
    if (a_size == 0) {
        a_size = 1;
    }
    int last = a_size - 1;
    if (last & ~0x3F) {
        if (last & ~0xFF) {
            if (last > 0x17F) {
                if (last & ~0x1FF) {
                    if (a_flags == 0 || last > 0x17FF) {
                        char* raw = (char*)malloc(a_size + 0x28);
                        char* aligned = (char*)(((unsigned int)raw + 0x27) & ~0x1F);
                        HeapBlockHeader* header = (HeapBlockHeader*)aligned - 1;
                        header->m_raw = raw;
                        header->m_size = a_size;
                        block = aligned;
                    } else if (last > 0x7FF) {
                        if (last > 0xFFF) {
                            block = TakeLarge(&m_largePools[6]);
                        } else if (last > 0xBFF) {
                            block = TakeLarge(&m_largePools[5]);
                        } else {
                            block = TakeLarge(&m_largePools[4]);
                        }
                    } else if (last > 0x3FF) {
                        if (last > 0x5FF) {
                            block = TakeLarge(&m_largePools[3]);
                        } else {
                            block = TakeLarge(&m_largePools[2]);
                        }
                    } else if (last > 0x2FF) {
                        block = TakeLarge(&m_largePools[1]);
                    } else {
                        block = TakeLarge(&m_largePools[0]);
                    }
                } else {
                    block = TakeMedium(&m_mediumPools[5]);
                }
            } else {
                block = TakeMedium(&m_mediumPools[4]);
            }
        } else if (last & ~0x7F) {
            if (last > 0xBF) {
                block = TakeMedium(&m_mediumPools[3]);
            } else {
                block = TakeMedium(&m_mediumPools[2]);
            }
        } else if (last > 0x5F) {
            block = TakeMedium(&m_mediumPools[1]);
        } else {
            block = TakeMedium(&m_mediumPools[0]);
        }
    } else if (last & ~0x1F) {
        if (last > 0x2F) {
            block = TakeSmall(&m_smallPools[4]);
        } else {
            block = TakeSmall(&m_smallPools[3]);
        }
    } else if (last & ~0xF) {
        block = TakeSmall(&m_smallPools[2]);
    } else if (last & ~0x7) {
        block = TakeSmall(&m_smallPools[1]);
    } else {
        block = TakeSmall(&m_smallPools[0]);
    }
    g_isHeapBusy = 0;
    return block;
}

// 0x800B576C
// Keeps the block if the new size fits, else moves its contents; size 0 frees it
void* MemoryManager::Realloc(void* a_block, int a_size, int a_flags) {
    g_isHeapBusy = 1;
    HeapRegion* region = FindRegion((unsigned int)a_block);
    if (region != 0) {
        int kind = region->m_kind;
        int capacity;
        if (kind == 0) {
            capacity = region->m_smallChunk->m_pool->m_slotSize;
        } else if (kind == 1) {
            capacity = region->m_chunk->m_pool->m_slotSize;
        } else {
            capacity = region->m_chunk->m_pool->m_slotSize;
        }
        if (a_size == 0) {
            if (kind == 0) {
                FreeSmall(region->m_smallChunk, a_block);
            } else if (kind == 1) {
                FreeMedium(region->m_chunk, a_block);
            } else {
                FreeLarge(region->m_chunk, a_block);
            }
            g_isHeapBusy = 0;
            return 0;
        }
        if (a_size <= capacity) {
            g_isHeapBusy = 0;
            return a_block;
        }
        g_isHeapBusy = 0;
        void* moved = Alloc(a_size, a_flags);
        g_isHeapBusy = 1;
        memcpy(moved, a_block, capacity < a_size ? capacity : a_size);
        g_isHeapBusy = 0;
        Free(a_block);
        return moved;
    }
    // A block from malloc
    int capacity = 0;
    char* raw = 0;
    if (a_block != 0) {
        raw = ((HeapBlockHeader*)a_block - 1)->m_raw;
        capacity = ((HeapBlockHeader*)a_block - 1)->m_size;
    }
    if (a_size == 0) {
        if (raw != 0) {
            free(raw);
        }
        g_isHeapBusy = 0;
        return 0;
    }
    if (a_size <= capacity) {
        g_isHeapBusy = 0;
        return a_block;
    }
    g_isHeapBusy = 0;
    void* moved = Alloc(a_size, a_flags);
    g_isHeapBusy = 1;
    memcpy(moved, a_block, capacity < a_size ? capacity : a_size);
    if (raw != 0) {
        free(raw);
    }
    g_isHeapBusy = 0;
    return moved;
}

// 0x800B5974
void MemoryManager::Free(void* a_block) {
    if (a_block == 0) {
        return;
    }
    g_isHeapBusy = 1;
    HeapRegion* region = FindRegion((unsigned int)a_block);
    if (region != 0) {
        if (region->m_kind == 0) {
            FreeSmall(region->m_smallChunk, a_block);
        } else if (region->m_kind == 1) {
            FreeMedium(region->m_chunk, a_block);
        } else {
            FreeLarge(region->m_chunk, a_block);
        }
    } else {
        free(((HeapBlockHeader*)a_block - 1)->m_raw);
    }
    g_isHeapBusy = 0;
}

// 0x800B5A20
// Empty
void MemoryManager::Check() {
}

// 0x800B5A24
// Orders regions by start address
static int CompareRegions(const void* a_first, const void* a_second) {
    return *(const int*)a_first - *(const int*)a_second;
}

// 0x800B5A34
// Binary search of the region table
HeapRegion* MemoryManager::FindRegion(unsigned int a_address) {
    int low = 0;
    int high = m_regionCount - 1;
    if (m_regionCount == 0) {
        return 0;
    }
    if (a_address < m_regions[0].m_start) {
        return 0;
    }
    if (a_address >= m_regions[high].m_end) {
        return 0;
    }
    while (high >= low) {
        int mid = (low + high) >> 1;
        HeapRegion* region = &m_regions[mid];
        if (a_address >= region->m_start && a_address < region->m_end) {
            return region;
        }
        if (a_address < region->m_start) {
            high = mid - 1;
        } else {
            low = mid + 1;
        }
    }
    return 0;
}

// 0x800B5AD4
void LargePool::Init(int a_size) {
    m_slotSize = a_size;
    m_chunks.m_next = &m_chunks;
    m_chunks.m_prev = &m_chunks;
    m_slotsPerChunk = 0x6000 / a_size;
    m_freeSlots.m_next = &m_freeSlots;
    m_freeSlots.m_prev = &m_freeSlots;
}

// 0x800B5B00
void MemoryManager::FreeLarge(PoolChunk* a_chunk, void* a_slot) {
    PoolSlot* slot = (PoolSlot*)a_slot;
    SlotPool* pool = a_chunk->m_pool;
    slot->m_chunk = a_chunk;
    slot->m_prev = pool->m_freeSlots.m_prev;
    slot->m_next = &pool->m_freeSlots;
    pool->m_freeSlots.m_prev->m_next = slot;
    pool->m_freeSlots.m_prev = slot;
    a_chunk->m_used--;
}

// Keeps the table sorted, growing it by 0x80
inline void MemoryManager::AddRegion(const HeapRegion& a_region) {
    if (m_regionCount >= m_regionCapacity) {
        int capacity = m_regionCapacity + 0x80;
        HeapRegion* grown = (HeapRegion*)malloc(capacity * sizeof(HeapRegion));
        memcpy(grown, m_regions, m_regionCapacity * sizeof(HeapRegion));
        m_regionCapacity = capacity;
        if (m_regions != 0) {
            free(m_regions);
        }
        m_regions = grown;
    }
    m_regions[m_regionCount++] = a_region;
    if (m_regionCount > 1) {
        qsort(m_regions, m_regionCount, sizeof(HeapRegion), CompareRegions);
    }
}

// 0x800B5B34
// A new chunk for a large pool
void MemoryManager::AddLargeChunk(LargePool* a_pool) {
    char* memory = (char*)malloc(0x6033);
    PoolChunk* chunk = (PoolChunk*)memory;
    chunk->m_slots = (char*)(((unsigned int)memory + 0x33) & ~0x1F);
    chunk->m_link.m_prev = a_pool->m_chunks.m_prev;
    chunk->m_link.m_next = &a_pool->m_chunks;
    a_pool->m_chunks.m_prev->m_next = &chunk->m_link;
    a_pool->m_chunks.m_prev = &chunk->m_link;
    chunk->m_pool = a_pool;
    chunk->m_used = 0;
    for (int i = 0; i < 0x6000; i += a_pool->m_slotSize) {
        PoolSlot* slot = (PoolSlot*)(chunk->m_slots + i);
        slot->m_chunk = chunk;
        slot->m_prev = a_pool->m_freeSlots.m_prev;
        slot->m_next = &a_pool->m_freeSlots;
        a_pool->m_freeSlots.m_prev->m_next = slot;
        a_pool->m_freeSlots.m_prev = slot;
    }
    HeapRegion region;
    AddRegion(region.Set(memory, 0x6033, chunk, 2));
}

// 0x800B5CA4
void MediumPool::Init(int a_size) {
    m_slotSize = a_size;
    m_chunks.m_next = &m_chunks;
    m_chunks.m_prev = &m_chunks;
    m_slotsPerChunk = 0x3000 / a_size;
    m_freeSlots.m_next = &m_freeSlots;
    m_freeSlots.m_prev = &m_freeSlots;
}

// 0x800B5CD0
void MemoryManager::FreeMedium(PoolChunk* a_chunk, void* a_slot) {
    PoolSlot* slot = (PoolSlot*)a_slot;
    SlotPool* pool = a_chunk->m_pool;
    slot->m_chunk = a_chunk;
    slot->m_prev = pool->m_freeSlots.m_prev;
    slot->m_next = &pool->m_freeSlots;
    pool->m_freeSlots.m_prev->m_next = slot;
    pool->m_freeSlots.m_prev = slot;
    a_chunk->m_used--;
}

// 0x800B5D04
// A new chunk for a medium pool
void MemoryManager::AddMediumChunk(MediumPool* a_pool) {
    char* memory = (char*)malloc(0x3033);
    PoolChunk* chunk = (PoolChunk*)memory;
    chunk->m_slots = (char*)(((unsigned int)memory + 0x33) & ~0x1F);
    chunk->m_link.m_prev = a_pool->m_chunks.m_prev;
    chunk->m_link.m_next = &a_pool->m_chunks;
    a_pool->m_chunks.m_prev->m_next = &chunk->m_link;
    a_pool->m_chunks.m_prev = &chunk->m_link;
    chunk->m_pool = a_pool;
    chunk->m_used = 0;
    for (int i = 0; i < 0x3000; i += a_pool->m_slotSize) {
        PoolSlot* slot = (PoolSlot*)(chunk->m_slots + i);
        slot->m_chunk = chunk;
        slot->m_prev = a_pool->m_freeSlots.m_prev;
        slot->m_next = &a_pool->m_freeSlots;
        a_pool->m_freeSlots.m_prev->m_next = slot;
        a_pool->m_freeSlots.m_prev = slot;
    }
    HeapRegion region;
    AddRegion(region.Set(memory, 0x3033, chunk, 1));
}

// 0x800B5E74
void MemoryManager::FreeSmall(SmallPoolChunk* a_chunk, void* a_slot) {
    SmallPool* pool = a_chunk->m_pool;
    *static_cast<void**>(a_slot) = pool->m_freeSlots;
    pool->m_freeSlots = a_slot;
}

// 0x800B5E88
// A new chunk for a small pool
void MemoryManager::AddSmallChunk(SmallPool* a_pool) {
    char* memory = (char*)malloc(0x182F);
    SmallPoolChunk* chunk = (SmallPoolChunk*)memory;
    chunk->m_slots = (char*)(((unsigned int)memory + 0x2F) & ~0x1F);
    chunk->m_link.m_prev = a_pool->m_chunks.m_prev;
    chunk->m_link.m_next = &a_pool->m_chunks;
    a_pool->m_chunks.m_prev->m_next = &chunk->m_link;
    a_pool->m_chunks.m_prev = &chunk->m_link;
    chunk->m_pool = a_pool;
    for (int i = 0; i < 0x1800; i += a_pool->m_slotSize) {
        void** slot = (void**)(chunk->m_slots + i);
        *slot = a_pool->m_freeSlots;
        a_pool->m_freeSlots = slot;
    }
    HeapRegion region;
    AddRegion(region.Set(memory, 0x182F, chunk, 0));
}

// 0x800B5FDC
MediumPool::~MediumPool() {
}

// 0x800B6018
MediumPool::MediumPool() {
    m_chunks.m_next = &m_chunks;
    m_chunks.m_prev = &m_chunks;
    m_freeSlots.m_next = &m_freeSlots;
    m_freeSlots.m_prev = &m_freeSlots;
}

// 0x800B6034
LargePool::~LargePool() {
}

// 0x800B6070
LargePool::LargePool() {
    m_chunks.m_next = &m_chunks;
    m_chunks.m_prev = &m_chunks;
    m_freeSlots.m_next = &m_freeSlots;
    m_freeSlots.m_prev = &m_freeSlots;
}
