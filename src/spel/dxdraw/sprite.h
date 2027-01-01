// Pictures in memory and the animations that are made of them. From Davilex's dxdraw library; the names are ours.
#ifndef SPRITE_H
#define SPRITE_H

struct IDirectDrawSurface;

// How the pixels of an image are stored.
enum ImageType
{
    IMAGE_LOAD = 1, // added to the type: read the images at once
    IMAGE_SURFACE = 2,
    IMAGE_MEMORY = 4
};

struct Image
{
    void* m_pixels;
    IDirectDrawSurface* m_surface;
    int m_width;
    int m_height;
    int m_originX;
    int m_originY;
    int m_allocType;
    int m_isAllocated;
};

struct Frame
{
    int m_unk0x00;
    int m_image;
};

struct Animation
{
    int m_frameCount;
    int m_unk0x04;
    Frame* m_frames;
};

extern int g_imageCount;         // 0x0050d38c
extern Animation* g_animations; // 0x00590844
extern Image* g_images;         // 0x00590860

int SetAnimations(const Animation* animations);                           // 0x00499390
int LoadImages(const char* path, const char* indexPath, const int* list); // 0x004998d0
int FreeImages(const int* list);                                          // 0x00499d40
int OpenImages(const char* path, int flags);                              // 0x00499da0

// A list of images, collected from animations. It ends with -1.
extern int g_imageList[]; // 0x00590f48

void ClearImageList();                                                // 0x0049bb50
void AddAnimationImages(const Animation* animations, const int* list); // 0x0049bbd0

#endif
