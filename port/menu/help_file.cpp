// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2027 The vakantieracer contributors
// Additional attribution term under GPL section 7(b): see NOTICE.md
#include "help_file.h"

#include <algorithm>
#include <ctype.h>
#include <functional>
#include <stdexcept>
#include <stdio.h>

namespace menu
{

typedef std::vector<unsigned char> Bytes;

// Reads numbers and texts. Past the end it throws.
class HelpReader
{
public:
    explicit HelpReader(const Bytes& data, size_t place = 0) : m_data(data), m_place(place) {}

    unsigned int Byte()
    {
        if (m_place >= m_data.size())
            throw std::runtime_error("the help file is too short");
        return m_data[m_place++];
    }
    unsigned int Word()
    {
        unsigned int low = Byte();
        return low | Byte() << 8;
    }
    int Short() { return (short) Word(); }
    unsigned int Long()
    {
        unsigned int low = Word();
        return low | Word() << 16;
    }
    // Numbers that are shorter when they are small. The lowest bit says which.
    int PackedShort() { return IsLong() ? (int) (Word() >> 1) - 0x4000 : (int) (Byte() >> 1) - 0x40; }
    unsigned int PackedWord() { return IsLong() ? Word() >> 1 : Byte() >> 1; }
    int PackedLong() { return IsLong() ? (int) (Long() >> 1) - 0x40000000 : (int) (Word() >> 1) - 0x4000; }
    unsigned int PackedSize() { return IsLong() ? Long() >> 1 : Word() >> 1; }
    std::string Text()
    {
        std::string text;
        while (char letter = (char) Byte())
            text += letter;
        return text;
    }
    void Skip(size_t size) { m_place += size; }
    Bytes Take(size_t size)
    {
        if (m_place > m_data.size() || size > m_data.size() - m_place)
            throw std::runtime_error("the help file is too short");
        Bytes part(m_data.begin() + m_place, m_data.begin() + m_place + size);
        m_place += size;
        return part;
    }
    size_t GetPlace() const { return m_place; }
    bool IsOver() const { return m_place >= m_data.size(); }

private:
    const Bytes& m_data;
    size_t m_place;

    bool IsLong() const { return m_place < m_data.size() && m_data[m_place] & 1; }
};

// Goes through all items of a sorted list. It is made of pages; the lowest ones have the items and follow each other.
static void ReadTree(const Bytes& data, size_t start, const std::function<void(HelpReader&)>& readItem)
{
    HelpReader header(data, start);
    header.Skip(4);
    size_t pageSize = header.Word();
    header.Skip(16 + 4);
    int page = header.Short();
    header.Skip(2);
    int pageCount = header.Short();
    int levelCount = header.Short();
    header.Skip(4);
    auto open = [&](int number) {
        if (number < 0 || number >= pageCount)
            throw std::runtime_error("a list in the help file has no such page");
        return HelpReader(data, header.GetPlace() + number * pageSize);
    };
    for (; levelCount > 1; levelCount--)
    {
        HelpReader reader = open(page);
        reader.Skip(4);
        page = reader.Short();
    }
    for (int left = pageCount; page != -1 && left > 0; left--)
    {
        HelpReader reader = open(page);
        reader.Skip(2);
        int itemCount = reader.Short();
        reader.Skip(2);
        page = reader.Short();
        for (int i = 0; i < itemCount; i++)
            readItem(reader);
    }
}

class HelpBuilder
{
public:
    HelpBuilder(const Bytes& data, HelpFile& help) : m_data(data), m_help(help) {}

    void Read()
    {
        HelpReader reader(m_data);
        if (reader.Long() != 0x35f3f)
            throw std::runtime_error("this is not a help file");
        size_t directory = reader.Long();
        ReadTree(m_data, directory + 9, [this](HelpReader& item) {
            std::string name = item.Text();
            m_places[name] = item.Long();
        });
        ReadSystem();
        ReadFonts();
        ReadTopics();
        ReadPictures();
        ReadNumbers();
    }

private:
    const Bytes& m_data;
    HelpFile& m_help;
    std::map<std::string, size_t> m_places; // of the files in it
    std::map<unsigned int, int> m_offsets;  // the topic that starts at this number of characters

    Bytes Open(const std::string& name)
    {
        auto found = m_places.find(name);
        if (found == m_places.end())
            throw std::runtime_error("the help file has no " + name);
        HelpReader reader(m_data, found->second);
        reader.Skip(4);
        size_t size = reader.Long();
        reader.Skip(1);
        return reader.Take(size);
    }

    void ReadSystem()
    {
        Bytes data = Open("|SYSTEM");
        HelpReader reader(data);
        unsigned int magic = reader.Word();
        unsigned int version = reader.Word();
        reader.Skip(2 + 4);
        unsigned int packing = reader.Word();
        if (magic != 0x36c || version < 33 || packing || m_places.count("|Phrases") || m_places.count("|PhrIndex"))
            throw std::runtime_error("the text of the help file is packed in a way that this can't read");
        bool hasWindow = false;
        while (!reader.IsOver())
        {
            unsigned int kind = reader.Word();
            Bytes value = reader.Take(reader.Word());
            HelpReader part(value);
            if (kind == 1)
                m_help.m_title = part.Text();
            // The first window is the one that programs open.
            if (kind != 6 || hasWindow)
                continue;
            hasWindow = true;
            unsigned int flags = part.Word();
            part.Skip(80);
            if (flags & 0x100)
                m_help.m_back = part.Long() & 0xffffff;
            else
                part.Skip(4);
            m_help.m_headingBack = flags & 0x200 ? part.Long() & 0xffffff : m_help.m_back;
        }
    }

    void ReadFonts()
    {
        Bytes data = Open("|FONT");
        HelpReader reader(data);
        reader.Skip(2);
        int count = reader.Word();
        size_t names = reader.Word();
        HelpReader style(data, reader.Word());
        for (int i = 0; i < count; i++)
        {
            HelpFont font;
            font.m_isBold = style.Byte() & 1;
            font.m_size = style.Byte();
            style.Skip(1);
            const int NAME_SIZE = 32;
            HelpReader name(data, names + style.Word() * NAME_SIZE);
            font.m_isSymbol = name.Text() == "Symbol"; // of the others the port has only Arial
            unsigned int red = style.Byte(), green = style.Byte(), blue = style.Byte();
            style.Skip(3);
            // This color stands for the one that Windows gives texts.
            if (red != 1 || green != 1 || blue)
                font.m_color = red | green << 8 | blue << 16;
            m_help.m_fonts.push_back(font);
        }
    }

    // The texts are in parts of 4096 bytes that each start with 12 bytes of their own. Places count as if a part had
    // 16384 bytes.
    static Bytes ReadLink(const Bytes& data, size_t place, size_t size)
    {
        if (place < 12 || size > data.size())
            throw std::runtime_error("the help file has a wrong place in it");
        size_t part = (place - 12) / 0x4000;
        size_t start = (place - 12) % 0x4000;
        Bytes result;
        while (size > 0)
        {
            if (start >= 4084)
                throw std::runtime_error("the help file has a wrong place in it");
            size_t now = std::min(size, 4084 - start);
            Bytes piece = HelpReader(data, part * 4096 + 12 + start).Take(now);
            result.insert(result.end(), piece.begin(), piece.end());
            size -= now;
            start = 0;
            part++;
        }
        return result;
    }

    void ReadTopics()
    {
        Bytes data = Open("|TOPIC");
        HelpReader first(data, 4);
        unsigned int place = first.Long();
        unsigned int offset = 0;
        unsigned int part = 0;
        unsigned int headingEnd = 0;
        while (place != 0xffffffff)
        {
            const int HEADER_SIZE = 21;
            Bytes header = ReadLink(data, place, HEADER_SIZE);
            HelpReader reader(header);
            unsigned int size = reader.Long();
            reader.Skip(8);
            unsigned int next = reader.Long();
            unsigned int textStart = reader.Long();
            unsigned int kind = reader.Byte();
            if (textStart < HEADER_SIZE || textStart > size || next <= place)
                throw std::runtime_error("a part of the help file has a wrong size");
            Bytes link = ReadLink(data, place, size);
            Bytes codes(link.begin() + HEADER_SIZE, link.begin() + textStart);
            Bytes texts(link.begin() + textStart, link.end());
            texts.push_back(0);
            // The number of characters before it, in each part from a round number.
            if ((place - 12) / 0x4000 != part)
            {
                part = (place - 12) / 0x4000;
                offset = part * 0x8000;
            }
            if (kind == 2)
            {
                m_offsets[offset] = m_help.m_topics.size();
                m_help.m_topics.push_back({HelpReader(texts).Text(), {}});
                HelpReader values(codes, 16);
                unsigned int heading = values.Long();
                unsigned int rest = values.Long();
                headingEnd = heading == 0xffffffff ? 0 : rest;
            }
            else if ((kind == 0x20 || kind == 0x23) && !m_help.m_topics.empty())
                offset += ReadBlock(codes, texts, kind == 0x23, place < headingEnd);
            place = next;
        }
    }

    // Gives the number of characters.
    unsigned int ReadBlock(const Bytes& codes, const Bytes& texts, bool isTable, bool isHeading)
    {
        HelpReader reader(codes);
        HelpReader text(texts);
        reader.PackedLong();
        unsigned int length = reader.PackedWord();
        HelpBlock block = {isHeading, {}};
        block.m_columns.resize(isTable ? reader.Byte() : 1);
        if (isTable)
        {
            unsigned int kind = reader.Byte();
            if (kind == 0 || kind == 2)
                reader.Skip(2);
            // The file has the gap after each column.
            int gap = 0;
            for (HelpColumn& column : block.m_columns)
            {
                column.m_width = reader.Short();
                column.m_gap = gap;
                gap = reader.Short();
            }
        }
        int font = 0;
        while (true)
        {
            size_t column = 0;
            if (isTable)
            {
                int number = reader.Short();
                if (number == -1)
                    break;
                column = number;
                reader.Skip(3);
            }
            if (column >= block.m_columns.size())
                throw std::runtime_error("a table in the help file has no such column");
            ReadParagraphs(reader, text, block.m_columns[column].m_paragraphs, font);
            if (!isTable)
                break;
        }
        m_help.m_topics.back().m_blocks.push_back(block);
        return length;
    }

    void ReadParagraphs(HelpReader& reader, HelpReader& text, std::vector<HelpParagraph>& paragraphs, int& font)
    {
        reader.Skip(4);
        unsigned int flags = reader.Word();
        HelpParagraph look;
        if (flags & 1)
            reader.PackedLong();
        int lineHeight = 0; // VRacer.hlp doesn't use it
        int* const values[] = {&look.m_above, &look.m_below, &lineHeight, &look.m_left, &look.m_right, &look.m_first};
        for (int i = 0; i < 6; i++)
            if (flags & 2 << i)
                *values[i] = reader.PackedShort();
        if (flags & 0x100) // a frame
            reader.Skip(3);
        if (flags & 0x200)
            for (int i = reader.PackedShort(); i > 0; i--)
            {
                unsigned int tab = reader.PackedWord();
                look.m_tabs.push_back(tab & 0x3fff);
                if (tab & 0x4000)
                    reader.PackedWord();
            }
        std::sort(look.m_tabs.begin(), look.m_tabs.end());

        // Before each code comes a text, which can be empty.
        HelpParagraph paragraph = look;
        auto end = [&]() {
            paragraph.m_font = font;
            paragraphs.push_back(paragraph);
            paragraph = look;
        };
        while (true)
        {
            std::string piece = text.Text();
            // The only symbol in VRacer.hlp is the dot in front of a line. Arial has it in another place.
            if (font < (int) m_help.m_fonts.size() && m_help.m_fonts[font].m_isSymbol)
                std::replace(piece.begin(), piece.end(), '\xb7', '\x95');
            if (!piece.empty())
                paragraph.m_pieces.push_back({HelpPiece::TEXT, piece, font, 0});
            unsigned int code = reader.Byte();
            switch (code)
            {
            case 0x80:
                font = reader.Word();
                if (font >= (int) m_help.m_fonts.size())
                    throw std::runtime_error("the help file has no such font");
                break;
            case 0x81:
                paragraph.m_pieces.push_back({HelpPiece::LINE_END, "", font, 0});
                break;
            case 0x82:
                end();
                break;
            case 0x83:
                paragraph.m_pieces.push_back({HelpPiece::TAB, "", font, 0});
                break;
            case 0x86:
            {
                unsigned int kind = reader.Byte();
                unsigned int size = reader.PackedLong();
                if (kind == 0x22) // the number of places in it to click on
                    reader.PackedWord();
                Bytes value = reader.Take(size);
                HelpReader picture(value);
                if (picture.Word())
                    throw std::runtime_error("the help file has a picture in the text itself");
                paragraph.m_pieces.push_back({HelpPiece::PICTURE, "", font, (int) picture.Word()});
                break;
            }
            case 0xff:
                if (!paragraph.m_pieces.empty())
                    end();
                return;
            default:
                throw std::runtime_error("the help file has something else than text and pictures");
            }
        }
    }

    void ReadPictures()
    {
        for (int i = 0; m_places.count("|bm" + std::to_string(i)); i++)
            m_help.m_pictures.push_back(ReadPicture(Open("|bm" + std::to_string(i))));
    }

    // Empty when it is of another kind.
    static Picture ReadPicture(const Bytes& data)
    {
        HelpReader start(data, 4);
        size_t place = start.Long();
        HelpReader reader(data, place);
        unsigned int kind = reader.Byte();
        unsigned int packing = reader.Byte();
        if (kind != 6 || packing > 1)
            return Picture();
        reader.PackedSize();
        reader.PackedSize();
        reader.PackedWord();
        unsigned int bitCount = reader.PackedWord();
        unsigned int width = reader.PackedSize();
        unsigned int height = reader.PackedSize();
        reader.PackedSize();
        reader.PackedSize();
        unsigned int size = reader.PackedSize();
        reader.PackedSize();
        unsigned int pixels = reader.Long();
        if (bitCount != 24 || width < 1 || width > 2000 || height < 1 || height > 2000)
            return Picture();

        Bytes packed = HelpReader(data, place + pixels).Take(size);
        size_t rowSize = (width * 3 + 3) / 4 * 4;
        Bytes rows;
        if (packing == 0)
            rows = packed;
        // A count, and then one byte to repeat; or with 128 more, that many different ones.
        for (HelpReader runs(packed); packing == 1 && !runs.IsOver() && rows.size() < rowSize * height;)
        {
            unsigned int count = runs.Byte();
            if (count & 0x80)
                for (count &= 0x7f; count > 0; count--)
                    rows.push_back(runs.Byte());
            else
                rows.insert(rows.end(), count, runs.Byte());
        }
        if (rows.size() < rowSize * height)
            return Picture();
        Picture picture(width, height);
        for (unsigned int y = 0; y < height; y++)
            for (unsigned int x = 0; x < width; x++)
            {
                const unsigned char* pixel = &rows[(height - 1 - y) * rowSize + x * 3];
                picture.m_pixels[y * width + x] = SOLID | pixel[0] << 16 | pixel[1] << 8 | pixel[2];
            }
        return picture;
    }

    int FindOffset(unsigned int offset) const
    {
        auto after = m_offsets.upper_bound(offset);
        return after == m_offsets.begin() ? 0 : std::prev(after)->second;
    }

    void ReadNumbers()
    {
        if (m_help.m_topics.empty())
            throw std::runtime_error("the help file is empty");
        Bytes contexts = Open("|CTXOMAP");
        HelpReader reader(contexts);
        for (int i = reader.Word(); i > 0; i--)
        {
            int number = reader.Long();
            m_help.m_contexts[number] = FindOffset(reader.Long());
        }
        ReadTree(Open("|CONTEXT"), 0, [this](HelpReader& item) {
            unsigned int name = item.Long();
            m_help.m_names[name] = FindOffset(item.Long());
        });
    }
};

bool ReadHelpFile(const Bytes& data, HelpFile& help)
{
    try
    {
        help = HelpFile();
        HelpBuilder(data, help).Read();
        return true;
    }
    catch (const std::runtime_error& error)
    {
        fprintf(stderr, "No help: %s\n", error.what());
        return false;
    }
}

int HelpFile::FindName(const std::string& name) const
{
    unsigned int number = 0;
    for (unsigned char letter : name)
    {
        int value = letter == '0' ? 10 : letter == '.' ? 12 : letter == '_' ? 13 : 0;
        if (letter >= '1' && letter <= '9')
            value = letter - '0';
        else if (isalpha(letter))
            value = toupper(letter) - 'A' + 17;
        number = number * 43 + value;
    }
    auto found = m_names.find(number);
    return found == m_names.end() ? -1 : found->second;
}

// 1 Heading
// 2 Title=Name@file
std::vector<HelpEntry> ReadHelpContents(const Bytes& data)
{
    std::vector<HelpEntry> entries;
    std::string text(data.begin(), data.end());
    for (size_t start = 0; start < text.size();)
    {
        size_t end = std::min(text.find_first_of("\r\n", start), text.size());
        std::string line = text.substr(start, end - start);
        start = end + 1;
        if (line.size() < 3 || !isdigit((unsigned char) line[0]) || line[1] != ' ')
            continue;
        size_t equals = line.find('=');
        HelpEntry entry = {line.substr(2, equals == std::string::npos ? equals : equals - 2), ""};
        if (equals != std::string::npos)
            entry.m_name = line.substr(equals + 1, line.find('@', equals) - equals - 1);
        entries.push_back(entry);
    }
    return entries;
}

} // namespace menu
