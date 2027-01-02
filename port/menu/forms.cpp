// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2027 The vakantieracer contributors
// Additional attribution term under GPL section 7(b): see NOTICE.md
#include "forms.h"

#include <math.h>
#include <stdexcept>
#include <string.h>

namespace menu
{

const FormValue* FormObject::Find(const std::string& name) const
{
    auto found = m_values.find(name);
    return found == m_values.end() ? NULL : &found->second;
}

int FormObject::GetNumber(const std::string& name, int value) const
{
    const FormValue* found = Find(name);
    return found ? found->m_number : value;
}

std::string FormObject::GetText(const std::string& name, const std::string& value) const
{
    const FormValue* found = Find(name);
    return found ? found->m_text : value;
}

Bytes FormObject::GetData(const std::string& name) const
{
    const FormValue* found = Find(name);
    return found ? found->m_data : Bytes();
}

// Reads a piece of a file. Past the end it throws, so that a damaged file can do no harm.
class Reader
{
public:
    Reader(const Bytes& data, size_t place = 0) : m_data(data), m_place(place) {}

    Bytes Take(size_t size)
    {
        if (m_place > m_data.size() || size > m_data.size() - m_place)
            throw std::runtime_error("the file is not complete");
        m_place += size;
        return Bytes(m_data.begin() + (m_place - size), m_data.begin() + m_place);
    }

    unsigned int Number(int size)
    {
        Bytes bytes = Take(size);
        unsigned int number = 0;
        for (int i = 0; i < size && i < 4; i++)
            number |= (unsigned int) bytes[i] << (i * 8);
        return number;
    }

    std::string Text(size_t size)
    {
        Bytes bytes = Take(size);
        return std::string(bytes.begin(), bytes.end());
    }

    std::string ShortText() { return Text(Number(1)); }

    bool SkipEnd()
    {
        if (Number(1) == 0)
            return true;
        m_place--;
        return false;
    }

    size_t GetPlace() const { return m_place; }

private:
    const Bytes& m_data;
    size_t m_place;
};

// The kinds of values, from the unit Classes of Delphi 5.
enum
{
    VALUE_LIST = 1,
    VALUE_INT8,
    VALUE_INT16,
    VALUE_INT32,
    VALUE_EXTENDED,
    VALUE_STRING,
    VALUE_IDENT,
    VALUE_FALSE,
    VALUE_TRUE,
    VALUE_BINARY,
    VALUE_SET,
    VALUE_LONG_STRING,
    VALUE_NIL,
    VALUE_COLLECTION
};

static FormValue ReadValue(Reader& reader)
{
    FormValue value;
    int kind = reader.Number(1);
    switch (kind)
    {
    case VALUE_LIST:
        while (!reader.SkipEnd())
            value.m_list.push_back(ReadValue(reader).m_text);
        break;
    case VALUE_INT8:
        value.m_number = (signed char) reader.Number(1);
        break;
    case VALUE_INT16:
        value.m_number = (short) reader.Number(2);
        break;
    case VALUE_INT32:
        value.m_number = reader.Number(4);
        break;
    case VALUE_EXTENDED:
        reader.Take(10);
        break;
    case VALUE_STRING:
    case VALUE_IDENT:
        value.m_text = reader.ShortText();
        break;
    case VALUE_TRUE:
        value.m_number = 1;
        break;
    case VALUE_BINARY:
        value.m_data = reader.Take(reader.Number(4));
        break;
    case VALUE_SET:
        for (std::string name = reader.ShortText(); !name.empty(); name = reader.ShortText())
            value.m_list.push_back(name);
        break;
    case VALUE_LONG_STRING:
        value.m_text = reader.Text(reader.Number(4));
        break;
    case VALUE_FALSE:
    case VALUE_NIL:
        break;
    default:
        throw std::runtime_error("a form has a value of an unknown kind");
    }
    return value;
}

static FormObject ReadObject(Reader& reader, int depth)
{
    FormObject object;
    if (depth > 20)
        throw std::runtime_error("a form is too deep");
    std::string start = reader.Text(1);
    if (((unsigned char) start[0] & 0xf0) == 0xf0)
    {
        if (start[0] & 2)
            ReadValue(reader); // the place among the others
        start = reader.Text(1);
    }
    object.m_class = reader.Text((unsigned char) start[0]);
    object.m_name = reader.ShortText();
    while (!reader.SkipEnd())
    {
        std::string name = reader.ShortText();
        object.m_values[name] = ReadValue(reader);
    }
    while (!reader.SkipEnd())
        object.m_children.push_back(ReadObject(reader, depth + 1));
    return object;
}

bool ReadForm(const Bytes& data, FormObject& form)
{
    if (data.size() < 4 || memcmp(data.data(), "TPF0", 4))
        return false;
    Reader reader(data, 4);
    form = ReadObject(reader, 0);
    return true;
}

void InheritForm(const FormObject& parent, FormObject& form)
{
    for (const auto& value : parent.m_values)
        form.m_values.insert(value);
    size_t first = 0;
    for (const FormObject& child : parent.m_children)
    {
        bool isThere = false;
        for (FormObject& own : form.m_children)
            if (own.m_name == child.m_name)
            {
                InheritForm(child, own);
                isThere = true;
            }
        if (!isThere)
            form.m_children.insert(form.m_children.begin() + first++, child);
    }
}

// The name of an entry in the resources: two bytes for each letter.
static std::string ReadResourceName(const Bytes& program, size_t place)
{
    Reader reader(program, place);
    std::string name;
    for (int left = reader.Number(2); left > 0; left--)
        name += (char) reader.Number(2);
    return name;
}

std::map<std::string, Bytes> ReadResources(const Bytes& program)
{
    std::map<std::string, Bytes> resources;
    size_t header = Reader(program, 0x3c).Number(4);
    Reader start(program, header);
    if (start.Text(4) != std::string("PE\0\0", 4))
        throw std::runtime_error("it is not a program for Windows");
    start.Take(2);
    int sectionCount = start.Number(2);
    start.Take(12);
    int optionalSize = start.Number(2);
    for (int i = 0; i < sectionCount; i++)
    {
        Reader section(program, header + 24 + optionalSize + i * 40);
        std::string name = section.Text(8);
        section.Take(4);
        unsigned int address = section.Number(4);
        section.Take(4);
        size_t base = section.Number(4);
        if (name != std::string(".rsrc\0\0\0", 8))
            continue;
        const unsigned int RCDATA = 10;
        const unsigned int IS_FOLDER = 0x80000000;
        Reader types(program, base + 12);
        for (int left = types.Number(2) + types.Number(2); left > 0; left--)
        {
            unsigned int type = types.Number(4);
            unsigned int place = types.Number(4);
            if (type != RCDATA)
                continue;
            Reader names(program, base + (place & ~IS_FOLDER) + 12);
            for (int count = names.Number(2) + names.Number(2); count > 0; count--)
            {
                unsigned int id = names.Number(4);
                unsigned int languages = names.Number(4);
                if (!(id & IS_FOLDER))
                    continue;
                // The first language: the game has one.
                Reader language(program, base + (languages & ~IS_FOLDER) + 16 + 4);
                Reader entry(program, base + language.Number(4));
                unsigned int data = entry.Number(4);
                unsigned int size = entry.Number(4);
                resources[ReadResourceName(program, base + (id & ~IS_FOLDER))] =
                    Reader(program, data - address + base).Take(size);
            }
        }
    }
    return resources;
}

} // namespace menu
