#pragma once

#ifndef IMGUI_DEFINE_MATH_OPERATORS
#define IMGUI_DEFINE_MATH_OPERATORS
#endif

#include "imgui_internal.h"
#include "imgui_settings.h"
#include "Assets/Fonts/Icon.h"
#include <cstdio>
#include <ctime>
#include <initializer_list>

namespace orbit_menu {

inline constexpr float kWidth = 1280.0f;
inline constexpr float kHeight = 720.0f;
inline constexpr int kFirstSkin = 5;
inline constexpr int kLastSkin = 11;

enum class Symbol { Font, Layers, Watch, Camo, Snowboard };

struct Page {
    const char *label;
    const char *icon;
    Symbol symbol = Symbol::Font;
};

inline constexpr Page pages[] = {
    {"Home", ICON_FA_HOME},
    {"Visual", ICON_FA_EYE},
    {"Aimbot", ICON_FA_CROSSHAIRS},
    {"Memory", ICON_FA_MICROCHIP},
    {"Weapon", ICON_FA_TH_LIST},
    {"Character", ICON_FA_USER},
    {"Watch", "", Symbol::Watch},
    {"Deadbox", ICON_FA_CUBE},
    {"Plane", ICON_FA_PLANE},
    {"Camo", "", Symbol::Camo},
    {"Snowboard", "", Symbol::Snowboard},
    {"Misc", ICON_FA_ELLIPSIS_H}
};

struct Portrait {
    ImVec2 uvMin;
    ImVec2 uvMax;
    float aspectRatio = 1.f;
    bool ready = false;
};

struct Navigation {
    bool skinsExpanded = false;
    int lastSkin = kFirstSkin;
};

inline bool IsSkinPage(int page)
{
    return page >= kFirstSkin && page <= kLastSkin;
}

inline ImVec2 WindowSize(ImVec2 display)
{
    const float ratio = ImMin(1.f, ImMin(display.x / kWidth, display.y / kHeight));
    return ImVec2(ImMax(1.f, ImFloor(kWidth * ratio)), ImMax(1.f, ImFloor(kHeight * ratio)));
}

struct Layout {
    ImVec2 min;
    ImVec2 max;
    ImVec2 railMin;
    ImVec2 railMax;
    float scale;
    float contentLeft;
    float contentRight;
    float footerY;

    ImVec2 ContentMin(bool showSkins) const
    {
        return ImVec2(contentLeft, min.y + (showSkins ? 218.f : 169.f) * scale);
    }

    ImVec2 ContentSize(bool showSkins) const
    {
        return ImVec2(contentRight - contentLeft, footerY - 12.f * scale - ContentMin(showSkins).y);
    }
};

inline Layout MakeLayout(ImVec2 pos, ImVec2 size)
{
    const float s = ImMin(size.x / kWidth, size.y / kHeight);
    Layout layout{};
    layout.min = pos;
    layout.max = pos + size;
    layout.scale = s;
    layout.railMin = pos + ImVec2(8.f, 61.f) * s;
    layout.railMax = pos + ImVec2(344.f, 677.f) * s;
    layout.contentLeft = pos.x + 362.f * s;
    layout.contentRight = layout.max.x - 28.f * s;
    layout.footerY = layout.max.y - 37.f * s;
    return layout;
}

inline ImFont *LabelFont()
{
    return font::inter_semibold ? font::inter_semibold : ImGui::GetFont();
}

inline ImFont *DisplayFont()
{
    return F50 ? F50 : LabelFont();
}

inline void DrawIcon(ImDrawList *draw, const Page &page, ImVec2 center, float scale, ImU32 ink)
{
    auto p = [&](float x, float y) { return center + ImVec2(x, y) * scale; };
    auto line = [&](float x, float y, float u, float v) {
        draw->AddLine(p(x, y), p(u, v), ink, 1.5f * scale);
    };
    switch (page.symbol) {
    case Symbol::Layers:
        for (int y : {-4, 0, 4}) {
            line(-8, y, 0, y + 4);
            line(0, y + 4, 8, y);
        }
        line(-8, -4, 0, -8);
        line(0, -8, 8, -4);
        break;
    case Symbol::Watch:
        draw->AddRect(p(-5, -5), p(5, 5), ink, 3.f * scale, 0, 1.5f * scale);
        line(-3, -7, 3, -7);
        line(-3, 7, 3, 7);
        line(0, -3, 0, 0);
        line(0, 0, 2, 1);
        break;
    case Symbol::Camo:
        for (int y : {-7, 1})
            for (int x : {-7, 1})
                draw->AddRectFilled(p(x, y), p(x + 6, y + 6), ink, 1.5f * scale);
        break;
    case Symbol::Snowboard: {
        const ImVec2 board[]{p(-6, 3), p(1, -7), p(4, -8), p(7, -5), p(6, -2), p(-1, 8), p(-4, 9), p(-7, 6)};
        draw->AddPolyline(board, IM_ARRAYSIZE(board), ink, ImDrawFlags_Closed, 1.4f * scale);
        line(-3, 0, 2, 4);
        break;
    }
    case Symbol::Font: {
        ImFont *font = F107 ? F107 : ImGui::GetFont();
        const float fontSize = 17.f * scale;
        const ImVec2 extent = font->CalcTextSizeA(fontSize, FLT_MAX, 0.f, page.icon);
        draw->AddText(font, fontSize, center - extent * .5f, ink, page.icon);
        break;
    }
    }
}

inline void DrawPortrait(ImDrawList *draw, const Layout &layout, const Portrait &portrait)
{
    if (!portrait.ready)
        return;

    const ImVec2 extent = layout.railMax - layout.railMin;
    const float crop = ImSaturate(extent.x / extent.y / portrait.aspectRatio);
    const ImVec2 uvExtent = (portrait.uvMax - portrait.uvMin) * ImVec2(crop, 1.f);
    const ImTextureID texture = ImGui::GetIO().Fonts->TexID;
    constexpr float xCuts[]{0.f, .56f, 1.f};
    constexpr float yCuts[]{0.f, .13f, .87f, 1.f};
    for (int y = 0; y < IM_ARRAYSIZE(yCuts) - 1; ++y) {
        for (int x = 0; x < IM_ARRAYSIZE(xCuts) - 1; ++x) {
            const ImVec2 from(xCuts[x], yCuts[y]);
            const ImVec2 to(xCuts[x + 1], yCuts[y + 1]);
            const int first = draw->VtxBuffer.Size;
            draw->AddImage(texture, layout.railMin + from * extent, layout.railMin + to * extent,
                           portrait.uvMin + from * uvExtent, portrait.uvMin + to * uvExtent);
            for (int i = first; i < draw->VtxBuffer.Size; ++i) {
                ImDrawVert &vertex = draw->VtxBuffer[i];
                const ImVec2 offset = (vertex.pos - layout.railMin) / extent;
                const float fadeX = ImSaturate((1.f - offset.x) / .44f);
                const float fadeY = ImSaturate(ImMin(offset.y, 1.f - offset.y) / .13f);
                const int alpha = static_cast<int>(242.f * fadeX * fadeY);
                vertex.col = IM_COL32(204, 202, 209, alpha);
            }
        }
    }
}

inline void DrawWindow(ImDrawList *draw, const Layout &layout, const Portrait &portrait)
{
    const float s = layout.scale;
    draw->AddRectFilled(layout.min, layout.max, IM_COL32(13, 13, 15, 252), 7.f * s);
    draw->AddRectFilledMultiColor(layout.min + ImVec2(1, 1), layout.max - ImVec2(1, 1),
        IM_COL32(25, 22, 27, 175), IM_COL32(17, 16, 19, 110),
        IM_COL32(12, 12, 14, 120), IM_COL32(14, 13, 16, 120));

    DrawPortrait(draw, layout, portrait);

    for (float x : {-1.f, 1.f}) {
        for (float y : {-1.f, 1.f}) {
            const ImVec2 corner(x < 0.f ? layout.min.x + 12.f * s : layout.max.x - 12.f * s,
                                y < 0.f ? layout.min.y + 12.f * s : layout.max.y - 12.f * s);
            const ImU32 ink = IM_COL32(131, 125, 135, 180);
            draw->AddLine(corner, corner - ImVec2(16.f * x * s, 0.f), ink, s);
            draw->AddLine(corner, corner - ImVec2(0.f, 16.f * y * s), ink, s);
        }
    }

    ImFont *brand = DisplayFont();
    const float brandSize = 24.f * s;
    const ImVec2 brandPos = layout.min + ImVec2(31.f, 23.f) * s;
    draw->AddText(brand, brandSize, brandPos, IM_COL32(241, 237, 240, 255), "SHAI");
    const float slashX = brandPos.x + brand->CalcTextSizeA(brandSize, FLT_MAX, 0.f, "SHAI").x + 11.f * s;
    draw->AddLine(ImVec2(slashX, brandPos.y + 17.f * s),
                  ImVec2(slashX + 8.f * s, brandPos.y + 2.f * s), IM_COL32(169, 161, 175, 255), 1.25f * s);
    draw->AddText(brand, brandSize, ImVec2(slashX + 18.f * s, brandPos.y), Theme::GetAccentU32(), "ORBIT");
    draw->AddText(LabelFont(), 10.5f * s, layout.min + ImVec2(33.f, 48.f) * s,
                  IM_COL32(177, 171, 182, 255), "ASTRAL V39");
    draw->AddLine(ImVec2(layout.min.x + 293.f * s, layout.min.y + 61.f * s),
                  ImVec2(layout.contentRight, layout.min.y + 61.f * s), IM_COL32(141, 135, 148, 115), s);
}

inline bool HeaderButton(ImDrawList *draw, const Layout &layout, int column, const char *label,
                         const char *icon, bool primary)
{
    const float s = layout.scale;
    const ImVec2 size(76.f * s, 32.f * s);
    const ImVec2 pos(layout.contentRight - (76.f + column * 84.f) * s, layout.min.y + 20.f * s);
    ImGui::SetCursorScreenPos(pos);
    ImGui::PushID(label);
    const bool clicked = ImGui::InvisibleButton("##header", size);
    const bool hover = ImGui::IsItemHovered();
    ImGui::PopID();
    const ImU32 fill = primary ? Theme::GetAccentU32(hover ? .22f : .12f) :
        hover ? IM_COL32(34, 31, 36, 255) : IM_COL32(22, 21, 24, 255);
    const ImU32 border = primary || hover ? Theme::GetAccentU32(.65f) : IM_COL32(61, 57, 65, 255);
    draw->AddRectFilled(pos, pos + size, fill, 5.f * s);
    draw->AddRect(pos, pos + size, border, 5.f * s, 0, s);
    DrawIcon(draw, Page{label, icon}, pos + ImVec2(15.f, 16.f) * s, .73f * s, IM_COL32_WHITE);
    const float fontSize = 11.5f * s;
    const float height = LabelFont()->CalcTextSizeA(fontSize, FLT_MAX, 0.f, label).y;
    draw->AddText(LabelFont(), fontSize, pos + ImVec2(29.f * s, (size.y - height) * .5f),
                  IM_COL32(231, 227, 232, 255), label);
    return clicked;
}

inline ImVec2 RailPoint(const Layout &layout, float radius, float angle)
{
    const ImVec2 extent = layout.railMax - layout.railMin;
    return layout.railMin + ImVec2((452.f - radius * ImCos(angle)) * extent.x / 360.f,
                                  (337.f + radius * ImSin(angle)) * extent.y / 670.f);
}

inline void DrawArc(ImDrawList *draw, const Layout &layout, float radius, float from, float to, ImU32 ink, float thickness)
{
    constexpr int kSegments = 64;
    ImVec2 points[kSegments + 1];
    for (int i = 0; i <= kSegments; ++i)
        points[i] = RailPoint(layout, radius, ImLerp(from, to, static_cast<float>(i) / kSegments));
    draw->AddPolyline(points, IM_ARRAYSIZE(points), ink, 0, thickness);
}

inline void DrawSector(ImDrawList *draw, const Layout &layout, float angle, bool active, bool hovered)
{
    constexpr int kSegments = 12;
    constexpr float kHalf = .168f;
    ImVec2 outline[2 * (kSegments + 1)];
    for (int i = 0; i <= kSegments; ++i) {
        const float a = angle - kHalf + 2.f * kHalf * i / kSegments;
        outline[i] = RailPoint(layout, 323.f, a);
        outline[IM_ARRAYSIZE(outline) - 1 - i] = RailPoint(layout, 219.f, a);
    }
    const ImU32 fill = active ? Theme::GetAccentU32(.22f) :
        hovered ? IM_COL32(38, 33, 41, 242) : IM_COL32(25, 24, 28, 225);
    const ImDrawListFlags flags = draw->Flags;
    draw->Flags &= ~ImDrawListFlags_AntiAliasedFill;
    for (int i = 0; i < kSegments; ++i) {
        const int opposite = IM_ARRAYSIZE(outline) - 1 - i;
        draw->AddQuadFilled(outline[i], outline[i + 1], outline[opposite - 1], outline[opposite], fill);
    }
    draw->Flags = flags;
    draw->AddPolyline(outline, IM_ARRAYSIZE(outline), active ? Theme::GetAccentU32() : IM_COL32(87, 81, 91, 185),
                      ImDrawFlags_Closed, (active ? 1.55f : .8f) * layout.scale);
}

inline void DrawNavigation(ImDrawList *draw, const Layout &layout, int &page, Navigation &nav)
{
    constexpr int kStops[]{1, 2, 3, 4, 0, 12};
    constexpr Page skins{"Skins", "", Symbol::Layers};
    const float s = layout.scale;
    draw->PushClipRect(layout.railMin, layout.railMax, true);
    DrawArc(draw, layout, 346.f, -1.55f, 1.55f, IM_COL32(152, 146, 159, 59), .8f * s);
    DrawArc(draw, layout, 331.f, -1.62f, 1.62f, IM_COL32(224, 218, 225, 168), 1.25f * s);
    for (int i = -20; i <= 20; ++i) {
        const float a = i * .057f;
        const float end = i % 5 == 0 ? 345.f : 340.f;
        draw->AddLine(RailPoint(layout, 334.f, a), RailPoint(layout, end, a),
                      IM_COL32(220, 214, 226, i % 5 == 0 ? 143 : 64), .75f * s);
    }
    for (float a : {-1.06f, 1.07f}) {
        const ImVec2 dot = RailPoint(layout, 331.f, a);
        draw->AddCircleFilled(dot, 6.f * s, IM_COL32(247, 236, 242, 38), 16);
        draw->AddCircleFilled(dot, 2.7f * s, IM_COL32(247, 236, 242, 247), 12);
    }

    for (int i = 0; i < IM_ARRAYSIZE(kStops); ++i) {
        const int id = kStops[i];
        const bool group = id == 0;
        const Page &item = group ? skins : pages[id - 1];
        const float angle = (i - 2.5f) * .356f;
        const ImVec2 center = RailPoint(layout, 270.f, angle);
        const ImVec2 size(91.f * s, 57.f * s);
        ImGui::SetCursorScreenPos(center - size * .5f);
        ImGui::PushID(id);
        const bool clicked = ImGui::InvisibleButton("##orbit_page", size);
        const bool hovered = ImGui::IsItemHovered();
        ImGui::PopID();
        if (clicked) {
            if (group) {
                nav.skinsExpanded = !IsSkinPage(page) || !nav.skinsExpanded;
                if (nav.skinsExpanded)
                    page = nav.lastSkin;
            } else {
                page = id;
            }
        }
        const bool active = group ? IsSkinPage(page) : page == id;
        DrawSector(draw, layout, angle, active, hovered);
        const ImU32 ink = active || hovered ? IM_COL32_WHITE : IM_COL32(209, 203, 214, 240);
        DrawIcon(draw, item, center - ImVec2(0, 8.f * s), 1.11f * s, ink);
        const float fontSize = 11.5f * s;
        const float width = LabelFont()->CalcTextSizeA(fontSize, FLT_MAX, 0.f, item.label).x;
        draw->AddText(LabelFont(), fontSize, center + ImVec2(-width * .5f, 8.f * s), ink, item.label);
        if (group) {
            const bool expanded = active && nav.skinsExpanded;
            const ImVec2 end = center + ImVec2(width * .5f + 9.f * s, 15.f * s);
            const float direction = expanded ? -1.f : 1.f;
            draw->AddLine(end - ImVec2(3.f * s, direction * 1.5f * s),
                          end + ImVec2(0.f, direction * 1.5f * s), ink, s);
            draw->AddLine(end + ImVec2(0.f, direction * 1.5f * s),
                          end + ImVec2(3.f * s, -direction * 1.5f * s), ink, s);
        }
    }
    draw->PopClipRect();
}

inline void DrawSkinPages(ImDrawList *draw, const Layout &layout, int &page, Navigation &nav)
{
    const float s = layout.scale;
    constexpr int count = kLastSkin - kFirstSkin + 1;
    const float gap = 7.f * s;
    const float width = (layout.contentRight - layout.contentLeft - (count - 1) * gap) / count;
    const bool showIcons = width >= 95.f * s;
    const ImVec2 size(width, 34.f * s);
    for (int id = kFirstSkin; id <= kLastSkin; ++id) {
        const Page &item = pages[id - 1];
        const ImVec2 pos(layout.contentLeft + (id - kFirstSkin) * (width + gap),
                         layout.min.y + 171.f * s);
        ImGui::SetCursorScreenPos(pos);
        ImGui::PushID(id);
        if (ImGui::InvisibleButton("##skin_page", size)) {
            page = id;
            nav.lastSkin = id;
        }
        const bool hovered = ImGui::IsItemHovered();
        ImGui::PopID();
        const bool active = id == page;
        draw->AddRectFilled(pos, pos + size, active ? Theme::GetAccentU32(.16f) :
            hovered ? IM_COL32(36, 32, 38, 255) : IM_COL32(23, 22, 25, 255), 5.f * s);
        draw->AddRect(pos, pos + size, active || hovered ? Theme::GetAccentU32(.7f) :
            IM_COL32(58, 54, 62, 255), 5.f * s, 0, s);
        const ImU32 ink = active ? IM_COL32_WHITE : IM_COL32(214, 209, 217, 255);
        const float textSize = 12.5f * s;
        const ImVec2 text = LabelFont()->CalcTextSizeA(textSize, FLT_MAX, 0.f, item.label);
        const float groupLeft = pos.x + (width - text.x - (showIcons ? 21.f * s : 0.f)) * .5f;
        if (showIcons)
            DrawIcon(draw, item, ImVec2(groupLeft + 7.f * s, pos.y + size.y * .5f), .74f * s, ink);
        draw->AddText(LabelFont(), textSize, ImVec2(groupLeft + (showIcons ? 21.f * s : 0.f),
                      pos.y + (size.y - text.y) * .5f), ink, item.label);
    }
}

inline void DrawHeading(ImDrawList *draw, const Layout &layout, int page)
{
    const float s = layout.scale;
    const float y = layout.min.y + 90.f * s;
    const ImVec2 pos(layout.contentLeft + 3.f * s, y);

    const int begin = draw->VtxBuffer.Size;
    draw->AddText(DisplayFont(), 46.f * s, pos, IM_COL32(244, 239, 242, 255), pages[page - 1].label);
    for (int i = begin; i < draw->VtxBuffer.Size; ++i)
        draw->VtxBuffer[i].pos.x += (y + 30.f * s - draw->VtxBuffer[i].pos.y) * .17f;

    draw->AddLine(ImVec2(layout.contentLeft, layout.min.y + 148.f * s),
                  ImVec2(layout.contentLeft + 38.f * s, layout.min.y + 148.f * s), Theme::GetAccentU32(), 1.45f * s);
    draw->AddLine(ImVec2(layout.contentLeft + 38.f * s, layout.min.y + 148.f * s),
                  ImVec2(layout.contentRight, layout.min.y + 148.f * s), IM_COL32(65, 61, 69, 255), s);
    for (int i = 0; i < 4; ++i) {
        const float x = layout.contentRight - (50.f - 11.f * i) * s;
        draw->AddLine(ImVec2(x, y + 33.f * s), ImVec2(x + 18.f * s, y + 13.f * s),
                      IM_COL32(112, 105, 118, 115), .9f * s);
    }
}

inline void DrawFooter(ImDrawList *draw, const Layout &layout, const char *expiry)
{
    const float s = layout.scale, y = layout.footerY;
    const float left = layout.min.x + 28.f * s, right = layout.contentRight;
    const float mid = (left + right) * .5f;
    const ImVec2 rule[]{ImVec2(left, y), ImVec2(mid - 103.f * s, y),
        ImVec2(mid - 88.f * s, y + 6.f * s), ImVec2(mid + 88.f * s, y + 6.f * s),
        ImVec2(mid + 103.f * s, y), ImVec2(right, y)};
    draw->AddPolyline(rule, IM_ARRAYSIZE(rule), IM_COL32(150, 142, 154, 150), 0, s);
    const ImVec2 spark(mid, y + 6.f * s);
    draw->AddLine(spark - ImVec2(9.f * s, 0.f), spark + ImVec2(9.f * s, 0.f), IM_COL32_WHITE, s);
    draw->AddLine(spark - ImVec2(0.f, 6.f * s), spark + ImVec2(0.f, 6.f * s), IM_COL32_WHITE, s);

    const float textSize = 11.f * s;
    draw->AddRectFilled(ImVec2(left, y + 17.f * s), ImVec2(left + 6.f * s, y + 23.f * s), Theme::GetAccentU32());
    draw->AddText(LabelFont(), textSize, ImVec2(left + 15.f * s, y + 13.f * s),
                  IM_COL32(200, 194, 204, 245), "Expiry");
    draw->PushClipRect(ImVec2(left, y + 11.f * s), ImVec2(mid - 24.f * s, layout.max.y), true);
    draw->AddText(LabelFont(), textSize, ImVec2(left + 55.f * s, y + 13.f * s),
                  IM_COL32(232, 226, 235, 255), expiry);
    draw->PopClipRect();

    char stamp[16]{};
    const std::time_t now = std::time(nullptr);
    std::tm localTime{};
    if (localtime_r(&now, &localTime))
        std::strftime(stamp, sizeof(stamp), "%H:%M", &localTime);
    char stats[48]{};
    std::snprintf(stats, sizeof(stats), "%.0f FPS    /    %s", ImGui::GetIO().Framerate, stamp);
    const float textWidth = LabelFont()->CalcTextSizeA(textSize, FLT_MAX, 0.f, stats).x;
    draw->AddText(LabelFont(), textSize, ImVec2(right - textWidth, y + 13.f * s),
                  IM_COL32(220, 214, 224, 255), stats);
}

} // namespace orbit_menu
