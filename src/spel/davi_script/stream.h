// Reads and writes the parts of a compiled script (.dso). The names are ours.
#ifndef DAVI_SCRIPT_STREAM_H
#define DAVI_SCRIPT_STREAM_H

#include <istream>
#include <ostream>
#include <string>

std::string FormatInt(int value);                              // 0x004a48a0
void ReadString(std::istream& in, std::string& value);         // 0x004a49b0
void WriteString(std::ostream& out, const std::string& value); // 0x004a4b70
void WriteInt(std::ostream& out, int value);                   // 0x004a4bb0
void WriteShort(std::ostream& out, short value);               // 0x004a4bd0
void WriteDouble(std::ostream& out, double value);             // 0x004a4bf0
void ReadInt(std::istream& in, int& value);                    // 0x004a4c10
void ReadObject(std::istream& in, const void*& object);        // the same code as ReadInt
int ReadInt(std::istream& in);                                 // 0x004a4c30
void ReadShort(std::istream& in, short& value);                // 0x004a4c50
short ReadShort(std::istream& in);                             // 0x004a4c70
void ReadDouble(std::istream& in, double& value);              // 0x004a4c90
std::string FormatArguments(const char** format);              // 0x004a4cb0
std::string FormatScriptText(const char* format, ...);         // 0x004a4db0

// Used instead of the operator of <string>: the original prints a string as a const char*.
inline std::ostream& operator<<(std::ostream& out, const std::string& text)
{
    out << text.c_str();
    return out;
}

#endif
