// The file name is made up (the original's isn't known).
// An XML document: its elements (with their attributes, names, text and children, all in the
// document's own memory), reading one from a file through the XML reader and writing one to a file.
// The names are made up; the functions not named yet keep their address names.
#include "engine/files/XmlDocument.h"
#include "engine/files/XmlReader.h"
#include <string.h>

// 0x8009EA0C
void XmlAttributes::Clear() {
    if (m_document != 0) {
        XmlAttribute* attribute = (XmlAttribute*)m_list.PopFront();
        while (attribute != 0) {
            if (attribute->m_name != 0) {
                m_document->Free(attribute->m_name);
            }
            if (attribute->m_value != 0) {
                m_document->Free(attribute->m_value);
            }
            m_document->Free(attribute);
            attribute = (XmlAttribute*)m_list.PopFront();
        }
        m_document = 0;
    }
}

// 0x8009EB0C
const char* XmlAttributes::Get(const char* a_name) {
    for (XmlAttribute* attribute = (XmlAttribute*)m_list.m_next; attribute != (void*)&m_list;
         attribute = (XmlAttribute*)attribute->m_next) {
        if (strcmp(a_name, attribute->m_name) == 0) {
            return attribute->m_value;
        }
    }
    return 0;
}

// 0x8009EB7C
void XmlAttributes::Set(const char* a_name, const char* a_value) {
    XmlAttribute* attribute;
    for (attribute = (XmlAttribute*)m_list.m_next; attribute != (void*)&m_list;
         attribute = (XmlAttribute*)attribute->m_next) {
        if (strcmp(a_name, attribute->m_name) == 0) {
            if (attribute->m_value != 0) {
                m_document->m_allocator.Free(attribute->m_value);
            }
            int size = strlen(a_value) + 1;
            attribute->m_value = (char*)m_document->m_allocator.Alloc(size);
            memcpy(attribute->m_value, a_value, size);
            return;
        }
    }
    attribute = new (m_document->m_allocator.Alloc(sizeof(XmlAttribute))) XmlAttribute;
    attribute->m_prev = m_list.m_prev;
    attribute->m_next = &m_list;
    m_list.m_prev->m_next = attribute;
    m_list.m_prev = attribute;
    int nameSize = strlen(a_name) + 1;
    attribute->m_name = (char*)m_document->m_allocator.Alloc(nameSize);
    memcpy(attribute->m_name, a_name, nameSize);
    int valueSize = strlen(a_value) + 1;
    attribute->m_value = (char*)m_document->m_allocator.Alloc(valueSize);
    memcpy(attribute->m_value, a_value, valueSize);
}

// 0x8009ECC4
// Frees an element, its attributes and everything under it
void XmlElement::Destroy() {
    if (m_text != 0) {
        m_document->Free(m_text);
        m_text = 0;
    }
    if (m_name.m_chars != 0) {
        m_document->Free(m_name.m_chars);
        m_name.m_chars = 0;
    }
    m_attributes.Clear();
    XmlElement* child;
    while ((child = FirstChild()) != 0) {
        child->Destroy();
    }
    if (m_parent != 0) {
        m_parent->RemoveChild(this);
    }
    m_document->Free(this);
}

// 0x8009EFA8
void XmlElement::SetName(const char* a_name) {
    if (m_name.m_chars != 0) {
        m_document->m_allocator.Free(m_name.m_chars);
    }
    if (a_name != 0) {
        int size = strlen(a_name) + 1;
        m_name.m_chars = (char*)m_document->m_allocator.Alloc(size);
        memcpy(m_name.m_chars, a_name, size);
    } else {
        m_name.m_chars = 0;
    }
}

// 0x8009F040
XmlElement* XmlElement::FindChild(const char* a_name) {
    XmlElement* child = FirstChild();
    while (child != 0) {
        if (strcmp(child->m_name.m_chars, a_name) == 0) {
            return child;
        }
        child = child->NextSibling();
    }
    return 0;
}

// 0x8009F0C0
XmlElement* XmlElement::NextSibling() {
    XmlElement* parent = m_parent;
    if (parent != 0) {
        ListLink* last = parent->m_children.m_next == &parent->m_children ? 0 : parent->m_children.m_prev;
        if (last == this) {
            return 0;
        }
        return static_cast<XmlElement*>(m_next);
    }
    return 0;
}

// 0x8009F108
bool XmlElement::RemoveChild(XmlElement* a_child) {
    if (a_child->m_parent == this) {
        a_child->Unlink();
        return true;
    }
    return false;
}

// 0x8009F144
XmlElement* XmlElement::AddChild() {
    XmlElement* child = m_document->NewElement();
    AppendChild(child);
    return child;
}

// 0x8009F194
void XmlElement::Unlink() {
    if (m_next != 0) {
        m_next->m_prev = m_prev;
        m_prev->m_next = m_next;
    }
    m_parent = 0;
}

// 0x8009F1C0
XmlDocument::XmlDocument() {
    m_root = NewElement();
}

// 0x8009F200
XmlDocument::~XmlDocument() {
}

// 0x8009F258
void XmlDocument::Clear() {
    m_allocator.Clear();
    m_root = NewElement();
}

// 0x8009F294
// Makes an element with nothing in it
XmlElement* XmlDocument::NewElement() {
    XmlElement* const element = (XmlElement*)m_allocator.Alloc(sizeof(XmlElement));
    new (element) XmlElement;
    element->m_name.m_chars = 0;
    element->m_text = 0;
    element->m_parent = 0;
    element->m_document = this;
    element->m_prev = 0;
    element->m_next = 0;
    element->m_attributes.Clear();
    element->m_attributes.m_document = this;
    return element;
}

inline void XmlElement::SetText(const char* a_text) {
    if (m_text != 0) {
        m_document->m_allocator.Free(m_text);
    }
    if (a_text != 0) {
        int size = strlen(a_text) + 1;
        m_text = (char*)m_document->m_allocator.Alloc(size);
        memcpy(m_text, a_text, size);
    } else {
        m_text = 0;
    }
}

inline void XmlElement::AddText(const char* a_text) {
    if (m_text == 0) {
        SetText(a_text);
    } else {
        int oldLength = strlen(m_text);
        int addedLength = strlen(a_text);
        char* joined = (char*)m_document->m_allocator.Alloc(oldLength + addedLength + 1);
        memcpy(joined, m_text, oldLength);
        memcpy(joined + oldLength, a_text, addedLength);
        //! @bug: the terminator goes over the last character, not after it. Nothing uses this: no
        //! element in the game's files has two pieces of text
#if FIX_BUGS
        joined[oldLength + addedLength] = 0;
#else
        joined[oldLength + addedLength - 1] = 0;
#endif
        m_document->m_allocator.Free(m_text);
        m_text = joined;
    }
}

// What the reader's callbacks work on: the element being read and the document
struct XmlParseState {
    /* 0x00 */ XmlElement* m_element;
    /* 0x04 */ XmlDocument* m_document;
};

// 0x8009F3E8
// A start tag: makes the element (the root is the document's own) and sets its name and attributes
void OnStartTag(void* a_user, const char* a_name, const char** a_attributes) {
    XmlParseState* state = (XmlParseState*)a_user;
    if (state->m_element == 0) {
        state->m_element = state->m_document->m_root;
    } else {
        XmlElement* element = state->m_document->NewElement();
        XmlElement* parent = state->m_element;
        element->Unlink();
        parent->AppendChild(element);
        state->m_element = element;
    }
    state->m_element->SetName(a_name);
    for (int i = 0; a_attributes[i] != 0; i += 2) {
        state->m_element->m_attributes.Set(a_attributes[i], a_attributes[i + 1]);
    }
}

// 0x8009F730
// An end tag: back up to the parent
void OnEndTag(void* a_user, const char* a_name) {
    XmlParseState* state = (XmlParseState*)a_user;
    state->m_element = state->m_element->m_parent;
}

// 0x8009F740
// Text: added to the element's
void OnText(void* a_user, const char* a_text, int a_length) {
    XmlParseState* state = (XmlParseState*)a_user;
    char* copy = (char*)state->m_document->Alloc(a_length + 1);
    memcpy(copy, a_text, a_length + 1);
    copy[a_length] = 0;
    state->m_element->AddText(copy);
    state->m_document->m_allocator.Free(copy);
}

// 0x8009F884
bool XmlDocument::Load(ArchiveFile* a_file) {
    XmlReader* reader = XmlCreateReader();
    XmlParseState state;
    state.m_element = 0;
    state.m_document = this;
    reader->m_user = &state;
    reader->m_startTag = OnStartTag;
    reader->m_endTag = OnEndTag;
    reader->m_text = OnText;
    char buffer[0x2000];
    int isLast;
    do {
        unsigned int count = a_file->Read(buffer, sizeof(buffer));
        isLast = count < sizeof(buffer);
        if (XmlParse(reader, buffer, count, isLast) == XML_ERROR) {
            XmlFreeReader(reader);
            Clear();
            return false;
        }
    } while (isLast == 0);
    XmlFreeReader(reader);
    return true;
}

// 0x8009FA80
// Writes an element and everything in it, indented by a_depth tabs
void WriteElement(StreamBuffer* a_out, XmlElement* a_element, int a_depth) {
    if (a_element == 0) {
        return;
    }
    String indent('\t', a_depth);
    int nameLength = strlen(a_element->m_name.m_chars);
    a_out->Write(indent.m_chars, indent.Length());
    a_out->Write("<", 1);
    a_out->Write(a_element->m_name.m_chars, nameLength);
    for (XmlAttribute* attribute = a_element->m_attributes.FirstAttribute(); attribute != 0;
         attribute = a_element->m_attributes.NextAttribute(attribute)) {
        a_out->Write(" ", 1);
        a_out->Write(attribute->m_name, strlen(attribute->m_name));
        a_out->Write("=\"", 2);
        a_out->Write(attribute->m_value, strlen(attribute->m_value));
        a_out->Write("\"", 1);
    }
    if (a_element->m_text != 0 || a_element->FirstChild() != 0) {
        bool inLine = false;
        if (a_element->m_text != 0) {
            a_out->Write(">", strlen(">"));
            a_out->Write(a_element->m_text, strlen(a_element->m_text));
            if (a_element->FirstChild() == 0) {
                inLine = true;
            }
        } else {
            a_out->Write(">\n", strlen(">\n"));
        }
        for (XmlElement* child = a_element->FirstChild(); child != 0; child = child->NextSibling()) {
            WriteElement(a_out, child, a_depth + 1);
        }
        if (!inLine) {
            a_out->Write(indent.m_chars, indent.Length());
        }
        a_out->Write("</", 2);
        a_out->Write(a_element->m_name.m_chars, nameLength);
        a_out->Write(">\n", strlen(">\n"));
    } else {
        a_out->Write("/>\n", strlen("/>\n"));
    }
}

// 0x800A0100
bool XmlDocument::Save(FileStream* a_file) {
    StreamBuffer out(a_file, true, 0x10000, 0);
    const char* header = "<?xml version=\"1.0\" encoding=\"utf-8\" ?>\n";
    out.Write(header, strlen(header));
    WriteElement(&out, m_root, 0);
    out.Flush();
    return true;
}
