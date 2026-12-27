#ifndef ENGINE_UNK_8009D3C0_H
#define ENGINE_UNK_8009D3C0_H

// An XML reader (unk_8009D3C0.cpp): it is handed the text piece by piece and calls back for each
// start tag (with its name and attributes), end tag and run of text
struct Struct_8009D594;

struct Struct_8009D3C0 {
    // A start tag (name, then the attributes' names and values, ending in 0), an end tag and text
    /* 0x00 */ void (*unk0)(void* user, const char* name, const char** attributes);
    /* 0x04 */ void (*unk4)(void* user, const char* name);
    /* 0x08 */ void (*unk8)(void* user, const char* text, int length);
    /* 0x0C */ void* unkC;
    /* 0x10 */ Struct_8009D594* unk10;
};

// Makes a reader, and frees one
Struct_8009D3C0* fn_8009D3C0();
void fn_8009D478(Struct_8009D3C0* reader);
// Reads size bytes of text (the last piece if last is set): 0 when the document is done, 1 for
// more, 2 for an error (its message is in the reader)
int fn_8009D594(Struct_8009D3C0* reader, const char* text, unsigned int size, int last);

#endif
