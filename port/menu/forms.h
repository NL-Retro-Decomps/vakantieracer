// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2027 The vakantieracer contributors
// Additional attribution term under GPL section 7(b): see NOTICE.md
#ifndef MENU_FORMS_H
#define MENU_FORMS_H

#include <map>
#include <string>
#include <vector>

namespace menu
{

// The forms in Menu.exe: where everything is on the screens, with some of the pictures and sounds. Delphi keeps them as
// resources of the program. The port reads them from the player's own copy.

typedef std::vector<unsigned char> Bytes;

struct FormValue
{
    std::string m_text; // a string, or a name such as clWhite or Data.defBtn
    int m_number = 0;   // for True it is 1
    Bytes m_data;
    std::vector<std::string> m_list; // of strings, or of the names in a set
};

struct FormObject
{
    std::string m_class;
    std::string m_name;
    std::map<std::string, FormValue> m_values;
    std::vector<FormObject> m_children;

    const FormValue* Find(const std::string& name) const;
    int GetNumber(const std::string& name, int value) const;
    std::string GetText(const std::string& name, const std::string& value = "") const;
    Bytes GetData(const std::string& name) const;
};

// The resources of a program with data in it, by name.
std::map<std::string, Bytes> ReadResources(const Bytes& program);

// A form as Delphi writes it. False when the data isn't one.
bool ReadForm(const Bytes& data, FormObject& form);

// Gives a form what it inherits. What it says itself about the same object comes first.
void InheritForm(const FormObject& parent, FormObject& form);

} // namespace menu

#endif
