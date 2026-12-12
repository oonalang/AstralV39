#pragma once

#include "ultima_menu.h"

namespace ultima_home {

struct Layout {
    ImVec2 bannerSize;
    ImVec2 controlsPos;
    ImVec2 controlsSize;
    ImVec2 devicePos;
    ImVec2 deviceSize;
};

inline Layout MakeLayout(ImVec2 minimum, ImVec2 available, float scale)
{
    const float gap = 14.f * scale;
    const float bannerHeight = ImMin(184.f * scale, available.y * .42f);
    const float panelHeight = ImMax(1.f, available.y - bannerHeight - gap);
    const float controlsWidth = (available.x - gap) * .43f;
    Layout layout{};
    layout.bannerSize = ImVec2(available.x, bannerHeight);
    layout.controlsPos = minimum + ImVec2(0, bannerHeight + gap);
    layout.controlsSize = ImVec2(controlsWidth, panelHeight);
    layout.devicePos = layout.controlsPos + ImVec2(controlsWidth + gap, 0);
    layout.deviceSize = ImVec2(available.x - controlsWidth - gap, panelHeight);
    return layout;
}

inline void DrawBanner(ImVec2 size, float scale, const char *license, const char *expiry)
{
    ImDrawList *draw = ImGui::GetWindowDrawList();
    const ImVec2 pos = ImGui::GetCursorScreenPos();
    const ImVec2 maximum = pos + size;
    const float radius = 9.f * scale;
    draw->AddRectFilled(pos, maximum, IM_COL32(23, 19, 24, 255), radius);
    draw->AddRect(pos, maximum, IM_COL32(78, 62, 73, 255), radius);
    draw->AddRectFilled(pos + ImVec2(1, 1) * scale, pos + ImVec2(5.f * scale, size.y - scale),
                        Theme::GetAccentU32(.86f), radius * .4f, ImDrawFlags_RoundCornersLeft);

    const float inset = 24.f * scale;
    const ImVec2 markMin(pos.x + inset, pos.y + (size.y - 86.f * scale) * .5f);
    const ImVec2 markSize(86.f * scale, 86.f * scale);
    const ImVec2 markCenter = markMin + markSize * .5f;
    draw->AddRectFilled(markMin, markMin + markSize, Theme::GetAccentU32(.12f), radius);
    draw->AddRect(markMin, markMin + markSize, Theme::GetAccentU32(.55f), radius);
    ultima_icons::DrawMark(draw, markCenter, 2.35f * scale, IM_COL32(243, 238, 242, 255), Theme::GetAccentU32());

    const float split = pos.x + size.x * .61f;
    const float left = markMin.x + markSize.x + 24.f * scale;
    const float centerY = pos.y + size.y * .5f;
    ImFont *body = ultima_menu::LabelFont();
    ImFont *title = ultima_menu::DisplayFont();
    draw->PushClipRect(ImVec2(left, pos.y), ImVec2(split - inset, maximum.y), true);
    draw->AddText(body, 12.f * scale, ImVec2(left, centerY - 39.f * scale), Theme::GetAccentU32(), ultima_brand::kBuild);
    draw->AddText(title, 43.f * scale, ImVec2(left, centerY - 18.f * scale), IM_COL32(245, 239, 242, 255), ultima_brand::kEdition);
    draw->AddText(body, 13.f * scale, ImVec2(left, centerY + 30.f * scale), IM_COL32(197, 184, 197, 255), "Session overview");
    draw->PopClipRect();

    draw->AddLine(ImVec2(split, pos.y + inset), ImVec2(split, maximum.y - inset), IM_COL32(81, 67, 80, 255), scale);
    const float sessionX = split + inset;
    const ImU32 secondary = IM_COL32(185, 172, 185, 255);
    const float innerWidth = maximum.x - sessionX - inset;
    draw->PushClipRect(ImVec2(sessionX, pos.y + inset), maximum - ImVec2(inset, inset), true);
    ultima_icons::Draw(draw, ultima_icons::Icon::Lock, ImVec2(sessionX + 7.f * scale, centerY - 32.f * scale),
                       .82f * scale, Theme::GetAccentU32());
    draw->AddText(body, 12.f * scale, ImVec2(sessionX + 22.f * scale, centerY - 39.f * scale), secondary, "LICENSE");
    draw->AddText(body, 23.f * scale, ImVec2(sessionX, centerY - 15.f * scale), IM_COL32(243, 237, 243, 255), license);
    draw->AddText(body, 12.f * scale, ImVec2(sessionX, centerY + 19.f * scale), secondary, "EXPIRES");
    draw->AddText(body, 13.f * scale, ImVec2(sessionX, centerY + 36.f * scale), IM_COL32(223, 213, 225, 255),
                  expiry, nullptr, innerWidth);
    draw->PopClipRect();
    ImGui::Dummy(size);
}

struct DeviceMetric {
    ultima_icons::Icon icon;
    const char *label;
    const char *value;
};

inline void DrawDeviceMetrics(const DeviceMetric (&metrics)[6], float scale)
{
    const float gap = 9.f * scale;
    const float width = (ImGui::GetContentRegionAvail().x - gap) * .5f;
    const float height = 66.f * scale;
    const float nameSize = 10.5f * scale;
    const float valueSize = 14.f * scale;
    ImFont *font = ultima_menu::LabelFont();
    ImDrawList *draw = ImGui::GetWindowDrawList();

    for (int i = 0; i < IM_ARRAYSIZE(metrics); ++i) {
        if (i % 2 != 0)
            ImGui::SameLine(0, gap);
        const DeviceMetric &metric = metrics[i];
        const ImVec2 from = ImGui::GetCursorScreenPos();
        const ImVec2 to = from + ImVec2(width, height);
        draw->AddRectFilled(from, to, IM_COL32(25, 22, 27, 255), 6.f * scale);
        draw->AddRect(from, to, IM_COL32(61, 51, 62, 255), 6.f * scale);
        ultima_icons::Draw(draw, metric.icon, from + ImVec2(17.f, 16.f) * scale, .74f * scale, Theme::GetAccentU32());
        draw->AddText(font, nameSize, from + ImVec2(34.f, 10.f) * scale, IM_COL32(190, 178, 190, 255), metric.label);
        draw->PushClipRect(from + ImVec2(10.f, 26.f) * scale, to - ImVec2(10.f, 4.f) * scale, true);
        draw->AddText(font, valueSize, from + ImVec2(11.f, 29.f) * scale, IM_COL32(233, 226, 233, 255),
                      metric.value, nullptr, width - 22.f * scale);
        draw->PopClipRect();
        ImGui::Dummy(ImVec2(width, height));
    }
}

} // namespace ultima_home
