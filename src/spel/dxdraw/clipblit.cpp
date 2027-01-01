// Drawing on the screens, without what lies outside them. Original file: C:\libraries\dxdraw\Clipblit.cpp.
// SetOnEvenColumns lies between Pformat.cpp and it, so for that one the file is a guess. The names are ours.
#include "ascii.h"
#include "clipblit.h"
#include "initlib.h"
#include "sprite.h"
#include "surface.h"

#define SOURCE "C:\\libraries\\dxdraw\\Clipblit.cpp"

// Draws the part "from" of the surface to the part "to" of the screen, for CopyScreen and StretchScreen.
#define COPY(screen, surface, line)                                                                                    \
    {                                                                                                                  \
        HRESULT result = screen->Blt(&to, surface, &from, blitFlags, 0);                                               \
        if (result != DD_OK)                                                                                           \
            FatalError(" %s(%d) : blitting error (%s).", SOURCE, line, GetDirectDrawError(result));                    \
    }

// The same for DrawImage and DrawCharacter.
#define DRAW(screen, name, surface, index, blitFlags, line)                                                            \
    {                                                                                                                  \
        RestoreSurface(screen);                                                                                        \
        HRESULT result = screen->Blt(&to, surface, &from, blitFlags, 0);                                               \
        if (result != DD_OK)                                                                                           \
            FatalError(" %s(%d) : set mem image (%d) to " name                                                         \
                       " blitting error (%d,%d) , (%d,%d) , (%d,%d) (%d,%d) (%s).",                                    \
                       SOURCE, line, index, x, y, width, height, left, top, g_images[index].m_width,                   \
                       g_images[index].m_height, GetDirectDrawError(result));                                          \
    }

// 1 when characters are only drawn at an even x.
// GLOBAL: SPEL 0x0050ceac
int g_onEvenColumns = 1;

// The part of the screen that DrawImage and DrawCharacter may change.
// GLOBAL: SPEL 0x0059080c
int g_clipBottom = 0;

// GLOBAL: SPEL 0x00590810
int g_clipRight = 0;

// GLOBAL: SPEL 0x00590814
int g_clipLeft = 0;

// GLOBAL: SPEL 0x00590818
int g_clipTop = 0;

// GLOBAL: SPEL 0x00590820
int g_hasClipLimits = 0;

// FUNCTION: SPEL 0x00497570
void SetOnEvenColumns(int onEvenColumns)
{
    g_onEvenColumns = onEvenColumns;
}

// FUNCTION: SPEL 0x00497580
void SetClipLimits(int left, int top, int right, int bottom)
{
    if (left < 0 || left > right)
        FatalError(" %s(%d) : illegal clipping limit top x.", SOURCE, 59);
    if (top < 0 || top > bottom)
        FatalError(" %s(%d) : illegal clipping limit top y.", SOURCE, 62);
    if (right > g_screenWidth)
        FatalError(" %s(%d) : illegal clipping limit bottom x.", SOURCE, 65);
    if (bottom > g_screenHeight)
        FatalError(" %s(%d) : illegal clipping limit bottom y.", SOURCE, 68);
    g_clipLeft = left;
    g_clipTop = top;
    g_clipRight = right;
    g_clipBottom = bottom;
    g_hasClipLimits = 1;
}

// FUNCTION: SPEL 0x00497630
void CopyScreen(int source, int destination, int left, int top, int right, int bottom, int flags)
{
    int blitFlags = DDBLT_WAIT;
    if (flags & DRAW_TRANSPARENT)
        blitFlags = DDBLT_WAIT | DDBLT_KEYSRC;
    if (right < 0 || left > g_screenWidth || bottom < 0 || top > g_screenHeight)
        return;
    if (source == destination)
        return;
    if (left < 0)
        left = 0;
    if (top < 0)
        top = 0;
    if (bottom > g_screenHeight)
        bottom = g_screenHeight;
    if (right > g_screenWidth)
        right = g_screenWidth;
    if (left >= right || top >= bottom)
        return;
    RECT from;
    RECT to;
    to.left = left;
    to.right = right;
    to.top = top;
    to.bottom = bottom;
    from.left = left;
    from.right = right;
    from.top = top;
    from.bottom = bottom;
    switch (destination)
    {
    case SCREEN_FRONT:
        RestoreSurface(g_frontSurface);
        if (source == SCREEN_BACK)
        {
            RestoreSurface(g_backSurface);
            COPY(g_frontSurface, g_backSurface, 165)
        }
        else
        {
            RestoreSurface(g_bufferScreen);
            COPY(g_frontSurface, g_bufferScreen, 174)
        }
        break;
    case SCREEN_BACK:
        RestoreSurface(g_backSurface);
        if (source == SCREEN_FRONT)
        {
            RestoreSurface(g_frontSurface);
            COPY(g_backSurface, g_frontSurface, 190)
        }
        else
        {
            RestoreSurface(g_bufferScreen);
            COPY(g_backSurface, g_bufferScreen, 200)
        }
        break;
    case SCREEN_BUFFER:
        RestoreSurface(g_bufferScreen);
        if (source == SCREEN_FRONT)
        {
            RestoreSurface(g_frontSurface);
            COPY(g_bufferScreen, g_frontSurface, 215)
        }
        else
        {
            RestoreSurface(g_backSurface);
            COPY(g_bufferScreen, g_backSurface, 225)
        }
        break;
    default:
        FatalError(" %s(%d) : unidentified focus error (%d).\n", SOURCE, 230, source);
    }
}

// FUNCTION: SPEL 0x00497910
void StretchScreen(int source, int destination, int left, int top, int right, int bottom, int toLeft, int toTop,
                   int toRight, int toBottom, int flags)
{
    int blitFlags = DDBLT_WAIT;
    if (flags & DRAW_TRANSPARENT)
        blitFlags = DDBLT_WAIT | DDBLT_KEYSRC;
    if (right < 0 || left > g_screenWidth || bottom < 0 || top > g_screenHeight)
        return;
    if (left < 0)
        left = 0;
    if (top < 0)
        top = 0;
    if (bottom > g_screenHeight)
        bottom = g_screenHeight;
    if (right > g_screenWidth)
        right = g_screenWidth;
    if (left >= right || top >= bottom)
        return;
    RECT from;
    RECT to;
    to.left = toLeft;
    to.right = toRight;
    to.top = toTop;
    to.bottom = toBottom;
    from.left = left;
    from.right = right;
    from.top = top;
    from.bottom = bottom;
    switch (destination)
    {
    case SCREEN_FRONT:
        RestoreSurface(g_frontSurface);
        switch (source)
        {
        case SCREEN_FRONT:
            COPY(g_frontSurface, g_frontSurface, 320)
            break;
        case SCREEN_BACK:
            RestoreSurface(g_backSurface);
            COPY(g_frontSurface, g_backSurface, 329)
            break;
        case SCREEN_BUFFER:
            RestoreSurface(g_bufferScreen);
            COPY(g_frontSurface, g_bufferScreen, 338)
            break;
        }
        break;
    case SCREEN_BACK:
        RestoreSurface(g_backSurface);
        switch (source)
        {
        case SCREEN_FRONT:
            RestoreSurface(g_frontSurface);
            COPY(g_backSurface, g_frontSurface, 387)
            break;
        case SCREEN_BACK:
            COPY(g_backSurface, g_backSurface, 393)
            break;
        case SCREEN_BUFFER:
            RestoreSurface(g_bufferScreen);
            COPY(g_backSurface, g_bufferScreen, 402)
            break;
        }
        break;
    case SCREEN_BUFFER:
        RestoreSurface(g_bufferScreen);
        switch (source)
        {
        case SCREEN_FRONT:
            RestoreSurface(g_frontSurface);
            COPY(g_bufferScreen, g_frontSurface, 355)
            break;
        case SCREEN_BACK:
            RestoreSurface(g_backSurface);
            COPY(g_bufferScreen, g_backSurface, 364)
            break;
        case SCREEN_BUFFER:
            COPY(g_bufferScreen, g_bufferScreen, 370)
            break;
        }
        break;
    default:
        FatalError(" %s(%d) : unidentified focus error (%d).\n", SOURCE, 408, source);
    }
}

// Draws nothing. The original has one function for all empty ones, 0x004b80b0, and that one has another name here.
// The name and the parameters are a guess, from the call in DrawImage.
void DrawPixels(void* screenPixels, const char* pixels, int x, int y, int width, int height, int skip, int pitch)
{
}

// FUNCTION: SPEL 0x00497cb0
void DrawImage(int screen, int image, int x, int y, int flags)
{
    int left;
    int top;
    int width;
    int height;
    int blitFlags = DDBLT_WAIT | DDBLT_KEYSRC;
    if (image < 0 || image > g_imageCount)
        FatalError(" %s(%d) : illegal array index %d\n", SOURCE, 690, image);
    if (!g_images[image].m_isAllocated)
        FatalError(" %s(%d) : blt with unallocated mem image %d\n", SOURCE, 693, image);
    if (g_images[image].m_allocType == IMAGE_MEMORY)
    {
        void* screenPixels;
        int pitch;
        switch (screen)
        {
        case SCREEN_FRONT:
            screenPixels = LockSurface(g_frontSurface);
            pitch = g_frontPitch;
            break;
        case SCREEN_BACK:
            screenPixels = LockSurface(g_backSurface);
            pitch = g_backPitch;
            break;
        case SCREEN_BUFFER:
            screenPixels = LockSurface(g_bufferScreen);
            pitch = g_bufferPitch;
            break;
        default:
            FatalError(" %s(%d) : unidentified focus error (%d).\n", SOURCE, 712, screen);
            break;
        }
        width = g_images[image].m_width;
        height = g_images[image].m_height;
        if (!(flags & DRAW_FROM_CORNER))
        {
            x -= g_images[image].m_originX;
            y -= g_images[image].m_originY;
        }
        char* pixels = (char*)g_images[image].m_pixels;
        if (flags & DRAW_CLIPPED)
        {
            // How many pixels of each line of the image are left out.
            int skip = 0;
            if (!g_hasClipLimits)
                FatalError(" %s(%d) : no clipping limit set\n", SOURCE, 733);
            if (x + width < g_clipLeft || x > g_clipRight || y + height < g_clipTop || y > g_clipBottom)
                return;
            if (y < g_clipTop)
            {
                pixels += (g_clipTop - y) * width;
                height += y - g_clipTop;
                y = g_clipTop;
                if (height <= 0)
                    return;
            }
            if (y + height > g_clipBottom)
            {
                height = g_clipBottom - y;
                if (height <= 0)
                    return;
            }
            if (x < g_clipLeft)
            {
                skip = g_clipLeft - x;
                pixels += skip;
                width -= skip;
                x = g_clipLeft;
                if (width <= 0)
                    return;
            }
            if (x + width > g_clipRight)
            {
                skip = x + width - g_clipRight;
                width = g_clipRight - x;
                if (width <= 0)
                    return;
            }
            DrawPixels(screenPixels, pixels, x, y, width, height, skip, pitch);
        }
        else
        {
            DrawPixels(screenPixels, pixels, x, y, width, height, 0, pitch);
        }
        switch (screen)
        {
        case SCREEN_FRONT:
            UnlockSurface(g_frontSurface, screenPixels);
            break;
        case SCREEN_BACK:
            UnlockSurface(g_backSurface, screenPixels);
            break;
        case SCREEN_BUFFER:
            UnlockSurface(g_bufferScreen, screenPixels);
            break;
        default:
            FatalError(" %s(%d) : unidentified focus error (%d).\n", SOURCE, 841, screen);
            break;
        }
    }
    else
    {
        left = 0;
        top = 0;
        if (flags & DRAW_OPAQUE)
            blitFlags = DDBLT_WAIT;
        width = g_images[image].m_width;
        height = g_images[image].m_height;
        if (!(flags & DRAW_FROM_CORNER))
        {
            x -= g_images[image].m_originX;
            y -= g_images[image].m_originY;
        }
        if (!g_hasClipLimits)
            FatalError(" %s(%d) : no clipping limit set\n", SOURCE, 866);
        if (x + width < g_clipLeft || x > g_clipRight || y + height < g_clipTop || y > g_clipBottom)
            return;
        if (y < g_clipTop)
        {
            top = g_clipTop - y;
            y = g_clipTop;
            height -= top;
            if (height <= 0)
                return;
        }
        if (y + height > g_clipBottom)
        {
            height = g_clipBottom - y;
            if (height <= 0)
                return;
        }
        if (x < g_clipLeft)
        {
            left = g_clipLeft - x;
            x = g_clipLeft;
            width -= left;
            if (width <= 0)
                return;
        }
        if (x + width > g_clipRight)
        {
            width = g_clipRight - x;
            if (width <= 0)
                return;
        }
        RECT from;
        RECT to;
        to.left = x;
        to.right = x + width;
        to.top = y;
        to.bottom = y + height;
        from.left = left;
        from.right = left + width;
        from.top = top;
        from.bottom = top + height;
        if (g_images[image].m_surface->IsLost() != DD_OK)
        {
            Log(" %s(%d) : had to restore %d\n", SOURCE, 925, image);
            g_images[image].m_surface->Restore();
        }
        switch (screen)
        {
        case SCREEN_FRONT:
            DRAW(g_frontSurface, "screen", g_images[image].m_surface, image, blitFlags, 936)
            break;
        case SCREEN_BACK:
            DRAW(g_backSurface, "back screen", g_images[image].m_surface, image, blitFlags, 944)
            break;
        case SCREEN_BUFFER:
            DRAW(g_bufferScreen, "buffer screen", g_images[image].m_surface, image, blitFlags, 952)
            break;
        }
    }
}

// Two bugs of the original: the errors about the blitting use the number of the character as that of an image, and
// the first one misses the comma between its text and the path.
// FUNCTION: SPEL 0x004982e0
void DrawCharacter(int screen, int character, int x, int y, int flags)
{
    int left = 0;
    int top = 0;
    if (character < 0 || character >= g_font->m_glyphCount)
        FatalError(" %s(%d) : illegal character index %d (max=%d)\n" SOURCE, 1115, character, g_font->m_glyphCount);
    switch (g_font->m_glyphs[character].m_type)
    {
    case GLYPH_OWN:
        int width = g_font->m_glyphs[character].m_image->m_width;
        int height = g_font->m_glyphs[character].m_image->m_height;
        if (!g_hasClipLimits)
            FatalError(" %s(%d) : no clipping limit set\n", SOURCE, 1134);
        if (x + width < g_clipLeft || x > g_clipRight || y + height < g_clipTop || y > g_clipBottom)
            return;
        if (y < g_clipTop)
        {
            top = g_clipTop - y;
            y = g_clipTop;
            height -= top;
            if (height <= 0)
                return;
        }
        if (y + height > g_clipBottom)
        {
            height = g_clipBottom - y;
            if (height <= 0)
                return;
        }
        if (x < g_clipLeft)
        {
            left = g_clipLeft - x;
            x = g_clipLeft;
            width -= left;
            if (width <= 0)
                return;
        }
        if (x + width > g_clipRight)
        {
            width = g_clipRight - x;
            if (width <= 0)
                return;
        }
        if (g_onEvenColumns)
            x = x / 2 * 2;
        RECT from;
        RECT to;
        to.left = x;
        to.top = y;
        to.right = x + width;
        to.bottom = y + height;
        from.left = left;
        from.top = top;
        from.right = left + width;
        from.bottom = top + height;
        if (g_font->m_glyphs[character].m_image->m_surface->IsLost() != DD_OK)
        {
            Log(" %s(%d) : had to restore %d\n", SOURCE, 1197, character);
            g_font->m_glyphs[character].m_image->m_surface->Restore();
        }
        switch (screen)
        {
        case SCREEN_FRONT:
            DRAW(g_frontSurface, "screen", g_font->m_glyphs[character].m_image->m_surface, character,
                 DDBLT_WAIT | DDBLT_KEYSRC, 1207)
            break;
        case SCREEN_BACK:
            DRAW(g_backSurface, "back screen", g_font->m_glyphs[character].m_image->m_surface, character,
                 DDBLT_WAIT | DDBLT_KEYSRC, 1215)
            break;
        case SCREEN_BUFFER:
            DRAW(g_bufferScreen, "buffer screen", g_font->m_glyphs[character].m_image->m_surface, character,
                 DDBLT_WAIT | DDBLT_KEYSRC, 1223)
            break;
        }
    }
}

// FUNCTION: SPEL 0x004986b0
void CopySurface(IDirectDrawSurface* source, IDirectDrawSurface* destination, int left, int top, int right, int bottom,
                 int toLeft, int toTop, int toRight, int toBottom, int flags)
{
    DDSURFACEDESC description;
    DDSURFACEDESC toDescription;
    RECT from;
    RECT to;
    HRESULT result;
    int blitFlags = DDBLT_WAIT;
    description.dwSize = sizeof(description);
    description.dwFlags = DDSD_HEIGHT | DDSD_WIDTH;
    toDescription.dwSize = sizeof(toDescription);
    toDescription.dwFlags = DDSD_HEIGHT | DDSD_WIDTH;
    result = source->GetSurfaceDesc(&description);
    if (result != DD_OK)
        FatalError(" %s(%d) : DDError: blt_surf_2_surf : getting source surface desc (%s).", SOURCE, 1392,
                   GetDirectDrawError(result));
    result = destination->GetSurfaceDesc(&toDescription);
    if (result != DD_OK)
        FatalError(" %s(%d) : DDError: blt_surf_2_surf : getting dest surface desc (%s).", SOURCE, 1396,
                   GetDirectDrawError(result));
    if (flags & DRAW_TRANSPARENT)
        blitFlags |= DDBLT_KEYSRC;
    if (left < 0)
        left = 0;
    if (top < 0)
        top = 0;
    if (toLeft < 0)
        toLeft = 0;
    if (toTop < 0)
        toTop = 0;
    if (right <= 0 || bottom <= 0 || left > (int)description.dwWidth || top > (int)description.dwHeight)
        return;
    if (toRight <= 0 || toBottom <= 0 || toLeft > (int)toDescription.dwWidth || toTop > (int)toDescription.dwHeight)
        return;
    if (right > (int)description.dwWidth)
        right = description.dwWidth;
    if (bottom > (int)description.dwHeight)
        bottom = description.dwHeight;
    if (toRight > (int)toDescription.dwWidth)
        toRight = toDescription.dwWidth;
    if (toBottom > (int)toDescription.dwHeight)
        toBottom = toDescription.dwHeight;
    if (left == right || top == bottom || toLeft == toRight || toTop == toBottom)
        return;
    from.left = left;
    from.right = right;
    from.top = top;
    from.bottom = bottom;
    to.left = toLeft;
    to.right = toRight;
    to.top = toTop;
    to.bottom = toBottom;
    if (to.right > 0 && to.bottom > 0 && from.right > 0 && from.bottom > 0)
    {
        result = destination->Blt(&to, source, &from, blitFlags, 0);
        if (result != DD_OK)
            FatalError(" %s(%d) : blt_surf_2_surf blitting error (%s).", SOURCE, 1455, GetDirectDrawError(result));
    }
}

// Makes the picture as large as the other surface. Gives 1 when that worked.
// FUNCTION: SPEL 0x00498910
int StretchSurface(IDirectDrawSurface* source, IDirectDrawSurface* destination)
{
    DDSURFACEDESC description;
    DDSURFACEDESC toDescription;
    RECT from;
    RECT to;
    HRESULT result;
    description.dwSize = sizeof(description);
    description.dwFlags = DDSD_HEIGHT | DDSD_WIDTH;
    toDescription.dwSize = sizeof(toDescription);
    toDescription.dwFlags = DDSD_HEIGHT | DDSD_WIDTH;
    result = source->GetSurfaceDesc(&description);
    if (result != DD_OK)
        FatalError(" %s(%d) : DDError: blt_surf_2_surf : getting source surface desc (%s).", SOURCE, 1498,
                   GetDirectDrawError(result));
    result = destination->GetSurfaceDesc(&toDescription);
    if (result != DD_OK)
        FatalError(" %s(%d) : DDError: blt_surf_2_surf : getting dest surface desc (%s).", SOURCE, 1502,
                   GetDirectDrawError(result));
    from.left = 0;
    from.top = 0;
    from.right = description.dwWidth;
    from.bottom = description.dwHeight;
    to.left = 0;
    to.top = 0;
    to.right = toDescription.dwWidth;
    to.bottom = toDescription.dwHeight;
    return destination->Blt(&to, source, &from, DDBLT_WAIT, 0) == DD_OK;
}

// FUNCTION: SPEL 0x00498a10
void SetFontSpacing(int spacing, int lineSpacing)
{
    g_font->m_spacing = spacing;
    g_fontSpacing = spacing;
    g_font->m_lineSpacing = lineSpacing;
    g_fontLineSpacing = lineSpacing;
}
