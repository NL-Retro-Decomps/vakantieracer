// The images and the animations. Original file: C:\libraries\dxdraw\Sprite.cpp. The functions before 0x499490
// lie between Ascii.cpp and it, and those from 0x499d40 between it and Hwinfo.cpp. The names are ours, except
// alloc_mem_images.
#include "sprite.h"

#include <stdio.h>
#include <stdlib.h>

#include "initlib.h"
#include "pformat.h"
#include "surface.h"

#define SOURCE "C:\\libraries\\dxdraw\\Sprite.cpp"

const int ERROR_FILE_OPEN = 1000;
const int ERROR_FILE_READ = 1001;
const int ERROR_MEMORY = 2000;

int AllocateAnimations(int count); // 0x00499430

// GLOBAL: SPEL 0x0050d388
int g_animationCount = -1;

// GLOBAL: SPEL 0x0050d38c
int g_imageCount = -1;

// GLOBAL: SPEL 0x00590844
Animation* g_animations = 0;

// GLOBAL: SPEL 0x00590848
int g_animationsAreReady = 0;

// GLOBAL: SPEL 0x00590854
int g_unk0x00590854 = 0;

// GLOBAL: SPEL 0x0059085c
int g_unk0x0059085c = 0;

// GLOBAL: SPEL 0x00590860
Image* g_images = 0;

// GLOBAL: SPEL 0x00590864
int g_loadedPixelCount = 0;

// GLOBAL: SPEL 0x00590868
int g_imagesAreReady = 0;

// GLOBAL: SPEL 0x0059086c
int g_imagesAreLoaded = 0;

// The list ends with -1. The program keeps its own copy.
// FUNCTION: SPEL 0x00499390
int SetAnimations(const Animation* animations)
{
    int count = 0;
    while (animations[count].m_unk0x04 != -1 && animations[count].m_frameCount != -1)
        count++;
    g_animationCount = count;
    if (AllocateAnimations(count))
        return ERROR_MEMORY;
    for (int i = 0; i < g_animationCount; i++)
    {
        g_animations[i].m_frameCount = animations[i].m_frameCount;
        g_animations[i].m_unk0x04 = animations[i].m_unk0x04;
        g_animations[i].m_frames = animations[i].m_frames;
    }
    g_animationsAreReady = 1;
    return 0;
}

// FUNCTION: SPEL 0x00499430
int AllocateAnimations(int count)
{
    g_animationCount = count;
    g_animations = (Animation*)LocalAlloc(LPTR, count * sizeof(Animation));
    if (!g_animations)
        return ERROR_MEMORY;
    for (int i = 0; i < count; i++)
    {
        g_animations[i].m_frames = 0;
        g_animations[i].m_unk0x04 = 0;
        g_animations[i].m_frameCount = 0;
    }
    return 0;
}

// FUNCTION: SPEL 0x00499490
int alloc_mem_images(int count, int allocType)
{
    if (count <= 0)
        return ERROR_MEMORY;
    g_imageCount = count;
    g_images = (Image*)LocalAlloc(LPTR, count * sizeof(Image));
    if (!g_images)
        return ERROR_MEMORY;
    switch (allocType)
    {
    case IMAGE_SURFACE:
    case IMAGE_MEMORY:
        break;
    default:
        FatalError(" %s(%d) : alloc_mem_images : unkown alloc type %d\n", SOURCE, 226, allocType);
        break;
    }
    for (int i = 0; i < g_imageCount; i++)
    {
        g_images[i].m_pixels = 0;
        g_images[i].m_allocType = allocType;
        g_images[i].m_isAllocated = 0;
    }
    g_imagesAreReady = 1;
    return 0;
}

// The first of the two branches for a surface tests another variable than the surface.
// FUNCTION: SPEL 0x00499540
int AllocateImage(int index)
{
    DDCOLORKEY colorKey;
    HRESULT result;
    if (index < 0 || index >= g_imageCount)
        FatalError(" %s(%d) : index out of mem_image array failure %d\n", SOURCE, 278, index);
    if (g_images[index].m_width <= 0)
        FatalError(" %s(%d) : illegal mem_xsize ( %d ) = %d\n", SOURCE, 282, index, g_images[index].m_width);
    if (g_images[index].m_height <= 0)
        FatalError(" %s(%d) : illegal mem_ysize ( %d ) = %d\n", SOURCE, 285, index, g_images[index].m_height);
    int size = g_images[index].m_height * g_images[index].m_width;
    switch (g_images[index].m_allocType)
    {
    case IMAGE_MEMORY:
        if (size <= 0)
            FatalError(" %s(%d) : error illegal mem image size %d (%d,%d)\n", SOURCE, 295, size,
                       g_images[index].m_width, g_images[index].m_height);
        g_images[index].m_pixels = LocalAlloc(LPTR, size);
        if (!g_images[index].m_pixels)
            return ERROR_MEMORY;
        g_images[index].m_isAllocated = 1;
        break;
    case IMAGE_SURFACE:
        if (g_unk0x00590854)
        {
            g_images[index].m_surface = CreateSurface(g_images[index].m_width, g_images[index].m_height);
            if (!g_unk0x0059085c)
                return ERROR_MEMORY;
        }
        else
        {
            g_images[index].m_surface = CreateSurface(g_images[index].m_width, g_images[index].m_height);
            if (!g_images[index].m_surface)
                return ERROR_MEMORY;
        }
        switch (g_pixelFormat)
        {
        case PIXEL_FORMAT_NONE:
            colorKey.dwColorSpaceLowValue = colorKey.dwColorSpaceHighValue = g_transparentIndex;
            break;
        case PIXEL_FORMAT_24_TO_16:
            colorKey.dwColorSpaceLowValue = colorKey.dwColorSpaceHighValue = ConvertColor(g_transparentColor, 24);
            break;
        default:
            colorKey.dwColorSpaceLowValue = colorKey.dwColorSpaceHighValue = ConvertColor(g_transparentIndex, 8);
            break;
        }
        result = g_images[index].m_surface->SetColorKey(DDCKEY_SRCBLT, &colorKey);
        if (result != DD_OK)
            FatalError(" %s(%d) : failed to set color key(%s)\n", SOURCE, 333, GetDirectDrawError(result));
        g_images[index].m_isAllocated = 1;
        break;
    default:
        FatalError(" %s(%d) : illegal alloc type %d for mem image #%d\n", SOURCE, 338, g_images[index].m_allocType,
                   index);
        break;
    }
    return 0;
}

// The pixels come from LocalAlloc, but the original gives them back with free.
// FUNCTION: SPEL 0x00499750
int FreeImage(int index)
{
    if (index < 0 || index >= g_imageCount)
        FatalError(" %s(%d) : index out of mem_image array failure %d\n", SOURCE, 346, index);
    switch (g_images[index].m_allocType)
    {
    case IMAGE_MEMORY:
        if (g_images[index].m_isAllocated)
        {
            g_images[index].m_isAllocated = 0;
            free(g_images[index].m_pixels);
        }
        break;
    case IMAGE_SURFACE:
        if (g_images[index].m_isAllocated)
        {
            g_images[index].m_isAllocated = 0;
            g_images[index].m_surface->Release();
        }
        break;
    default:
        FatalError(" %s(%d) : illegal alloc type %d for mem image #%d\n", SOURCE, 363, g_images[index].m_allocType,
                   index);
        break;
    }
    return 0;
}

// FUNCTION: SPEL 0x00499810
int LockImage(int index, int* pitch)
{
    if (index < 0 || index >= g_imageCount)
        FatalError(" %s(%d) : index out of mem_image array failure %d\n", SOURCE, 404, index);
    if (g_images[index].m_allocType == IMAGE_SURFACE)
        g_images[index].m_pixels = LockSurface(g_images[index].m_surface, pitch);
    else
        *pitch = g_images[index].m_width;
    return 0;
}

// FUNCTION: SPEL 0x00499880
int UnlockImage(int index)
{
    if (index < 0 || index >= g_imageCount)
        FatalError(" %s(%d) : index out of mem_image array failure %d\n", SOURCE, 427, index);
    if (g_images[index].m_allocType == IMAGE_SURFACE)
        UnlockSurface(g_images[index].m_surface, g_images[index].m_pixels);
    return 0;
}

// Reads the images of the list, which ends with -1. The index file has the place of each image in the other file.
// The message about a seek error uses the index before it is set.
// FUNCTION: SPEL 0x004998d0
int LoadImages(const char* path, const char* indexPath, const int* list)
{
    if (g_imagesAreLoaded)
    {
        FILE* file = fopen(path, "rb");
        if (!file)
            return ERROR_FILE_OPEN;
        FILE* indexFile = fopen(indexPath, "rb");
        if (!indexFile)
        {
            fclose(file);
            return ERROR_FILE_OPEN;
        }
        g_loadedPixelCount = 0;
        int index;
        for (int i = 0; list[i] >= 0; i++)
        {
            int offset;
            int pitch;
            short value;
            int x;
            int y;
            fseek(indexFile, list[i] * 4 - 2, SEEK_SET);
            if (ferror(indexFile))
                FatalError("%s(%d) : index file seek error (probably wrong index %d)", SOURCE, 479, list[index]);
            fread(&offset, 1, 4, indexFile);
            if (ferror(indexFile))
            {
                fclose(file);
                return ERROR_FILE_READ;
            }
            fseek(file, offset, SEEK_SET);
            if (ferror(file))
            {
                fclose(file);
                return ERROR_FILE_READ;
            }
            index = list[i];
            fread(&g_images[index].m_width, 1, 2, file);
            fread(&g_images[index].m_height, 1, 2, file);
            fread(&value, 1, 2, file);
            g_images[index].m_originX = value;
            fread(&value, 1, 2, file);
            g_images[index].m_originY = value;
            g_loadedPixelCount += g_images[index].m_height * g_images[index].m_width;
            AllocateImage(index);
            LockImage(index, &pitch);
            char* line = (char*)g_images[index].m_pixels;
            switch (g_pixelFormat)
            {
            case PIXEL_FORMAT_24_TO_16:
                Log("converting from 24 to 16 bits\n");
                for (y = 0; y < g_images[index].m_height; y++)
                {
                    unsigned short* pixel = (unsigned short*)line;
                    for (x = 0; x < g_images[index].m_width; x++)
                    {
                        unsigned char red;
                        unsigned char green;
                        unsigned char blue;
                        fread(&red, 1, 1, file);
                        fread(&green, 1, 1, file);
                        fread(&blue, 1, 1, file);
                        *pixel++ = ConvertColor((blue << 8 | green) << 8 | red, 24);
                    }
                    line += pitch;
                }
                break;
            case PIXEL_FORMAT_16:
                Log("converting to 16 bits\n");
                for (y = 0; y < g_images[index].m_height; y++)
                {
                    unsigned short* pixel = (unsigned short*)line;
                    for (x = 0; x < g_images[index].m_width; x++)
                    {
                        unsigned char color;
                        fread(&color, 1, 1, file);
                        *pixel++ = ConvertColor(color, 8);
                    }
                    line += pitch;
                }
                break;
            case PIXEL_FORMAT_24:
                Log("converting to 24 bits\n");
                for (y = 0; y < g_images[index].m_height; y++)
                {
                    char* pixel = line;
                    for (x = 0; x < g_images[index].m_width; x++)
                    {
                        unsigned char color;
                        fread(&color, 1, 1, file);
                        WriteColor(color, 8, pixel);
                        pixel += 3;
                    }
                    line += pitch;
                }
                break;
            case PIXEL_FORMAT_NONE:
                Log("pf none\n");
                for (y = 0; y < g_images[index].m_height; y++)
                {
                    fread(line, 1, g_images[index].m_width, file);
                    line += pitch;
                }
                break;
            }
            UnlockImage(index);
        }
        fclose(indexFile);
        fclose(file);
    }
    return 0;
}

// The list ends with -1.
// FUNCTION: SPEL 0x00499d40
int FreeImages(const int* list)
{
    if (!g_imagesAreLoaded)
        return 0;
    while (*list >= 0)
    {
        FreeImage(*list);
        list++;
    }
    return 0;
}

// FUNCTION: SPEL 0x00499d70
int FreeAllImages()
{
    if (!g_imagesAreLoaded)
        return 0;
    for (int i = 0; i < g_imageCount; i++)
        FreeImage(i);
    return 0;
}

// Makes the list of images. With IMAGE_LOAD it reads them all.
// FUNCTION: SPEL 0x00499da0
int OpenImages(const char* path, int flags)
{
    short count;
    FILE* file = fopen(path, "rb");
    if (!file)
        return ERROR_FILE_OPEN;
    rewind(file);
    fread(&count, 1, 2, file);
    g_imageCount = count + 1;
    Log("%s maxmemimages = %d\n", path, g_imageCount);
    int isLoading;
    if ((flags & IMAGE_LOAD) == IMAGE_LOAD)
        isLoading = 1;
    else
        isLoading = 0;
    int allocType = flags - isLoading;
    if (alloc_mem_images(g_imageCount, allocType))
        return ERROR_MEMORY;
    if (isLoading)
    {
        g_imagesAreLoaded = 1;
        Log("%s allocating images\n", path);
        for (int i = 0; i < g_imageCount; i++)
        {
            short width;
            short height;
            short value1;
            short value2;
            int pitch;
            int x;
            int y;
            Log("%s allocating image %d\n", path, i);
            fread(&width, 1, 2, file);
            fread(&height, 1, 2, file);
            fread(&value1, 1, 2, file);
            fread(&value2, 1, 2, file);
            g_images[i].m_width = width;
            g_images[i].m_height = height;
            g_images[i].m_originX = value1;
            g_images[i].m_originY = value2;
            AllocateImage(i);
            LockImage(i, &pitch);
            char* line = (char*)g_images[i].m_pixels;
            switch (g_pixelFormat)
            {
            case PIXEL_FORMAT_24_TO_16:
                Log("converting from 24 to 16 bits\n");
                for (y = 0; y < g_images[i].m_height; y++)
                {
                    unsigned short* pixel = (unsigned short*)line;
                    for (x = 0; x < g_images[i].m_width; x++)
                    {
                        unsigned char red;
                        unsigned char green;
                        unsigned char blue;
                        fread(&red, 1, 1, file);
                        fread(&green, 1, 1, file);
                        fread(&blue, 1, 1, file);
                        *pixel++ = ConvertColor((blue << 8 | green) << 8 | red, 24);
                    }
                    line += pitch;
                }
                break;
            case PIXEL_FORMAT_16:
                for (y = 0; y < height; y++)
                {
                    unsigned short* pixel = (unsigned short*)line;
                    for (x = 0; x < width; x++)
                    {
                        unsigned char color;
                        fread(&color, 1, 1, file);
                        *pixel++ = ConvertColor(color, 8);
                    }
                    line += pitch;
                }
                break;
            case PIXEL_FORMAT_24:
                for (y = 0; y < height; y++)
                {
                    char* pixel = line;
                    for (x = 0; x < width; x++)
                    {
                        unsigned char color;
                        fread(&color, 1, 1, file);
                        WriteColor(color, 8, pixel);
                        pixel += 3;
                    }
                    line += pitch;
                }
                break;
            case PIXEL_FORMAT_NONE:
                for (y = 0; y < height; y++)
                {
                    fread(line, 1, width, file);
                    line += pitch;
                }
                break;
            }
            UnlockImage(i);
            if (ferror(file))
            {
                g_imagesAreLoaded = 0;
                fclose(file);
                return ERROR_FILE_READ;
            }
        }
        Log("%s allocating images done\n", path);
    }
    else if (g_imagesAreReady)
    {
        for (int i = 0; i < g_imageCount; i++)
        {
            g_images[i].m_pixels = 0;
            g_images[i].m_isAllocated = 0;
            g_images[i].m_allocType = allocType;
        }
    }
    fclose(file);
    g_imagesAreLoaded = 1;
    return 0;
}
