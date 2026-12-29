// The file name is made up (the original's isn't known).
// An XML reader: it takes the text a piece at a time, follows it with a state machine and calls
// back for each start tag, end tag and run of text. The names are made up.
#include "engine/files/XmlReader.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Where the reader is in the document
enum XmlState {
    XML_OUTSIDE_TAGS,     // before the root element
    XML_UTF8_MARK_2,      // the second and third bytes of a byte order mark
    XML_UTF8_MARK_3,
    XML_TAG_OPENED,       // after '<'
    XML_TAG_NAME,
    XML_IN_TAG,           // between attributes
    XML_EMPTY_TAG_END,    // after '/' in a start tag
    XML_ATTRIBUTE_NAME,
    XML_ATTRIBUTE_EQUALS,
    XML_ATTRIBUTE_QUOTE,
    XML_ATTRIBUTE_VALUE,
    XML_TEXT,
    XML_TEXT_TAG_OPENED,  // after '<' in text
    XML_END_TAG,          // after "</"
    XML_END_TAG_NAME,
    XML_END_TAG_CLOSE,
    XML_COMMENT_DASH_1,   // after "<!"
    XML_COMMENT_DASH_2,
    XML_COMMENT,
    XML_COMMENT_END_1,
    XML_COMMENT_END_2,
    XML_DECLARATION,      // after "<?"
    XML_DECLARATION_END,
    XML_STOPPED           // never set
};

// A growable run of bytes
struct XmlBytes {
    /* 0x00 */ char* m_data;
    /* 0x04 */ unsigned int m_size;
    /* 0x08 */ unsigned int m_room;

    void Push(int a_byte) {
        if (m_size >= m_room) {
            unsigned int room = m_room >= 0x40 ? m_room * 2 : 0x40;
            char* data = (char*)malloc(room);
#if AVOID_UB
            // nothing to copy the first time, and memcpy takes no null pointer
            if (m_data != 0) {
                memcpy(data, m_data, m_size);
            }
#else
            memcpy(data, m_data, m_size);
#endif
            if (m_data != 0) {
                free(m_data);
            }
            m_data = data;
            m_room = room;
        }
        m_data[m_size++] = a_byte;
    }
    void Free() {
        if (m_data != 0) {
            free(m_data);
        }
        memset(this, 0, sizeof(*this));
    }
};

struct XmlReaderAttribute {
    /* 0x00 */ XmlBytes m_name;
    /* 0x0C */ XmlBytes m_value;

    // Empties the name and the value
    void Clear() {
        m_name.m_size = 0;
        m_value.m_size = 0;
    }
    void Free() {
        m_name.Free();
        m_value.Free();
    }
};

struct XmlReaderState {
    /* 0x00 */ XmlReader* m_reader;
    // The open tags (a hash of each one's name), the last one opened at the end
    /* 0x04 */ unsigned int* m_tags;
    /* 0x08 */ unsigned int m_tagCount;
    /* 0x0C */ unsigned int m_tagRoom;
    // The text it is reading, and where it is in it
    /* 0x10 */ const char* m_input;
    /* 0x14 */ unsigned int m_inputPos;
    /* 0x18 */ unsigned int m_inputSize;
    /* 0x1C */ unsigned int m_line;
    /* 0x20 */ unsigned int m_column;
    /* 0x24 */ int m_state;  // XmlState
    // The text between tags, and the tag name
    /* 0x28 */ XmlBytes m_characters;
    /* 0x34 */ XmlBytes m_name;
    /* 0x40 */ int m_isDone;  // the root element has been closed
    // The attributes (and their names and values, as an array for the callback), how many and how
    // many there is room for
    /* 0x44 */ XmlReaderAttribute* m_attributes;
    /* 0x48 */ const char** m_attributeList;
    /* 0x4C */ unsigned int m_attributeCount;
    /* 0x50 */ unsigned int m_attributeRoom;
    /* 0x54 */ char m_error[0x80];

    // Reads the next character (returns 1 if there is none)
    int GetChar(unsigned int& a_character) {
        if (m_inputPos >= m_inputSize) {
            return 1;
        }
        a_character = m_input[m_inputPos++];
        if (a_character == '\n') {
            m_line++;
            m_column = 0;
        } else {
            m_column++;
        }
        return 0;
    }
    // Opens a tag
    void PushTag() {
        if (m_tagCount >= m_tagRoom) {
            unsigned int room = m_tagRoom + 16;
            unsigned int* tags = (unsigned int*)malloc(room * sizeof(unsigned int));
#if AVOID_UB
            if (m_tags != 0) {
                memcpy(tags, m_tags, m_tagCount * sizeof(unsigned int));
            }
#else
            memcpy(tags, m_tags, m_tagCount * sizeof(unsigned int));
#endif
            if (m_tags != 0) {
                free(m_tags);
            }
            m_tags = tags;
            m_tagRoom = room;
        }
        m_tagCount++;
    }
    unsigned int* TopTag() {
        if (m_tagCount != 0) {
            return &m_tags[m_tagCount - 1];
        }
        return 0;
    }
    // Takes the last open tag off
    unsigned int* PopTag() {
        if (m_tagCount > 1) {
            return &m_tags[--m_tagCount];
        }
        if (m_tagCount != 0) {
            m_isDone = 1;
            return &m_tags[--m_tagCount];
        }
        return 0;
    }
    // Frees everything it holds, and itself
    void Destroy() {
        if (m_tags != 0) {
            free(m_tags);
        }
        m_characters.Free();
        m_name.Free();
        for (unsigned int i = 0; i < m_attributeRoom; i++) {
            m_attributes[i].Free();
        }
        if (m_attributes != 0) {
            free(m_attributes);
        }
        if (m_attributeList != 0) {
            free(m_attributeList);
        }
        free(this);
    }
    XmlReaderAttribute* LastAttribute() {
        return m_attributeCount != 0 ? &m_attributes[m_attributeCount - 1] : 0;
    }
    // Starts a new attribute
    XmlReaderAttribute* NewAttribute() {
        if (m_attributeCount >= m_attributeRoom) {
            unsigned int room = m_attributeRoom + 8;
            XmlReaderAttribute* attributes = (XmlReaderAttribute*)malloc(room * sizeof(XmlReaderAttribute));
#if AVOID_UB
            if (m_attributes != 0) {
                memcpy(attributes, m_attributes, m_attributeCount * sizeof(XmlReaderAttribute));
            }
#else
            memcpy(attributes, m_attributes, m_attributeCount * sizeof(XmlReaderAttribute));
#endif
            for (unsigned int i = m_attributeCount; i < room; i++) {
                memset(&attributes[i].m_name, 0, sizeof(attributes[i].m_name));
                memset(&attributes[i].m_value, 0, sizeof(attributes[i].m_value));
            }
            if (m_attributes != 0) {
                free(m_attributes);
            }
            m_attributes = attributes;
            m_attributeRoom = room;
            if (m_attributeList != 0) {
                free(m_attributeList);
            }
            m_attributeList = (const char**)malloc((room * 2 + 1) * sizeof(char*));
        }
        m_attributes[m_attributeCount].Clear();
        return &m_attributes[m_attributeCount++];
    }
};

// The characters in a name, and white space
#define IS_SPACE(c) ((c) == ' ' || (c) == '\r' || (unsigned char)((c) - 9) <= 1)
#define IS_NAME_START(c) (((c) >= 'a' && (c) <= 'z') || ((c) >= 'A' && (c) <= 'Z') || (c) == '_' || (c) == ':')
#define IS_NAME_CHAR(c) \
    (((c) >= 'a' && (c) <= 'z') || ((c) >= 'A' && (c) <= 'Z') || ((c) >= '0' && (c) <= '9') || (c) == '_' || \
     (c) == '-' || (c) == ':' || (c) == '.')

// A name's hash (case does not matter)
static inline unsigned int HashName(const char* a_name) {
    const unsigned char* cursor = (const unsigned char*)a_name;
    unsigned int hash = 0;
    for (; *cursor != 0; cursor++) {
        unsigned int character = *cursor;
        hash = (unsigned char)(character - (character & (character >> 1) & 0x20)) + hash * 0x83;
    }
    return hash;
}

// 0x8009D3C0
XmlReader* XmlCreateReader() {
    XmlReader* reader = (XmlReader*)malloc(sizeof(XmlReader));
    XmlReaderState* state = (XmlReaderState*)malloc(sizeof(XmlReaderState));
    memset(state, 0, sizeof(*state));
    memset(&state->m_characters, 0, sizeof(state->m_characters));
    memset(&state->m_name, 0, sizeof(state->m_name));
    state->m_line = 1;
    state->m_column = 0;
    state->m_state = XML_OUTSIDE_TAGS;
    state->m_attributeList = (const char**)malloc(sizeof(char*));
    state->m_attributeCount = 0;
    memset(reader, 0, sizeof(*reader));
    state->m_reader = reader;
    reader->m_state = state;
    return reader;
}

// 0x8009D478
void XmlFreeReader(XmlReader* a_reader) {
    XmlReaderState* state = a_reader->m_state;
    if (state != 0) {
        state->Destroy();
    }
    free(a_reader);
}

// Whether there is nothing but white space
static inline int IsBlank(const char* a_text) {
    int blank = 1;
    for (; *a_text != 0; a_text++) {
        if (!IS_SPACE(*a_text)) {
            blank = 0;
            break;
        }
    }
    return blank;
}

// A start tag's name is read: its hash is kept with the open tag
static inline void EndName(XmlReaderState* a_state) {
    a_state->m_name.Push(0);
    *a_state->TopTag() = HashName(a_state->m_name.m_data);
    a_state->m_state = XML_IN_TAG;
}

// Calls back for a start tag
static inline void CallStartTag(XmlReaderState* a_state) {
    if (a_state->m_reader->m_startTag != 0) {
        unsigned int i = 0;
        unsigned int count = 0;
        for (; i < a_state->m_attributeCount; i++) {
            a_state->m_attributeList[count++] = a_state->m_attributes[i].m_name.m_data;
            a_state->m_attributeList[count++] = a_state->m_attributes[i].m_value.m_data;
        }
        a_state->m_attributeList[count] = 0;
        a_state->m_reader->m_startTag(a_state->m_reader->m_user, a_state->m_name.m_data,
                                      a_state->m_attributeList);
    }
}

// After a tag or comment: text, or if no tag has been opened, what comes before the root
static inline void AfterTag(XmlReaderState* a_state, unsigned int* a_top) {
    if (a_top != 0) {
        a_state->m_characters.m_size = 0;
        a_state->m_state = XML_TEXT;
    } else {
        a_state->m_state = XML_OUTSIDE_TAGS;
    }
}

// 0x8009D594
int XmlParse(XmlReader* a_reader, const char* a_text, unsigned int a_size, int a_isLast) {
    XmlReaderState* state = a_reader->m_state;
    XmlReaderAttribute* attribute = state->LastAttribute();
    unsigned int character;
    int readNext = true;  // cleared to have a state look at the character again
    state->m_input = a_text;
    state->m_inputSize = a_size;
    state->m_inputPos = 0;
    while (state->m_state != XML_STOPPED) {
        if (readNext) {
            if (state->GetChar(character)) {
                if (a_isLast) {
                    if (state->m_isDone != 0) {
                        return XML_DONE;
                    }
                    sprintf(state->m_error, "expecting '<' line %d, col %d", state->m_line, state->m_column);
                    return XML_ERROR;
                }
                return XML_MORE;
            }
        }
        readNext = true;
        switch (state->m_state) {
        case XML_OUTSIDE_TAGS:
            if (character == '<') {
                state->m_state = XML_TAG_OPENED;
            } else if (character == 0xEF && state->m_line == 1 && state->m_column == 1) {
                state->m_state = XML_UTF8_MARK_2;
            } else if (!IS_SPACE(character)) {
                sprintf(state->m_error, "expecting '<' line %d, col %d", state->m_line, state->m_column);
                return XML_ERROR;
            }
            break;
        case XML_UTF8_MARK_2:
            if (character != 0xBB) {
                sprintf(state->m_error, "bad utf8 header");
                return XML_ERROR;
            }
            state->m_state = XML_UTF8_MARK_3;
            break;
        case XML_UTF8_MARK_3:
            if (character != 0xBF) {
                sprintf(state->m_error, "bad utf8 header");
                return XML_ERROR;
            }
            state->m_state = XML_OUTSIDE_TAGS;
            break;
        case XML_TAG_OPENED:
            state->m_name.m_size = 0;
            state->m_attributeCount = 0;
            if (IS_NAME_START(character)) {
                state->PushTag();
                state->m_name.Push(character);
                state->m_state = XML_TAG_NAME;
            } else if (character == '?') {
                if (state->TopTag() != 0) {
                    sprintf(state->m_error, "unexpected '?' line %d, col %d", state->m_line, state->m_column);
                    return XML_ERROR;
                }
                state->m_state = XML_DECLARATION;
            } else if (character == '!') {
                state->m_state = XML_COMMENT_DASH_1;
            } else {
                sprintf(state->m_error, "invalid name start '%c' line %d, col %d",
                        character, state->m_line, state->m_column);
                return XML_ERROR;
            }
            break;
        case XML_TAG_NAME:
            if (IS_NAME_CHAR(character)) {
                state->m_name.Push(character);
            } else if (character == ' ' || character == '\r' || character == '\n' || character == '\t') {
                EndName(state);
            } else if (character == '/' || character == '>') {
                readNext = false;
                EndName(state);
            } else {
                sprintf(state->m_error, "unexpected character '%c' line %d, col %d",
                        character, state->m_line, state->m_column);
                return XML_ERROR;
            }
            break;
        case XML_IN_TAG:
            if (character == '>') {
                CallStartTag(state);
                state->m_characters.m_size = 0;
                state->m_state = XML_TEXT;
            } else if (character == '/') {
                state->m_state = XML_EMPTY_TAG_END;
            } else if (IS_NAME_START(character)) {
                attribute = state->NewAttribute();
                attribute->m_name.Push(character);
                state->m_state = XML_ATTRIBUTE_NAME;
            } else if (!IS_SPACE(character)) {
                sprintf(state->m_error, "unexpected character '%c' line %d, col %d",
                        character, state->m_line, state->m_column);
                return XML_ERROR;
            }
            break;
        case XML_EMPTY_TAG_END:
            if (character == '>') {
                CallStartTag(state);
                if (state->m_reader->m_endTag != 0) {
                    state->m_reader->m_endTag(state->m_reader->m_user, state->m_name.m_data);
                }
                AfterTag(state, state->PopTag());
            } else {
                sprintf(state->m_error, "expecting '>' line %d, col %d", state->m_line, state->m_column);
                return XML_ERROR;
            }
            break;
        case XML_TEXT:
            if (character == '<') {
                state->m_characters.Push(0);
                if (state->m_reader->m_text != 0) {
                    if (!IsBlank(state->m_characters.m_data)) {
                        state->m_reader->m_text(state->m_reader->m_user, state->m_characters.m_data,
                                                state->m_characters.m_size - 1);
                    }
                }
                state->m_state = XML_TEXT_TAG_OPENED;
            } else {
                state->m_characters.Push(character);
            }
            break;
        case XML_TEXT_TAG_OPENED:
            if (character == '/') {
                state->m_state = XML_END_TAG;
            } else {
                readNext = false;
                state->m_state = XML_TAG_OPENED;
            }
            break;
        case XML_ATTRIBUTE_NAME:
            if (IS_NAME_CHAR(character)) {
                attribute->m_name.Push(character);
            } else if (character == ' ' || character == '\r' || character == '\n' || character == '\t') {
                attribute->m_name.Push(0);
                state->m_state = XML_ATTRIBUTE_EQUALS;
            } else if (character == '=') {
                attribute->m_name.Push(0);
                state->m_state = XML_ATTRIBUTE_QUOTE;
            } else {
                sprintf(state->m_error, "expecting '=' line %d, col %d", state->m_line, state->m_column);
                return XML_ERROR;
            }
            break;
        case XML_ATTRIBUTE_EQUALS:
            if (character == '=') {
                state->m_state = XML_ATTRIBUTE_QUOTE;
            } else if (!IS_SPACE(character)) {
                sprintf(state->m_error, "expecting '=' line %d, col %d", state->m_line, state->m_column);
                return XML_ERROR;
            }
            break;
        case XML_ATTRIBUTE_QUOTE:
            if (character == '"') {
                state->m_state = XML_ATTRIBUTE_VALUE;
            } else if (!IS_SPACE(character)) {
                sprintf(state->m_error, "expecting '\"' line %d, col %d", state->m_line, state->m_column);
                return XML_ERROR;
            }
            break;
        case XML_ATTRIBUTE_VALUE:
            if (character == '"') {
                attribute->m_value.Push(0);
                state->m_state = XML_IN_TAG;
            } else {
                attribute->m_value.Push(character);
            }
            break;
        case XML_END_TAG:
            state->m_name.m_size = 0;
            if (IS_NAME_START(character)) {
                state->m_name.Push(character);
                state->m_state = XML_END_TAG_NAME;
            } else {
                sprintf(state->m_error, "unexpected char '%c' line %d, col %d",
                        character, state->m_line, state->m_column);
                return XML_ERROR;
            }
            break;
        case XML_END_TAG_NAME:
            if (IS_NAME_CHAR(character)) {
                state->m_name.Push(character);
                break;
            }
            state->m_name.Push(0);
            readNext = false;
            {
                unsigned int* top = state->TopTag();
                if (top == 0 || *top != HashName(state->m_name.m_data)) {
                    //! @bug: a wrong end tag named with over about 70 characters overflows m_error. Nothing uses
                    //! this: the game's files have no wrong end tags
#if AVOID_UB || FIX_BUGS
                    snprintf(state->m_error, sizeof(state->m_error),
                             "end tag %s does not match start tag, line %d, col %d",
                             state->m_name.m_data, state->m_line, state->m_column);
#else
                    sprintf(state->m_error, "end tag %s does not match start tag, line %d, col %d",
                            state->m_name.m_data, state->m_line, state->m_column);
#endif
                    return XML_ERROR;
                }
            }
            state->m_state = XML_END_TAG_CLOSE;
            break;
        case XML_END_TAG_CLOSE:
            if (character == '>') {
                if (state->m_reader->m_endTag != 0) {
                    state->m_reader->m_endTag(state->m_reader->m_user, state->m_name.m_data);
                }
                AfterTag(state, state->PopTag());
            } else if (!IS_SPACE(character)) {
                sprintf(state->m_error, "unexpected char '%c' line %d, col %d",
                        character, state->m_line, state->m_column);
                return XML_ERROR;
            }
            break;
        case XML_COMMENT_DASH_1:
            if (character != '-') {
                sprintf(state->m_error, "expecting '-' line %d, col %d", state->m_line, state->m_column);
                return XML_ERROR;
            }
            state->m_state = XML_COMMENT_DASH_2;
            break;
        case XML_COMMENT_DASH_2:
            if (character != '-') {
                sprintf(state->m_error, "expecting '-' line %d, col %d", state->m_line, state->m_column);
                return XML_ERROR;
            }
            state->m_state = XML_COMMENT;
            break;
        case XML_COMMENT:
            if (character == '-') {
                state->m_state = XML_COMMENT_END_1;
            }
            break;
        case XML_COMMENT_END_1:
            if (character == '-') {
                state->m_state = XML_COMMENT_END_2;
            } else {
                state->m_state = XML_COMMENT;
            }
            break;
        case XML_COMMENT_END_2:
            if (character == '>') {
                AfterTag(state, state->TopTag());
            } else {
                state->m_state = XML_COMMENT;
            }
            break;
        case XML_DECLARATION:
            if (character == '?') {
                state->m_state = XML_DECLARATION_END;
            }
            break;
        case XML_DECLARATION_END:
            if (character == '>') {
                state->m_state = XML_OUTSIDE_TAGS;
            } else {
                state->m_state = XML_DECLARATION;
            }
            break;
        default:
            sprintf(state->m_error, "internal error");
            return XML_ERROR;
        }
    }
    return XML_ERROR;
}
