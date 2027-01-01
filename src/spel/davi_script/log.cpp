// The error messages of the script runtime. The original has no path of this file; its name and
// all the names in it are ours.
#include <fstream>

#include "log.h"
#include "stream.h"

// <iostream> is not included: it gives a file two objects of its own that start the library, and this one has none.
// How the original declared cout is not known.
namespace std
{
extern ostream cout;
}

// A copy of std::cout.
// GLOBAL: SPEL 0x0059b3a8
static std::ostream s_output = std::cout;

// FUNCTION: SPEL 0x0049f720
void PrintScriptError(std::string text)
{
    if (!text.empty())
    {
        s_output << text.c_str();
        s_output << std::endl;
        WriteScriptLog(text + "\r\n");
    }
}

// FUNCTION: SPEL 0x0049f830
void ThrowScriptError(const char* format, ...)
{
    throw "Fatal error: " + FormatArguments(&format);
}

// The original has the constructor and the destructor of std::ostream (0x0049f890 and 0x0049f950) from this file,
// although only Microsoft's library uses them, and its start-up function sets up std::codecvt, which only a file
// stream needs. So it used file streams. How is not known; making these two classes here is a guess that gives all three.
template class std::basic_ofstream<char, std::char_traits<char> >;
template class std::basic_fstream<char, std::char_traits<char> >;

// SYNTHETIC: SPEL 0x0049fe50
// $CRT_CPP_Initializer
