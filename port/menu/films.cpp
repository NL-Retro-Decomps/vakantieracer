// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2027 The vakantieracer contributors
// Additional attribution term under GPL section 7(b): see NOTICE.md
#include "films.h"

#include <algorithm>
#include <string.h>

#include "../platform/mixer.h"
#include "../platform/port.h"

#define PL_MPEG_IMPLEMENTATION
#include "../third_party/pl_mpeg.h"

namespace menu
{

// Keeps time by its sound, so that the two stay together.
class MpegFilm : public Film
{
public:
    explicit MpegFilm(const Bytes& file) : m_file(file)
    {
        m_mpeg = plm_create_with_memory(m_file.data(), m_file.size(), 0);
        if (!m_mpeg || !plm_has_headers(m_mpeg) || !plm_get_num_video_streams(m_mpeg))
            return;
        plm_set_loop(m_mpeg, 0);
        m_picture = Picture(plm_get_width(m_mpeg), plm_get_height(m_mpeg));
        m_hasSound = plm_get_num_audio_streams(m_mpeg) > 0;
        m_voice.m_rate = m_hasSound ? plm_get_samplerate(m_mpeg) : 1000;
        m_voice.m_channels = 2;
        m_voice.m_bits = 16;
        m_length = plm_get_duration(m_mpeg);
        int samples = std::min(3600.0, m_length) * m_voice.m_rate;
        m_voice.m_data = std::make_shared<Bytes>(std::max(1, samples) * 4);
    }

    ~MpegFilm()
    {
        if (m_isAdded)
            PortRemoveVoice(&m_voice);
        plm_destroy(m_mpeg);
    }

    bool IsGood() const { return !m_picture.IsEmpty(); }

    void Start() override
    {
        plm_rewind(m_mpeg);
        m_soundEnd = 0;
        m_isOver = false;
        m_next = NULL;
        PortStartSound();
        if (!m_isAdded)
            PortAddVoice(&m_voice);
        m_isAdded = true;
        AddSound(1.0);
        PortLockSound();
        m_voice.m_position = 0;
        m_voice.m_isPlaying = true;
        PortUnlockSound();
    }

    bool Advance() override
    {
        PortAdvanceSound();
        PortLockSound();
        double now = m_voice.m_isPlaying ? m_voice.m_position / m_voice.m_rate : m_length + 1;
        PortUnlockSound();
        AddSound(now + 1.0);
        plm_frame_t* last = NULL;
        for (;;)
        {
            if (!m_next)
                m_next = plm_decode_video(m_mpeg);
            if (!m_next || m_next->time > now)
                break;
            last = m_next;
            m_next = NULL;
            // The decoder reuses the memory of a picture, so this one goes out before the next is made.
            plm_frame_to_rgba(last, (uint8_t*) m_picture.m_pixels.data(), m_picture.m_width * 4);
        }
        m_isOver = !m_next;
        if (!last)
            return false;
        for (Color& color : m_picture.m_pixels)
            color |= SOLID;
        return true;
    }

    bool IsOver() const override { return m_isOver; }

private:
    void AddSound(double end)
    {
        Bytes& data = *m_voice.m_data;
        while (m_hasSound && m_soundEnd < end * m_voice.m_rate)
        {
            plm_samples_t* samples = plm_decode_audio(m_mpeg);
            if (!samples)
                break;
            PortLockSound();
            for (unsigned int i = 0; i < samples->count * 2; i++)
            {
                size_t place = (m_soundEnd * 2 + i) * 2;
                int value = std::max(-32768.0f, std::min(32767.0f, samples->interleaved[i] * 32768));
                if (place + 1 < data.size())
                {
                    data[place] = value & 255;
                    data[place + 1] = value >> 8 & 255;
                }
            }
            PortUnlockSound();
            m_soundEnd += samples->count;
        }
    }

    Bytes m_file;
    plm_t* m_mpeg;
    plm_frame_t* m_next = NULL;
    Voice m_voice;
    double m_length = 0;
    long m_soundEnd = 0; // in samples
    bool m_hasSound = false;
    bool m_isAdded = false;
    bool m_isOver = false;
};

// Cinepak: every 4x4 pixels are one color block of 2x2, made larger, or four of them. A frame can keep what was there.
class CinepakFilm : public Film
{
public:
    explicit CinepakFilm(const Bytes& file) : m_file(file)
    {
        size_t end = file.size();
        if (end < 12 || memcmp(&file[8], "AVI ", 4))
            return;
        ReadChunks(12, end, 0);
        if (m_codec != "cvid" || m_frames.empty() || m_width <= 0 || m_height <= 0 || m_width > 2048 || m_height > 2048)
            return;
        m_picture = Picture(m_width, m_height);
    }

    bool IsGood() const { return !m_picture.IsEmpty(); }

    void Start() override
    {
        m_start = PortGetMicroseconds();
        m_done = 0;
    }

    bool Advance() override
    {
        size_t wanted = (PortGetMicroseconds() - m_start) / m_frameTime + 1;
        bool isNew = false;
        for (; m_done < wanted && m_done < m_frames.size(); m_done++)
        {
            Decode(m_frames[m_done].first, m_frames[m_done].second);
            isNew = true;
        }
        m_isOver = wanted > m_frames.size();
        return isNew;
    }

    bool IsOver() const override { return m_isOver; }

private:
    struct Block
    {
        Color m_colors[4];
    };

    struct Books
    {
        Block m_large[256]; // one for all pixels
        Block m_small[256]; // four for all pixels
    };

    unsigned int GetLittle(size_t place) const
    {
        return m_file[place] | m_file[place + 1] << 8 | m_file[place + 2] << 16 | m_file[place + 3] << 24;
    }

    int GetBig(size_t place) const { return m_file[place] << 8 | m_file[place + 1]; }

    void ReadChunks(size_t place, size_t end, int depth)
    {
        while (place + 8 <= end)
        {
            std::string name((const char*) &m_file[place], 4);
            size_t size = GetLittle(place + 4);
            place += 8;
            if (size > end - place)
                size = end - place;
            if (name == "LIST" && size >= 4 && depth < 4)
                ReadChunks(place + 4, place + size, depth + 1);
            else if (name == "avih" && size >= 4)
                m_frameTime = std::max(1000u, GetLittle(place));
            else if (name == "strf" && size >= 40 && m_codec.empty())
            {
                m_width = GetLittle(place + 4);
                m_height = GetLittle(place + 8);
                m_codec.assign((const char*) &m_file[place + 16], 4);
                for (char& letter : m_codec)
                    letter |= 0x20;
            }
            else if (name == "00dc" || name == "00db") // the second for a whole picture
                m_frames.push_back({place, place + size});
            place += size + (size & 1);
        }
    }

    void Decode(size_t place, size_t end)
    {
        if (end - place < 10)
            return;
        bool keepsBooks = m_file[place] & 1;
        unsigned int stripCount = GetBig(place + 8);
        place += 10;
        int bottom = 0;
        for (unsigned int i = 0; i < stripCount && i < 32 && place + 12 <= end; i++)
        {
            if (m_books.size() <= i)
                m_books.resize(i + 1);
            if (i > 0 && !keepsBooks)
                m_books[i] = m_books[i - 1];
            size_t stripEnd = std::min(end, place + std::max(12, GetBig(place + 2)));
            Area area = {GetBig(place + 6), GetBig(place + 4), 0, 0};
            area.m_width = GetBig(place + 10) - area.m_left;
            area.m_height = GetBig(place + 8) - area.m_top;
            if (!area.m_top)
            {
                // The places in the strips after the first one count from the end of the last.
                area.m_top = bottom;
            }
            bottom = area.GetBottom();
            DecodeStrip(place + 12, stripEnd, area, m_books[i]);
            place = stripEnd;
        }
    }

    void DecodeStrip(size_t place, size_t end, const Area& area, Books& books)
    {
        while (place + 4 <= end)
        {
            int kind = m_file[place];
            size_t chunkEnd = std::min(end, place + std::max(4, GetBig(place + 2)));
            place += 4;
            if (kind >= 0x20 && kind < 0x28)
                ReadBook(place, chunkEnd, kind & 2 ? books.m_large : books.m_small, kind & 1, kind & 4);
            else if (kind >= 0x30 && kind < 0x33)
                DrawBlocks(place, chunkEnd, area, books, kind);
            place = chunkEnd;
        }
    }

    void ReadBook(size_t place, size_t end, Block* book, bool isPart, bool isGray)
    {
        size_t size = isGray ? 4 : 6;
        unsigned int flags = 0;
        for (int i = 0; i < 256; i++)
        {
            if (isPart && i % 32 == 0)
            {
                if (place + 4 > end)
                    return;
                flags = (unsigned int) GetBig(place) << 16 | GetBig(place + 2);
                place += 4;
            }
            if (isPart && !(flags >> (31 - i % 32) & 1))
                continue;
            if (place + size > end)
                return;
            int u = isGray ? 0 : (signed char) m_file[place + 4];
            int v = isGray ? 0 : (signed char) m_file[place + 5];
            for (int j = 0; j < 4; j++)
            {
                int light = m_file[place + j];
                book[i].m_colors[j] =
                    SOLID | Limit(light + 2 * u) << 16 | Limit(light - u / 2 - v) << 8 | Limit(light + 2 * v);
            }
            place += size;
        }
    }

    static Color Limit(int value) { return std::max(0, std::min(255, value)); }

    void DrawBlocks(size_t place, size_t end, const Area& area, const Books& books, int kind)
    {
        unsigned int flags = 0;
        int flagCount = 0;
        bool isOver = false;
        auto takeFlag = [&]() {
            if (!flagCount)
            {
                isOver = isOver || place + 4 > end;
                if (isOver)
                    return false;
                flags = (unsigned int) GetBig(place) << 16 | GetBig(place + 2);
                place += 4;
                flagCount = 32;
            }
            return (flags >> --flagCount & 1) != 0;
        };
        for (int y = area.m_top; y < area.GetBottom(); y += 4)
            for (int x = area.m_left; x < area.GetRight(); x += 4)
            {
                if (kind == 0x31 && !takeFlag())
                    continue;
                bool isSmall = kind != 0x32 && takeFlag();
                if (isOver || place + (isSmall ? 4 : 1) > end)
                    return;
                for (int i = 0; i < 16; i++)
                {
                    int column = i % 4, row = i / 4;
                    int quarter = row / 2 * 2 + column / 2;
                    Color color = isSmall ? books.m_small[m_file[place + quarter]].m_colors[row % 2 * 2 + column % 2]
                                          : books.m_large[m_file[place]].m_colors[quarter];
                    if (x + column < m_width && y + row < m_height)
                        m_picture.m_pixels[(y + row) * m_width + x + column] = color;
                }
                place += isSmall ? 4 : 1;
            }
    }

    Bytes m_file;
    std::string m_codec;
    int m_width = 0, m_height = 0;
    unsigned int m_frameTime = 66667; // in millionths of a second
    std::vector<std::pair<size_t, size_t>> m_frames; // where each starts and ends
    std::vector<Books> m_books; // a part of the picture has its own
    long long m_start = 0;
    size_t m_done = 0;
    bool m_isOver = false;
};

std::unique_ptr<Film> OpenFilm(const Bytes& file)
{
    auto cinepak = std::make_unique<CinepakFilm>(file);
    if (cinepak->IsGood())
        return cinepak;
    if (file.size() > 4 && !memcmp(file.data(), "\0\0\1\xba", 4))
    {
        auto mpeg = std::make_unique<MpegFilm>(file);
        if (mpeg->IsGood())
            return mpeg;
    }
    return nullptr;
}

} // namespace menu
