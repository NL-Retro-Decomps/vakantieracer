// The interface between the game and the engine. Original file: RED\Engine\prog\Ifc_main.cpp.
#include <stdlib.h>

// The number of chunks in the track, by how the function below uses it.
// GLOBAL: SPEL 0x00565aec
int g_chunkCount;

// The distance between two chunks of a circuit, by the shorter way round. Name guessed.
// It lies between Ifc_main.cpp and tmg_main.cpp, so the file is a guess.
// FUNCTION: SPEL 0x004773c0
int ChunkDistance(int a, int b)
{
    int distance = abs(a - b);
    if (distance > g_chunkCount / 2)
        return g_chunkCount - distance;
    return distance;
}
