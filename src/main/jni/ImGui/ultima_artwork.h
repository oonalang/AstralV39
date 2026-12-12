#pragma once

#include "ultima_menu.h"
#include "stb_image.h"
#include <cstring>

namespace ultima_menu {

inline int ReservePortrait(ImFontAtlas &atlas)
{
    // Reuse the font texture so the renderer uploads the portrait on context recreation.
    atlas.Flags |= ImFontAtlasFlags_NoPowerOfTwoHeight;
    return atlas.AddCustomRectRegular(352, 528);
}

inline Portrait FinishPortrait(ImFontAtlas &atlas, int rectIndex)
{
    const ImFontAtlasCustomRect *rect = atlas.GetCustomRectByIndex(rectIndex);
    if (!rect->IsPacked())
        return {};

    static constexpr unsigned char jpeg[] = {
#include "Assets/Image/ultima_pilot.inc"
    };
    int width = 0, height = 0;
    unsigned char *decoded = stbi_load_from_memory(jpeg, sizeof(jpeg), &width, &height, nullptr, 4);
    if (!decoded)
        return {};

    Portrait portrait{};
    if (width == rect->Width && height == rect->Height) {
        unsigned char *pixels = nullptr;
        int atlasWidth = 0, atlasHeight = 0;
        atlas.GetTexDataAsRGBA32(&pixels, &atlasWidth, &atlasHeight);
        if (pixels) {
            for (int y = 0; y < height; ++y) {
                unsigned char *dst = pixels + 4 * ((rect->Y + y) * atlasWidth + rect->X);
                std::memcpy(dst, decoded + 4 * y * width, 4 * width);
            }
            atlas.CalcCustomRectUV(rect, &portrait.uvMin, &portrait.uvMax);
            const ImVec2 halfPixel(0.5f / atlasWidth, 0.5f / atlasHeight);
            portrait.uvMin += halfPixel;
            portrait.uvMax -= halfPixel;
            portrait.aspectRatio = static_cast<float>(width) / height;
            portrait.ready = true;
        }
    }
    stbi_image_free(decoded);
    return portrait;
}

} // namespace ultima_menu
