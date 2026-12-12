#pragma once

#ifndef IMGUI_DEFINE_MATH_OPERATORS
#define IMGUI_DEFINE_MATH_OPERATORS
#endif

#include "imgui_internal.h"
#include "Assets/Fonts/Icon.h"

#include <cstring>
#include <initializer_list>

namespace ultima_icons {

enum class Icon {
    None, Home, Eye, Focus, Chip, Layers, Diamond, Person, Watch, Box, Plane,
    Swatches, Board, More, Save, Folder, Close, Display, Palette, Refresh,
    Lock, Phone, Sliders, Search, Chevron, Clock, Expand
};

inline void Draw(ImDrawList *draw, Icon icon, ImVec2 center, float scale, ImU32 ink)
{
    auto point = [&](float x, float y) { return center + ImVec2(x, y) * scale; };
    const float stroke = 1.55f * scale;
    auto trace = [&](std::initializer_list<ImVec2> points, bool closed = false) {
        for (ImVec2 p : points)
            draw->PathLineTo(point(p.x, p.y));
        draw->PathStroke(ink, closed ? ImDrawFlags_Closed : 0, stroke);
    };
    auto box = [&](float left, float top, float right, float bottom, float round = 2.f) {
        draw->AddRect(point(left, top), point(right, bottom), ink, round * scale, 0, stroke);
    };
    auto circle = [&](float x, float y, float radius) {
        draw->AddCircle(point(x, y), radius * scale, ink, 20, stroke);
    };
    switch (icon) {
    case Icon::None:
        break;
    case Icon::Home:
        trace({{-9,0},{0,-8},{9,0}});
        trace({{-7,-1},{-7,8},{-2,8},{-2,2},{2,2},{2,8},{7,8},{7,-1}});
        break;
    case Icon::Eye:
        draw->AddBezierQuadratic(point(-9,0), point(0,-12), point(9,0), ink, stroke, 14);
        draw->AddBezierQuadratic(point(-9,0), point(0,12), point(9,0), ink, stroke, 14);
        circle(0,0,2.7f);
        break;
    case Icon::Focus:
        circle(0,0,6.f);
        trace({{-10,0},{-4,0}}); trace({{4,0},{10,0}});
        trace({{0,-10},{0,-4}}); trace({{0,4},{0,10}});
        break;
    case Icon::Chip:
        box(-6,-6,6,6);
        for (int a : {-3,3}) {
            trace({{-9,float(a)},{-6,float(a)}});
            trace({{6,float(a)},{9,float(a)}});
            trace({{float(a),-9},{float(a),-6}});
            trace({{float(a),6},{float(a),9}});
        }
        box(-2,-2,2,2,.6f);
        break;
    case Icon::Layers:
        trace({{-8,-4},{0,-8},{8,-4},{0,0}}, true);
        trace({{-8,0},{0,4},{8,0}});
        trace({{-8,4},{0,8},{8,4}});
        break;
    case Icon::Diamond:
        trace({{0,-8},{8,0},{0,8},{-8,0}}, true);
        trace({{-3,0},{3,0}});
        break;
    case Icon::Person:
        circle(0,-4.5f,3.5f);
        draw->AddBezierQuadratic(point(-7,8), point(-6,-1), point(0,0), ink, stroke, 10);
        draw->AddBezierQuadratic(point(0,0), point(6,-1), point(7,8), ink, stroke, 10);
        trace({{-7,8},{7,8}});
        break;
    case Icon::Watch:
        box(-5,-5,5,5,2.5f);
        trace({{-3,-9},{-3,-5}}); trace({{3,-9},{3,-5}});
        trace({{-3,5},{-3,9}}); trace({{3,5},{3,9}});
        trace({{0,-2.5f},{0,0},{2.1f,1.5f}});
        break;
    case Icon::Box:
        trace({{-8,-4},{0,-8},{8,-4},{8,5},{0,9},{-8,5}}, true);
        trace({{-8,-4},{0,0},{8,-4}});
        trace({{0,0},{0,9}});
        break;
    case Icon::Plane:
        trace({{0,-9},{2,-6},{2,-2},{8,2},{8,4},{2,2},{2,6},{5,8},
               {0,7},{-5,8},{-2,6},{-2,2},{-8,4},{-8,2},{-2,-2},{-2,-6}}, true);
        break;
    case Icon::Swatches:
        box(-8,-8,-2,-2,1.f);
        box(2,-8,8,-2,1.f);
        box(-8,2,-2,8,1.f);
        box(2,2,8,8,1.f);
        trace({{-7,7},{-3,3}});
        break;
    case Icon::Board:
        trace({{-7,3},{1,-8},{5,-9},{8,-6},{7,-2},{-1,9},{-5,10},{-8,7}}, true);
        trace({{-4,-1},{2,3}});
        break;
    case Icon::More:
        for (int x : {-6,0,6})
            draw->AddCircleFilled(point(float(x),0), 1.45f * scale, ink, 8);
        break;
    case Icon::Save:
        trace({{-7,-8},{4,-8},{8,-4},{8,8},{-7,8}}, true);
        trace({{-3,-8},{-3,-3},{4,-3},{4,-8}});
        trace({{-3,8},{-3,2},{4,2},{4,8}});
        break;
    case Icon::Folder:
        trace({{-9,5},{-9,-6},{-3,-6},{-1,-3},{8,-3},{8,1}});
        trace({{-9,6},{-6,-1},{9,-1},{7,6}}, true);
        break;
    case Icon::Close:
        trace({{-6,-6},{6,6}});
        trace({{-6,6},{6,-6}});
        break;
    case Icon::Display:
        box(-9,-6,9,5);
        trace({{0,5},{0,8}});
        trace({{-4,8},{4,8}});
        break;
    case Icon::Palette:
        circle(0,0,8.f);
        draw->AddCircleFilled(point(-3,-2), 1.3f * scale, ink, 8);
        draw->AddCircleFilled(point(0,-3.7f), 1.3f * scale, ink, 8);
        draw->AddCircleFilled(point(3,-2), 1.3f * scale, ink, 8);
        trace({{-1,5},{3,2}});
        break;
    case Icon::Refresh:
        draw->PathArcTo(center, 7.5f * scale, .25f, 5.3f, 22);
        draw->PathStroke(ink, 0, stroke);
        trace({{4,-9},{4,-5},{8,-5}});
        break;
    case Icon::Lock:
        box(-6,-1,6,8);
        draw->AddBezierQuadratic(point(-4,-1), point(-4,-8), point(0,-8), ink, stroke, 7);
        draw->AddBezierQuadratic(point(0,-8), point(4,-8), point(4,-1), ink, stroke, 7);
        trace({{0,2},{0,5}});
        break;
    case Icon::Phone:
        box(-5.5f,-9,5.5f,9,2.f);
        trace({{-1.5f,5.7f},{1.5f,5.7f}});
        break;
    case Icon::Sliders:
        trace({{-8,-5},{-4,-5}}); circle(-1.8f,-5,2.2f); trace({{.4f,-5},{8,-5}});
        trace({{-8,1},{1,1}}); circle(3.2f,1,2.2f); trace({{5.4f,1},{8,1}});
        trace({{-8,7},{-5,7}}); circle(-2.8f,7,2.2f); trace({{-.6f,7},{8,7}});
        break;
    case Icon::Search:
        circle(-1.5f,-1.5f,5.5f);
        trace({{2.4f,2.4f},{8,8}});
        break;
    case Icon::Chevron:
        trace({{-5,-2.5f},{0,2.5f},{5,-2.5f}});
        break;
    case Icon::Clock:
        circle(0,0,7.5f);
        trace({{0,-4.5f},{0,0},{3.5f,2}});
        break;
    case Icon::Expand:
        trace({{-3,-8},{-8,-8},{-8,-3}});
        trace({{3,-8},{8,-8},{8,-3}});
        trace({{8,3},{8,8},{3,8}});
        trace({{-3,8},{-8,8},{-8,3}});
        break;
    }
}

inline void DrawMark(ImDrawList *draw, ImVec2 center, float scale, ImU32 foreground, ImU32 accent)
{
    const ImVec2 outline[]{
        center + ImVec2(-8,-9) * scale, center + ImVec2(-8,1) * scale,
        center + ImVec2(0,8.5f) * scale, center + ImVec2(8,1) * scale,
        center + ImVec2(8,-9) * scale};
    draw->AddPolyline(outline, IM_ARRAYSIZE(outline), foreground, 0, 2.65f * scale);
    const ImVec2 jewel[]{
        center + ImVec2(0,-5) * scale, center + ImVec2(3, -2) * scale,
        center + ImVec2(0,1) * scale, center + ImVec2(-3,-2) * scale};
    draw->AddConvexPolyFilled(jewel, IM_ARRAYSIZE(jewel), accent);
}

inline Icon FromFontGlyph(const char *glyph)
{
    if (!glyph) return Icon::None;
    struct Entry { const char *glyph; Icon icon; };
    static constexpr Entry entries[]{
        {ICON_FA_HOME, Icon::Home}, {ICON_FA_EYE, Icon::Eye}, {ICON_FA_CROSSHAIRS, Icon::Focus},
        {ICON_FA_BULLSEYE, Icon::Focus}, {ICON_FA_MICROCHIP, Icon::Chip}, {ICON_FA_TH_LIST, Icon::Layers},
        {ICON_FA_LIST, Icon::Layers}, {ICON_FA_USER, Icon::Person}, {ICON_FA_CUBE, Icon::Box},
        {ICON_FA_PLANE, Icon::Plane}, {ICON_FA_SAVE, Icon::Save}, {ICON_FA_FOLDER_OPEN, Icon::Folder},
        {ICON_FA_TIMES, Icon::Close}, {ICON_FA_DESKTOP, Icon::Display}, {ICON_FA_SYNC, Icon::Refresh},
        {ICON_FA_LOCK, Icon::Lock}, {ICON_FA_MOBILE, Icon::Phone}, {ICON_FA_SLIDERS_H, Icon::Sliders},
        {ICON_FA_SEARCH, Icon::Search}, {ICON_FA_CHEVRON_DOWN, Icon::Chevron},
        {ICON_FA_CLOCK, Icon::Clock}, {ICON_FA_EXPAND, Icon::Expand}, {ICON_FA_SQUARE, Icon::Box},
        {ICON_FA_ELLIPSIS_H, Icon::More}
    };
    for (const auto &entry : entries)
        if (std::strcmp(entry.glyph, glyph) == 0)
            return entry.icon;
    return Icon::None;
}

inline void DrawFromFontGlyph(ImDrawList *draw, const char *glyph, ImVec2 center,
                              float size, ImU32 ink, ImFont *fallback)
{
    if (!glyph || !glyph[0]) return;
    const Icon icon = FromFontGlyph(glyph);
    if (icon == Icon::None) {
        const ImVec2 extent = fallback->CalcTextSizeA(size, FLT_MAX, 0.f, glyph);
        draw->AddText(fallback, size, center - extent * .5f, ink, glyph);
        return;
    }
    Draw(draw, icon, center, size / 18.f, ink);
}

} // namespace ultima_icons
