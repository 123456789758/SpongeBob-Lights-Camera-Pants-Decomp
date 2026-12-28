#ifndef ENGINE_XMLREADER_H
#define ENGINE_XMLREADER_H

// The file name is made up (the original's isn't known).
// An XML reader (XmlReader.cpp): it is handed the text piece by piece and calls back for each
// start tag (with its name and attributes), end tag and run of text. The names are made up.

struct XmlReaderState;

// What XmlParse returns
enum XmlParseResult {
    XML_DONE,  // the document is complete
    XML_MORE,  // it needs more text
    XML_ERROR  // the message is in the reader's state
};

struct XmlReader {
    // A start tag (a_attributes: names and values in turn, ending in NULL), an end tag and text
    /* 0x00 */ void (*m_startTag)(void* a_user, const char* a_name, const char** a_attributes);
    /* 0x04 */ void (*m_endTag)(void* a_user, const char* a_name);
    /* 0x08 */ void (*m_text)(void* a_user, const char* a_text, int a_length);
    /* 0x0C */ void* m_user;
    /* 0x10 */ XmlReaderState* m_state;
};

XmlReader* XmlCreateReader();
void XmlFreeReader(XmlReader* a_reader);
// Reads a_size bytes of text (the last piece if a_isLast is set), giving an XmlParseResult
int XmlParse(XmlReader* a_reader, const char* a_text, unsigned int a_size, int a_isLast);

#endif
