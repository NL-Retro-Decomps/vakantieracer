// The road. Original file: RED\Engine\prog\Rd_main.cpp.
// The class and its member names are ours. The members lie on even addresses that are not
// multiples of 4, so the original packed this class on 2 bytes (or 1).

#pragma pack(push, 2)
struct RoadRecord
{
    char m_unk0x00[32];
};

class Road
{
public:
    RoadRecord *GetRecord(int first, int index);

    char m_unk0x00[0x8a];
    RoadRecord *m_records;
    unsigned short *m_recordIndex;
};
#pragma pack(pop)

// It lies between obj_phys.cpp and Rd_main.cpp, so the file is a guess.
// FUNCTION: SPEL 0x0047b9f0
RoadRecord *Road::GetRecord(int first, int index)
{
    return &m_records[m_recordIndex[first + index]];
}
