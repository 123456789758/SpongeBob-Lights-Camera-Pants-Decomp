#ifndef ENGINE_SHAREDSTRING_H
#define ENGINE_SHAREDSTRING_H

// The file name is made up (the original's isn't known).
// The engine's string. The names are made up; unknown things keep their address names.

#include "engine/EngineTypes.h"
#include <stdarg.h>

struct String;
template <class T> struct ObjectArray;
typedef ObjectArray<String> StringArray;  // an array of strings

// The engine's string: its characters in a buffer shared by its copies, after a header with the
// number of sharers (-1 while the buffer is handed out), the length and the room. Empty strings
// share one buffer.
class String {
public:
    struct Header {
        void AddRef() { m_refCount++; }

        /* 0x00 */ int m_refCount;
        /* 0x04 */ int m_length;  // length
        /* 0x08 */ int m_capacity;
    };

    // 0x80104A80
    String() {
        m_chars = s_emptyChars;
        GetHeader()->AddRef();
    }
    String(const char* a_string);
    ~String();
    String(const String& a_other);
    String(char a_ch, int a_count);
    String(const char* a_string, int a_length);
    String& operator=(const char* a_string);
    String& operator=(const String& a_other);
    String& operator=(char a_ch);
    String& operator+=(const String& a_other);
    String& operator+=(char a_ch);
    String& operator+=(const char* a_string);
    void Empty();
    // Splits at each a_separator into a_parts (trimmed if a_trim)
    void Split(StringArray* a_parts, char a_separator, bool a_trim) const;
    String Mid(int a_start) const;
    String MidCount(int a_start, int a_count) const;
    String Left(int a_count) const;
    String Right(int a_count) const;
    // From a_start to the end, like Mid
    String Suffix(int a_start) const;
    void ToLower();
    // Take white space off both ends, the end, the start
    void Trim();
    void TrimRight();
    void TrimLeft();
    // Takes a character, or any of the given ones, off the start
    void TrimLeftChar(char a_ch);
    void TrimLeftChars(const char* a_chars);
    // Returns how many were replaced
    int Replace(char a_from, char a_to);
    // Deletes a_count characters from a_start (-1: the rest); returns the new length
    int Delete(int a_start, int a_count);
    // The position of a character, any of a_chars, or a substring (-1 if not found)
    int FindFirst(char a_ch) const;
    int Find(char a_ch, int a_start) const;
    int FindOneOf(const char* a_chars, int a_start) const;
    int FindFirst(const char* a_substring) const;
    int Find(const char* a_substring, int a_start) const;
    // Equal to a_string (NULL counts as empty)
    bool Equals(const char* a_string) const;
    void Format(const char* a_format, ...);
    void FormatV(const char* a_format, va_list a_args);
    // Turns / into \, and lower-cases if a_lower
    void FixSlashes(bool a_lower);
    // A path's file name, the file name without its extension, and the extension
    String GetFilename() const;
    String GetFilenameNoExt() const;
    String GetExtension() const;
    // Replaces a path's extension (NULL: removes it)
    void SetExtension(const char* a_extension);
    // Hands out the buffer to be written, with room for a_length characters; the second also sets
    // the length
    char* GetBuffer(int a_length);
    char* GetBufferSetLength(int a_length);
    // Takes the buffer back, with its length (-1: measured)
    void ReleaseBuffer(int a_length);

    // 0x80069074
    // The characters
    const char* CStr() const { return m_chars; }
    // 0x800C2C58
    Header* GetHeader() { return (Header*)m_chars - 1; }
    int Length() { return GetHeader()->m_length; }
    int Length() const { return ((Header*)m_chars - 1)->m_length; }

    // Points to a new buffer for a_length characters
    void AllocBuffer(int a_length);
    // Drops a reference to a buffer (NULL: its own)
    void Release(Header* a_header);
    // Gives it a buffer of its own if shared, keeping the characters
    void CopyBeforeWrite();
    // The same, with room for a_capacity characters
    void GrowBuffer(int a_capacity);
    // A buffer of its own for a_length characters, not keeping the old ones
    void AllocBeforeWrite(int a_length);
    void Append(const char* a_string, int a_count) {
        if (a_count != 0) {
            int length = a_count + GetHeader()->m_length;
            Header* header = GetHeader();
            if (header->m_refCount > 1 || length > header->m_capacity) {
                AllocBuffer(length);
                memcpy(m_chars, header + 1, header->m_length);
                memcpy(m_chars + header->m_length, a_string, a_count);
                Release(header);
            } else {
                memcpy(m_chars + header->m_length, a_string, a_count);
                GetHeader()->m_length = length;
                m_chars[length] = '\0';
            }
        }
    }

    // An empty string (the empty strings' buffer pointer is laid out like one)
#if AVOID_UB
    // a char pointer isn't a String
    static const String& EmptyString() {
        static const String s_empty;
        return s_empty;
    }
#else
    static const String& EmptyString() { return *(const String*)&s_emptyChars; }
#endif

    // The empty strings' characters
    static char* s_emptyChars;

    /* 0x00 */ char* m_chars;  // the characters, after their Header
};

// The hash of a name, for the tables keyed by name
inline unsigned int Hash(const char* a_name) {
    unsigned int hash = 0;
    for (const unsigned char* cursor = (const unsigned char*)a_name; *cursor != 0; cursor++) {
        hash += (hash << 5) + *cursor;
    }
    return hash;
}

String operator+(const String& a_left, const String& a_right);
String operator+(const String& a_left, const char* a_right);
String operator+(const char* a_left, const String& a_right);

#endif
