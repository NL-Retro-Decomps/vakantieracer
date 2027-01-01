// The error messages of the script runtime. The original has no path of this file; its name and
// all the names in it are ours.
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

// The destructor of std::ostream, std::basic_ostream<char>::~basic_ostream: this points to the ios part, four bytes
// into the object. In the original the compiler put a copy of it behind this file. Our build makes no copy here,
// so this function has the same code from the header. The names are guesses.
class OstreamVTableReset
{
public:
    void Reset();
};

// FUNCTION: SPEL 0x0049f950
void OstreamVTableReset::Reset()
{
    typedef std::basic_ostream<char, std::char_traits<char> > Stream;
    ((Stream*)((char*)this - 4))->Stream::~basic_ostream();
}
