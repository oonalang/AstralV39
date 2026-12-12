#pragma once
#include "../../ImGui/imgui.h"
#include "Keyboard.h"
#include <string>
#include <algorithm>
#include <cmath>
#include <vector>
#include <cstring>
#include "../../ImGui/imgui_settings.h"

extern float menu[4];
extern char searchQuery[256];
extern bool showKeyboard;
extern ImFont* F50;
extern ImFont* JAAT;
namespace font {
    extern ImFont* inter_semibold;
}

static std::string activeInputID = "";

enum class SkinTier {
    None,
    Mythic,
    Legendary,
    Epic
};

static SkinTier GetSkinTier(const std::string& rawName) {
    if (rawName.find("[M]") != std::string::npos) return SkinTier::Mythic;
    if (rawName.find("[L]") != std::string::npos) return SkinTier::Legendary;
    if (rawName.find("[E]") != std::string::npos) return SkinTier::Epic;
    return SkinTier::None;
}

static std::string StripTag(const std::string& rawName) {
    std::string out = rawName;
    const char* tags[] = {"[M]", "[L]", "[E]", "[C]"};
    for (const char* tag : tags) {
        const std::string t(tag);
        const size_t pos = out.find(t);
        if (pos != std::string::npos) {
            out.erase(pos, t.length());
            while (!out.empty() && out.front() == ' ')
                out.erase(out.begin());
            while (!out.empty() && out.back() == ' ')
                out.pop_back();
            break;
        }
    }
    return out;
}

namespace runtime_preview_menu {

inline bool SearchField(const char *id, char *buf, size_t bufSize, const ImVec2 &size, const char *hint) {
    if (buf == nullptr || bufSize < 2) return false;
    const ImVec2 p = ImGui::GetCursorScreenPos();
    ImGui::PushID(id);
    const ImGuiID activeId = ImGui::GetID("##Active");
    static ImGuiID activeField = 0;
    ImGui::InvisibleButton("##Search", size);
    const bool hovered = ImGui::IsItemHovered();
    const bool clicked = ImGui::IsItemClicked();
    if (clicked) activeField = activeId;
    if (ImGui::IsMouseClicked(0) && !hovered && activeField == activeId) activeField = 0;
    const bool active = activeField == activeId;
    bool changed = false;
    if (active) {
        ImGuiIO &io = ImGui::GetIO();
        for (int n = 0; n < io.InputQueueCharacters.Size; ++n) {
            const ImWchar c = io.InputQueueCharacters[n];
            if (c >= 32 && c < 127) {
                const size_t len = std::strlen(buf);
                if (len + 1 < bufSize) {
                    buf[len] = (char)c;
                    buf[len + 1] = '\0';
                    changed = true;
                }
            }
        }
        if (ImGui::IsKeyPressed(ImGuiKey_Backspace, true)) {
            const size_t len = std::strlen(buf);
            if (len > 0) {
                buf[len - 1] = '\0';
                changed = true;
            }
        }
    }
    ImDrawList *draw = ImGui::GetWindowDrawList();
    const ImVec2 max = p + size;
    draw->AddRectFilled(p, max, active ? IM_COL32(3, 3, 5, 238) : hovered ? IM_COL32(6, 7, 10, 232) : IM_COL32(8, 9, 12, 224), 5.0f);
    draw->AddRect(p, max, active ? Theme::GetAccentTintU32(0.86f, 0.78f) : IM_COL32(255, 255, 255, hovered ? 58 : 46), 5.0f, 0, active ? 2.2f : 1.8f);
    ImFont *iconFont = F107 ? F107 : ImGui::GetFont();
    ImFont *textFont = font::inter_semibold ? font::inter_semibold : ImGui::GetFont();
    draw->AddText(iconFont, F107 ? 13.0f : 11.0f, ImVec2(p.x + 12.0f, p.y + (size.y - 13.0f) * 0.5f), IM_COL32(132, 142, 164, 220), ICON_FA_SEARCH);
    draw->AddText(textFont, textFont->FontSize * 0.78f, ImVec2(p.x + 34.0f, p.y + (size.y - textFont->FontSize * 0.78f) * 0.5f), buf[0] ? IM_COL32(230, 236, 244, 240) : IM_COL32(145, 156, 176, 185), buf[0] ? buf : (hint ? hint : ""));
    ImGui::PopID();
    return changed;
}

inline bool SkinFilter(const char *id, int *current, const char *const items[], int count, const ImVec2 &size) {
    if (current == nullptr || items == nullptr || count <= 0) return false;
    *current = ImClamp(*current, 0, count - 1);
    const ImVec2 p = ImGui::GetCursorScreenPos();
    ImGui::PushID(id);
    ImGui::InvisibleButton("##Combo", size);
    const bool hovered = ImGui::IsItemHovered();
    const bool active = ImGui::IsItemActive();
    if (ImGui::IsItemClicked()) ImGui::OpenPopup("##Popup");

    ImDrawList *draw = ImGui::GetWindowDrawList();
    draw->AddRectFilled(p, p + size, active ? IM_COL32(18, 19, 28, 245) : hovered ? IM_COL32(15, 16, 24, 238) : IM_COL32(12, 13, 20, 232), 5.0f);
    draw->AddRect(p, p + size, hovered || active ? Theme::GetAccentTintU32(0.76f, 0.46f) : IM_COL32(255, 255, 255, 46), 5.0f, 0, hovered || active ? 2.1f : 1.7f);
    ImFont *iconFont = F107 ? F107 : ImGui::GetFont();
    ImFont *textFont = font::inter_semibold ? font::inter_semibold : ImGui::GetFont();
    const float textSize = textFont->FontSize * 0.76f;
    draw->AddText(textFont, textSize, ImVec2(p.x + 16.0f, p.y + (size.y - textSize) * 0.5f), IM_COL32(230, 234, 244, 245), items[*current]);
    draw->AddText(iconFont, F107 ? 12.0f : 11.0f, ImVec2(p.x + size.x - 28.0f, p.y + (size.y - 12.0f) * 0.5f), Theme::GetAccentTintU32(1.0f, 1.0f), ICON_FA_CHEVRON_DOWN);

    bool changed = false;
    ImGui::SetNextWindowPos(ImVec2(p.x, p.y + size.y + 5.0f), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(size.x, ImMin(196.0f, 8.0f + count * 32.0f)), ImGuiCond_Always);
    ImGui::PushStyleColor(ImGuiCol_PopupBg, ImVec4(0.02f, 0.02f, 0.03f, 0.98f));
    ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(menu[0], menu[1], menu[2], 0.80f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 6.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(6.0f, 6.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, 3.0f));
    if (ImGui::BeginPopup("##Popup", ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoMove)) {
        ImDrawList *popupDraw = ImGui::GetWindowDrawList();
        for (int i = 0; i < count; ++i) {
            ImGui::PushID(i);
            const ImVec2 itemPos = ImGui::GetCursorScreenPos();
            const ImVec2 itemSize(ImGui::GetContentRegionAvail().x, 28.0f);
            ImGui::InvisibleButton("##Item", itemSize);
            const bool itemHovered = ImGui::IsItemHovered();
            const bool selected = i == *current;
            if (ImGui::IsItemClicked()) {
                *current = i;
                changed = true;
                ImGui::CloseCurrentPopup();
            }
            if (selected || itemHovered) popupDraw->AddRectFilled(itemPos, itemPos + itemSize, selected ? Theme::GetAccentTintU32(0.55f, 0.28f) : IM_COL32(255, 255, 255, 14), 5.0f);
            popupDraw->AddText(textFont, textFont->FontSize * 0.74f, ImVec2(itemPos.x + 10.0f, itemPos.y + 7.0f), selected ? Theme::GetAccentTintU32(1.0f, 1.0f) : IM_COL32(226, 229, 238, 245), items[i]);
            ImGui::PopID();
        }
        ImGui::EndPopup();
    }
    ImGui::PopStyleVar(3);
    ImGui::PopStyleColor(2);
    ImGui::PopID();
    return changed;
}

inline const char *SkinLabel(SkinTier tier) {
    if (tier == SkinTier::Mythic) return "MYTHIC";
    if (tier == SkinTier::Legendary) return "LEGENDARY";
    if (tier == SkinTier::Epic) return "EPIC";
    return "COMMON";
}

inline ImU32 SkinBg(SkinTier tier) {
    if (tier == SkinTier::Mythic) return IM_COL32(132, 16, 32, 224);
    if (tier == SkinTier::Legendary) return IM_COL32(142, 92, 18, 224);
    if (tier == SkinTier::Epic) return IM_COL32(92, 54, 154, 224);
    return IM_COL32(25, 110, 70, 216);
}

inline ImU32 SkinText(SkinTier tier) {
    if (tier == SkinTier::Mythic) return IM_COL32(255, 188, 198, 255);
    if (tier == SkinTier::Legendary) return IM_COL32(255, 224, 156, 255);
    if (tier == SkinTier::Epic) return IM_COL32(244, 228, 255, 255);
    return IM_COL32(170, 255, 206, 255);
}

inline bool SkinMatches(const std::string &name, int rarityFilter) {
    const SkinTier tier = GetSkinTier(name);
    if (rarityFilter == 0) return true;
    if (rarityFilter == 1) return tier == SkinTier::Mythic;
    if (rarityFilter == 2) return tier == SkinTier::Legendary;
    if (rarityFilter == 3) return tier == SkinTier::Epic;
    return tier == SkinTier::None;
}

inline bool PopupButton(const char *id, const ImVec2 &size, const char *label, bool primary) {
    const ImVec2 p = ImGui::GetCursorScreenPos();
    ImGui::InvisibleButton(id, size);
    const bool hovered = ImGui::IsItemHovered();
    const bool held = ImGui::IsItemActive();
    const bool clicked = ImGui::IsItemClicked();
    ImDrawList *draw = ImGui::GetWindowDrawList();

    ImU32 fill = primary ? Theme::GetAccentTintU32(0.72f, 0.98f) : IM_COL32(36, 30, 54, 236);
    ImU32 fillHover = primary ? Theme::GetAccentTintU32(0.80f, 1.0f) : IM_COL32(46, 38, 68, 242);
    ImU32 fillHeld = primary ? Theme::GetAccentTintU32(0.58f, 0.98f) : IM_COL32(28, 24, 44, 248);
    ImU32 border = primary ? Theme::GetAccentTintU32(0.94f, 0.52f) : IM_COL32(255, 255, 255, 24);
    draw->AddRectFilled(p, p + size, held ? fillHeld : hovered ? fillHover : fill, 8.0f);
    draw->AddRect(p, p + size, border, 8.0f, 0, primary ? 1.4f : 1.0f);

    ImFont *fontFace = font::inter_semibold ? font::inter_semibold : ImGui::GetFont();
    const float textSize = fontFace->FontSize * 0.92f;
    const ImVec2 ts = fontFace->CalcTextSizeA(textSize, FLT_MAX, 0.0f, label);
    draw->AddText(fontFace, textSize, ImVec2(p.x + (size.x - ts.x) * 0.5f, p.y + (size.y - ts.y) * 0.5f), IM_COL32(248, 248, 252, 255), label);
    return clicked;
}

inline void Switch(ImDrawList *draw, const ImVec2 &trackMin, const ImVec2 &trackMax, bool value, float anim) {
    if (draw == nullptr) return;
    const float trackH = trackMax.y - trackMin.y;
    const float rounding = trackH * 0.5f;
    draw->AddRectFilled(trackMin, trackMax, IM_COL32(0x2e, 0x2f, 0x32, 255), rounding);
    if (anim > 0.01f) {
        draw->AddRectFilled(trackMin, trackMax, Theme::GetAccentTintU32(0.78f, anim), rounding);
    }
    draw->AddRect(trackMin, trackMax, IM_COL32(100, 100, 110, value ? 105 : 58), rounding, 0, 1.0f);
    const float knobX = ImLerp(trackMin.x + 2.0f, trackMax.x - trackH + 2.0f, anim);
    draw->AddCircleFilled(ImVec2(knobX + (trackH - 4.0f) * 0.5f, trackMin.y + trackH * 0.5f), (trackH - 5.0f) * 0.5f, IM_COL32(246, 244, 250, 255));
}

inline std::string SkinName(const std::string &rawName) {
    std::string clean = StripTag(rawName);
    std::string out;
    out.reserve(ImMin((int)clean.size(), 56));
    bool lastWasSpace = false;
    for (unsigned char ch : clean) {
        if (out.size() >= 52) break;
        const bool allowed =
            (ch >= 'A' && ch <= 'Z') ||
            (ch >= 'a' && ch <= 'z') ||
            (ch >= '0' && ch <= '9') ||
            ch == ' ' || ch == '-' || ch == '_' || ch == ':' || ch == '.' || ch == '\'' || ch == '(' || ch == ')';
        if (allowed) {
            out.push_back((char)ch);
            lastWasSpace = ch == ' ';
        } else if (!lastWasSpace) {
            out.push_back(' ');
            lastWasSpace = true;
        }
    }
    while (!out.empty() && out.front() == ' ') out.erase(out.begin());
    while (!out.empty() && out.back() == ' ') out.pop_back();
    if (clean.size() > out.size() && out.size() >= 49) out += "...";
    return out.empty() ? "Unknown Skin" : out;
}

inline bool SkinRow(const char *id, const std::string &rawName, bool *value) {
    if (value == nullptr) return false;

    ImGui::PushID(id ? id : "##Result");
    ImGuiWindow *window = ImGui::GetCurrentWindow();
    if (window->SkipItems) {
        ImGui::PopID();
        return false;
    }

    ImGuiContext &g = *GImGui;
    const SkinTier tier = GetSkinTier(rawName);
    const std::string cleanLabel = SkinName(rawName);
    const float su = c::scale;
    const float rowH = 44.0f * su;
    const float rowW = ImMax(ImGui::GetContentRegionAvail().x, 1.0f);
    const ImVec2 rowPos = window->DC.CursorPos;
    const ImRect rowRect(rowPos, ImVec2(rowPos.x + rowW, rowPos.y + rowH));
    ImGui::ItemSize(rowRect, 0.0f);
    if (!ImGui::ItemAdd(rowRect, ImGui::GetID("##Row"))) {
        ImGui::PopID();
        return false;
    }

    const ImGuiID rowId = ImGui::GetID("##Row");
    bool hovered = false;
    bool held = false;
    const bool pressed = ImGui::ButtonBehavior(rowRect, rowId, &hovered, &held);
    if (pressed) {
        *value = !(*value);
        ImGui::MarkItemEdited(rowId);
    }

    ImGuiStorage *storage = ImGui::GetStateStorage();
    const float target = *value ? 1.0f : 0.0f;
    float anim = storage->GetFloat(rowId, target);
    const float follow = ImClamp(ImGui::GetIO().DeltaTime * 14.0f, 0.0f, 1.0f);
    anim += (target - anim) * follow;
    storage->SetFloat(rowId, anim);

    ImDrawList *dl = ImGui::GetWindowDrawList();
    const ImVec2 rowMin = rowRect.Min;
    const ImVec2 rowMax = rowRect.Max;
    const float labelStartX = rowMin.x + 6.0f * su;
    ImFont *resultFont = font::inter_semibold ? font::inter_semibold : ImGui::GetIO().FontDefault;
    const float badgeTextSizePx = 10.4f * su;
    const float resultTextSizePx = 15.2f * su;
    dl->AddRectFilled(rowMin, rowMax, hovered ? IM_COL32(18, 19, 28, 242) : IM_COL32(13, 14, 20, 234), 6.0f * su);
    dl->AddRect(rowMin, rowMax, hovered ? IM_COL32(126, 98, 170, 160) : IM_COL32(255, 255, 255, 34), 6.0f * su, 0, hovered ? 2.1f : 1.7f);

    float textX = labelStartX;
    {
        const char *badgeText = SkinLabel(tier);
        ImU32 badgeBg = SkinBg(tier);
        ImU32 badgeFg = SkinText(tier);
        const ImVec2 badgeTextSize = resultFont->CalcTextSizeA(badgeTextSizePx, FLT_MAX, 0.0f, badgeText);
        const float badgePadX = 9.0f * su;
        const float badgePadY = 3.2f * su;
        const float badgeH = badgeTextSize.y + (badgePadY * 2.0f);
        const ImVec2 badgeMin(labelStartX + 8.0f * su, rowMin.y + (rowH - badgeH) * 0.5f);
        const ImVec2 badgeMax(badgeMin.x + ImMax(54.0f * su, badgeTextSize.x + (badgePadX * 2.0f)), badgeMin.y + badgeH);
        dl->AddRectFilled(badgeMin, badgeMax, badgeBg, 4.0f * su);
        dl->AddRect(badgeMin, badgeMax, IM_COL32(255, 255, 255, 18), 4.0f * su, 0, 1.0f);
        dl->AddText(resultFont, badgeTextSizePx, ImVec2(badgeMin.x + (badgeMax.x - badgeMin.x - badgeTextSize.x) * 0.5f, badgeMin.y + badgePadY), badgeFg, badgeText);
        textX = badgeMax.x + 10.0f * su;
    }

    const float switchW = 46.0f * su;
    const float switchH = 23.0f * su;
    const ImVec2 switchMin(rowMax.x - switchW - 4.0f * su, rowMin.y + (rowH - switchH) * 0.5f);
    const ImVec2 switchMax(switchMin.x + switchW, switchMin.y + switchH);
    Switch(dl, switchMin, switchMax, *value, anim);

    const ImU32 nameColor = hovered ? IM_COL32(240, 232, 248, 255) : IM_COL32(236, 240, 246, 255);
    const ImVec2 nameSize = resultFont->CalcTextSizeA(resultTextSizePx, FLT_MAX, 0.0f, cleanLabel.c_str());
    const float nameY = rowMin.y + (rowH - nameSize.y) * 0.5f;
    dl->PushClipRect(ImVec2(textX, rowMin.y), ImVec2(switchMin.x - 12.0f * su, rowMax.y), true);
    dl->AddText(resultFont, resultTextSizePx, ImVec2(textX, nameY), nameColor, cleanLabel.c_str());
    dl->PopClipRect();

    ImGui::Dummy(ImVec2(0.0f, 6.0f * su));
    ImGui::PopID();
    return pressed;
}

inline void CharSkin(const charInfo &skin) {
    if (g_targetCharacters.empty()) return;
    if (g_selectedTargetCharIndex < 0 || g_selectedTargetCharIndex >= (int)g_targetCharacters.size()) g_selectedTargetCharIndex = 0;
    const TargetChar &target = g_targetCharacters[g_selectedTargetCharIndex];
    const bool targetIsCharly = target.name == "Charly" || target.name == "charly";
    const int selectedTraitor1P = targetIsCharly ? 710001101 : target.traitor1p;
    const int selectedTraitor3P = targetIsCharly ? 710001102 : target.traitor3p;
    const int selectedItemFieldsID = targetIsCharly ? 100301208 : target.itemID;
    const int selectedRoleFID = targetIsCharly ? 100301208 : target.roleID;
    const int selectedRolePackID = target.rolepackID;

    if (CharacterModelConfigInstance.empty() || itemResourceConfigInstance.empty() || RoleConfConfigInstance.empty()) return;

    CharacterModelFields *targetCharacter1P = nullptr;
    CharacterModelFields *targetCharacter3P = nullptr;
    for (auto charModel : CharacterModelConfigInstance) {
        if (!charModel || !Tools::IsPtrValid(charModel)) continue;
        CharacterModelFields *fields = (CharacterModelFields *)((uintptr_t)charModel + 0x10);
        if (!Tools::IsPtrValid(fields)) continue;
        if (fields->Traitor1P == selectedTraitor1P) targetCharacter1P = fields;
        if (fields->Traitor3P == selectedTraitor3P) targetCharacter3P = fields;
        if (!targetCharacter1P && fields->Traitor1P == 710001101) targetCharacter1P = fields;
        if (!targetCharacter3P && fields->Traitor1P == 710001102) targetCharacter3P = fields;
    }

    auto CharModel = [&](CharacterModelFields *fields) {
        if (!fields) return;
        fields->BRBagModel = skin.charModel[0];
        fields->BRHeadModel = skin.charModel[1];
        fields->BRLobby = skin.charModel[2];
        fields->BRModel = skin.charModel[3];
        fields->BindEffect1P = skin.charModel[4];
        fields->ChangeClipEffect1P = skin.charModel[5];
        fields->DefaultModelID = skin.charModel[6];
        fields->Guarder1P = skin.charModel[7];
        fields->Guarder3P = skin.charModel[8];
        fields->GuarderBagModel = skin.charModel[9];
        fields->GuarderHeadModel = skin.charModel[10];
        fields->GuarderLobby = skin.charModel[11];
    };
    CharModel(targetCharacter1P);
    CharModel(targetCharacter3P);

    for (auto itemRes : itemResourceConfigInstance) {
        if (!itemRes || !Tools::IsPtrValid(itemRes)) continue;
        itemFields = (ItemResourceFields *)((uintptr_t)itemRes + 0x10);
        if (!Tools::IsPtrValid(itemFields) || itemFields->ID != selectedItemFieldsID) continue;
        itemFields->FxAssetID = skin.charRes[0];
        itemFields->InventoryModelID = skin.charRes[1];
        itemFields->ModelAssetIDRaw = skin.charRes[2];
        itemFields->UIMiniSpriteNameIndex = (uint16_t)(uintptr_t)skin.charRes2[0];
        itemFields->UISmallSpriteNameIndex = (uint16_t)(uintptr_t)skin.charRes2[1];
        itemFields->UISpriteNameIndex = (uint16_t)(uintptr_t)skin.charRes2[2];
        itemFields->UISquareSpriteNameIndex = (uint16_t)(uintptr_t)skin.charRes2[3];
    }

    for (auto roles : RoleConfConfigInstance) {
        if (!roles || !Tools::IsPtrValid(roles)) continue;
        RoleConfFields *roleF = (RoleConfFields *)((uintptr_t)roles + 0x10);
        RoleConfFields *roleFAlt = (RoleConfFields *)((uintptr_t)roles + 0x14);
        auto applyRole = [&](RoleConfFields *role) {
            if (!role || role->ID != selectedRoleFID) return false;
            role->roleLeftArmID = skin.charRole[0];
            role->roleFinalSuitID = skin.charRole[1];
            role->roleBasicHologramID = skin.charRole[2];
            role->ColorID = skin.charRole[3];
            role->ColorSubID = skin.charRole[4];
            role->ShowRare = skin.charRole[5];
            role->RoleLvGroupID = skin.charRole[6];
            role->RolePackID = skin.charRole[7];
            role->LOCID_Name = skin.charRole2[0];
            return true;
        };
        if (!applyRole(roleF)) applyRole(roleFAlt);
    }

    for (auto pack : RolePackConfConfigInstance) {
        if (!pack || !Tools::IsPtrValid(pack)) continue;
        packfields = (RolePackFields *)((uintptr_t)pack + 0x10);
        if (!Tools::IsPtrValid(packfields) || packfields->RolePackID != selectedRolePackID) continue;
        packfields->EntryAnimID = skin.charPack[1];
        packfields->GestureId = skin.charPack[2];
        packfields->HandEffectUI = skin.charPack[3];
        packfields->LoadingFrame = skin.charPack[4];
        packfields->KillStreakSkinID = skin.charPack[5];
    }
}


inline void ApplyWatchSkin(const watcher &w) {
    if (g_targetCharacters.empty()) return;
    if (g_selectedTargetCharIndex < 0 || g_selectedTargetCharIndex >= (int)g_targetCharacters.size()) g_selectedTargetCharIndex = 0;
    const TargetChar &target = g_targetCharacters[g_selectedTargetCharIndex];
    const int sT1P = (target.name == "Charly" || target.name == "charly") ? 710001101 : target.traitor1p;
    for (auto m : CharacterModelConfigInstance) {
        if (!m || !Tools::IsPtrValid(m)) continue;
        auto *cf = (CharacterModelFields*)((uintptr_t)m + 0x10);
        if (!Tools::IsPtrValid(cf)) continue;
        if (cf->Traitor1P == sT1P || cf->Traitor1P == 710001101) {
            cf->BindEffect1P = w.watchvalue;
        }
    }
}

inline void ApplyDeadboxSkin(const deadbox &d) {
    for (auto db : BRDeadboxSkinConfigInstance) {
        if (!db || !Tools::IsPtrValid(db)) continue;
        auto *df = (BRDeadboxSkinFields*)((uintptr_t)db + 0x10);
        if (!Tools::IsPtrValid(df)) continue;
        if (df->ID == 180300004) {
            df->ColorID            = d.dead[0];
            df->DeadBoxEffectAsset = d.dead[1];
            df->Flag               = d.dead[2];
            df->FlagAsset          = d.dead[3];
            df->ModelAsset3P       = d.dead[4];
            df->ModelAssetUI       = d.dead[5];
        }
    }
}

inline void ApplyPlaneSkin(const planeID &p) {
    for (auto pl : BRDropPlaneSkinConfigInstance) {
        if (!pl || !Tools::IsPtrValid(pl)) continue;
        auto *dpf = (BRDropPlaneSkinFields*)((uintptr_t)pl + 0x10);
        if (!Tools::IsPtrValid(dpf)) continue;
        if (dpf->ID == 0) {
            dpf->ColorID          = p.plane[0];
            dpf->ModelAsset1P     = p.plane[1];
            dpf->ModelAsset3P     = p.plane[2];
            dpf->ModelAssetCutScene = p.plane[3];
            dpf->ModelAssetUI     = p.plane[4];
            dpf->Priority         = p.plane[5];
        }
    }
}

inline void SelectSnowboardSkin(int skinId)
{
    void* selectedSkin = FindVehicleSkinConfigById(skinId);
    if (!SkinPtr(selectedSkin))
        return;
    auto* fields = (VehicleSkinConfFields*)((uintptr_t)selectedSkin + 0x10);
    if (!SkinPtr(fields))
        return;
    activeVehicleSkins[31707110] = skinId;
    activeVehicleSkinsById[(int)fields->VehicleId] = skinId;
    activeVehicleSkinConfs[skinId] = selectedSkin;
}

inline void ApplyWeaponSkin(const itemInfo &getitem) {
    const int baseID = getitem.WeaponConf[0];
    const int extraID = getitem.WeaponExtra[0];
    const int skinID = getitem.WeaponConf[2];
    const int itemID = getitem.Item2Inventory[0];
    const int lootID = getitem.Item2Inventory[3];
    void *selectedName = nullptr;
    for (auto *conf : weaponConfInstance) {
        if (!conf) continue;
        const auto *fields = reinterpret_cast<const WeaponConfFields *>(
            static_cast<const unsigned char *>(conf) + 0x20);
        if (fields->ID == static_cast<uint32_t>(skinID)) { selectedName = fields->LOCID_Name; break; }
    }
    ApplyMythicAttachments({baseID, extraID, skinID, itemID, lootID}, getitem.mythicAttach);
    InstallMythicAttachmentRuntimeFresh(m_unity);
    for (auto item : itemInventoryInstance) {
        if (!item) continue;
        item2Fields = (Item2InventoryFields *)((uintptr_t)item + 0x20);
        if (item2Fields->ItemID == getitem.Item2Inventory[0] || item2Fields->ItemID == getitem.Item2Inventory[3]) {
            item2Fields->WeaponAssetGroupID = getitem.Item2Inventory[1];
            item2Fields->WeaponIconID = getitem.Item2Inventory[2];
        }
    }
    for (auto conf : weaponConfInstance) {
        if (!conf) continue;
        weaponconfFields = (WeaponConfFields *)((uintptr_t)conf + 0x20);
        if (baseID == weaponconfFields->ID || extraID == weaponconfFields->ID ||
            skinID == weaponconfFields->ID || itemID == weaponconfFields->ID ||
            lootID == weaponconfFields->ID) {
            weaponconfFields->DefWeaponSkinID = getitem.WeaponConf[2];
            weaponconfFields->DefaultKillBrocast = getitem.WeaponConf[3];
            weaponconfFields->ExternalUnVisible = true;
            if (selectedName) weaponconfFields->LOCID_Name = selectedName;
            if (baseID == weaponconfFields->ID) weaponconfFields->ColorID = getitem.WeaponConf[1];
        }
    }
    KillDecorations::RegisterWeapon(baseID, skinID, getitem.Item2Inventory[2],
        {baseID, extraID, itemID, lootID}, getitem.WeaponConf[1] == 5, getitem.WeaponConf[3]);
    if (getitem.WeaponExtra[4] > 0) {
        activeKillEffects[baseID] = getitem.WeaponExtra[4];
        activeKillEffects[extraID] = getitem.WeaponExtra[4];
        activeKillEffects[skinID] = getitem.WeaponExtra[4];
        activeKillEffects[itemID] = getitem.WeaponExtra[4];
        activeKillEffects[lootID] = getitem.WeaponExtra[4];
        if (getitem.killIcon > 0) {
            activeKillEffects[baseID] = getitem.killIcon;
            activeKillEffects[skinID] = getitem.killIcon;
        }
    }
    for (auto extra : weaponExtraInstance) {
        if (!extra) continue;
        weaponextraFields = (WeaponConfExtraFields *)((uintptr_t)extra + 0x10);
        if (weaponextraFields->ID == baseID || weaponextraFields->ID == extraID ||
            weaponextraFields->ID == skinID || weaponextraFields->ID == itemID ||
            weaponextraFields->ID == lootID) {
            if (getitem.itemName.find("[MYTHIC]") != std::string::npos ||
                getitem.itemName.find("[M]") != std::string::npos) {
                weaponextraFields->DefaultMythicArmor = getitem.WeaponExtra[1];
                if (getitem.itemName.find("AK117 - Memento Mori") != std::string::npos)
                    weaponextraFields->DefaultMythicSig = getitem.WeaponExtra[2];
            }
            weaponextraFields->DefaultDeadReplayEffectId = getitem.WeaponExtra[3];
            weaponextraFields->DefaultKillEffectId = getitem.WeaponExtra[4];
        }
    }
    for (auto asset : weaponAssetGroupInstance) {
        if (!asset) continue;
        weaponAssetFields = (WeaponAssetGroupFields *)((uintptr_t)asset + 0x40);
        if (weaponAssetFields->Id == getitem.WeaponAsset[0] &&
            getitem.WeaponAsset[1] / 10 == getitem.WeaponAsset[2] / 10 &&
            getitem.WeaponAsset[1] > 0)
            weaponAssetFields->FireEffectGroupID = getitem.WeaponAsset[1];
    }
}

inline void CamoContent()
{
    static const struct { const char *label; int mode; } camoModes[] = {
        {"Default / OFF", 0},
        {"Golden Emerald", 1},
        {"Blistering Magma", 2},
        {"Polychromatic", 3},
        {"Glacial Ripple", 4},
        {"Red Sprite", 5},
        {"Aether Crystal", 6},
        {"Platinum", 7},
        {"Diamond", 8},
        {"Damascus", 9},
        {"Gold", 10}
    };
    ImGui::TextColored(ImVec4(1, 0.8f, 0, 1), "Select Camo");
    ImGui::Dummy(ImVec2(0, 10));
    for (int i = 0; i < (int)IM_ARRAYSIZE(camoModes); ++i) {
        bool selected = (i == 0) ? !Config.ExtraMenu.CamoTest : (Config.ExtraMenu.CamoTest && Config.ExtraMenu.CamoTestMode == camoModes[i].mode);
        char rowId[48] = {};
        std::snprintf(rowId, sizeof(rowId), "camo_%d", i);
        if (SkinRow(rowId, camoModes[i].label, &selected) && selected) {
            Config.ExtraMenu.CamoTest = camoModes[i].mode > 0;
            Config.ExtraMenu.CamoTestMode = camoModes[i].mode;
        }
    }
    if (Config.ExtraMenu.CamoTestMode > 0 && weaponCamosConfigInstance.empty()) {
        ImGui::TextWrapped("Camo data is still loading. Open the related game inventory once and wait a moment.");
    }
}

inline void SkinContent(int categoryIndex) {
    static int rarityFilter = 0;
    static char targetSearch[256] = "";
    static const char *filters[] = {"ALL", "MYTHIC", "LEGENDARY", "EPIC", "COMMON"};
    bool skinSearchHot = false;
    bool targetSearchHot = false;

    const float availW = ImGui::GetContentRegionAvail().x;
    const float searchH = 54.0f;
    const float gap = 10.0f;
    const float filterW = ImClamp(availW * 0.25f, 165.0f, 230.0f);
    const float searchW = ImMax(220.0f, availW - filterW - gap);
    SearchField("##Search_v39", searchQuery, IM_ARRAYSIZE(searchQuery), ImVec2(searchW, searchH), categoryIndex == 1 ? "Search character skin..." : categoryIndex == 2 ? "Search watch skin..." : categoryIndex == 3 ? "Search deadbox skin..." : categoryIndex == 4 ? "Search plane skin..." : categoryIndex == 6 ? "Search snowboard skin..." : "Search weapon skin...");
    const bool searchClicked = ImGui::IsItemClicked();
    const bool searchActive = ImGui::IsItemActive();
    const bool searchHovered = ImGui::IsItemHovered();
    skinSearchHot = searchClicked || searchActive || searchHovered;
    if (searchClicked || searchActive) {
        activeInputID = "##Search";
        showKeyboard = true;
    }
    ImGui::SameLine(0.0f, gap);
    SkinFilter("##Combo", &rarityFilter, filters, IM_ARRAYSIZE(filters), ImVec2(filterW, searchH));
    ImGui::Dummy(ImVec2(0.0f, 8.0f));

    if (categoryIndex == 1) {
        if (!g_targetCharacters.empty()) {
            const float infoSize = searchH;
            const float targetSearchW = ImMax(260.0f, availW * 0.47f);
            SearchField("##runtime_target_char_search_v39", targetSearch, IM_ARRAYSIZE(targetSearch), ImVec2(targetSearchW, searchH), "Search custom character...");
            const bool targetClicked = ImGui::IsItemClicked();
            const bool targetActive = ImGui::IsItemActive();
            const bool targetHovered = ImGui::IsItemHovered();
            targetSearchHot = targetClicked || targetActive || targetHovered;
            if (targetClicked || targetActive) {
                activeInputID = "##Search";
                showKeyboard = true;
            }
            ImGui::SameLine(0.0f, gap);
            ImVec2 infoPos = ImGui::GetCursorScreenPos();
            ImGui::InvisibleButton("##Info", ImVec2(infoSize, infoSize));
            const bool infoHovered = ImGui::IsItemHovered();
            const bool infoClicked = ImGui::IsItemClicked();
            ImDrawList *infoDraw = ImGui::GetWindowDrawList();
            infoDraw->AddRectFilled(infoPos, infoPos + ImVec2(infoSize, infoSize), infoHovered ? IM_COL32(28, 22, 42, 245) : IM_COL32(12, 13, 20, 232), 7.0f);
            infoDraw->AddRect(infoPos, infoPos + ImVec2(infoSize, infoSize), infoHovered ? Theme::GetAccentTintU32(0.85f, 0.55f) : IM_COL32(255, 255, 255, 26), 7.0f, 0, infoHovered ? 1.6f : 1.0f);
            ImFont *infoIconFont = F107 ? F107 : ImGui::GetFont();
            const char *infoIcon = ICON_FA_INFO_CIRCLE;
            const float infoIconSize = F107 ? 15.0f : 13.0f;
            const ImVec2 infoText = infoIconFont->CalcTextSizeA(infoIconSize, FLT_MAX, 0.0f, infoIcon);
            infoDraw->AddText(infoIconFont, infoIconSize, ImVec2(infoPos.x + (infoSize - infoText.x) * 0.5f, infoPos.y + (infoSize - infoText.y) * 0.5f), Theme::GetAccentTintU32(1.0f, 1.0f), infoIcon);
            if (infoClicked) ImGui::OpenPopup("##Popup");
            ImGuiViewport *vp = ImGui::GetMainViewport();
            ImGui::SetNextWindowPos(vp->GetCenter(), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
            ImGui::SetNextWindowSize(ImVec2(520.0f, 420.0f), ImGuiCond_Always);
            ImGui::PushStyleColor(ImGuiCol_PopupBg, ImVec4(0.025f, 0.027f, 0.036f, 0.98f));
            ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(menu[0], menu[1], menu[2], 0.70f));
            ImGui::PushStyleColor(ImGuiCol_ModalWindowDimBg, ImVec4(0.03f, 0.03f, 0.05f, 0.72f));
            ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 14.0f);
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(20.0f, 18.0f));
            if (ImGui::BeginPopupModal("##Popup", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoMove)) {
                ImDrawList *popupDraw = ImGui::GetWindowDrawList();
                const ImVec2 popMin = ImGui::GetWindowPos();
                const ImVec2 popSize = ImGui::GetWindowSize();
                popupDraw->AddRect(popMin, popMin + popSize, Theme::GetAccentTintU32(0.8f, 0.34f), 14.0f, 0, 1.2f);
                popupDraw->AddRectFilled(popMin, popMin + popSize, IM_COL32(19, 21, 29, 245), 14.0f);
                popupDraw->AddRect(popMin, popMin + popSize, IM_COL32(255, 255, 255, 18), 14.0f, 0, 1.0f);

                const ImVec2 closePos(popMin.x + popSize.x - 48.0f, popMin.y + 16.0f);
                ImGui::SetCursorScreenPos(closePos);
                ImGui::InvisibleButton("##Close", ImVec2(30.0f, 30.0f));
                const bool closeHover = ImGui::IsItemHovered();
                if (ImGui::IsItemClicked()) ImGui::CloseCurrentPopup();
                popupDraw->AddCircleFilled(closePos + ImVec2(15.0f, 15.0f), 15.0f, closeHover ? IM_COL32(45, 49, 62, 245) : IM_COL32(24, 28, 38, 235), 24);
                ImFont *closeFont = F107 ? F107 : ImGui::GetFont();
                const char *closeIcon = F107 ? ICON_FA_TIMES : "x";
                const float closeSize = F107 ? 13.0f : 15.0f;
                const ImVec2 closeText = closeFont->CalcTextSizeA(closeSize, FLT_MAX, 0.0f, closeIcon);
                popupDraw->AddText(closeFont, closeSize, closePos + ImVec2((30.0f - closeText.x) * 0.5f, (30.0f - closeText.y) * 0.5f), IM_COL32(210, 216, 228, 245), closeIcon);

                ImFont *popupFont = font::inter_semibold ? font::inter_semibold : ImGui::GetFont();
                ImFont *titleFont = F50 ? F50 : popupFont;
                const float titleSize = F50 ? 24.0f : popupFont->FontSize * 1.34f;
                const char *title = "Tutorial";
                const ImVec2 titleText = titleFont->CalcTextSizeA(titleSize, FLT_MAX, 0.0f, title);
                ImGui::SetCursorScreenPos(ImVec2(popMin.x + (popSize.x - titleText.x) * 0.5f, popMin.y + 24.0f));
                popupDraw->AddText(titleFont, titleSize, ImGui::GetCursorScreenPos(), IM_COL32(248, 248, 252, 255), title);
                const char *subtitle = "Learn the basics before you start";
                const float subtitleSize = popupFont->FontSize * 0.82f;
                const ImVec2 subtitleText = popupFont->CalcTextSizeA(subtitleSize, FLT_MAX, 0.0f, subtitle);
                popupDraw->AddText(popupFont, subtitleSize, ImVec2(popMin.x + (popSize.x - subtitleText.x) * 0.5f, popMin.y + 58.0f), IM_COL32(168, 174, 190, 235), subtitle);

                auto drawStep = [&](int number, const char *heading, const char *body, const char *icon, float y) {
                    const ImVec2 cardMin(popMin.x + 28.0f, popMin.y + y);
                    const ImVec2 cardMax(popMin.x + popSize.x - 28.0f, cardMin.y + 74.0f);
                    popupDraw->AddRectFilled(cardMin, cardMax, IM_COL32(21, 24, 34, 238), 8.0f);
                    popupDraw->AddRect(cardMin, cardMax, IM_COL32(255, 255, 255, 20), 8.0f, 0, 1.2f);
                    const ImVec2 circle(cardMin.x + 35.0f, cardMin.y + 37.0f);
                    popupDraw->AddCircle(circle, 18.0f, Theme::GetAccentTintU32(1.0f, 0.86f), 32, 2.0f);
                    char numBuf[8] = {};
                    std::snprintf(numBuf, sizeof(numBuf), "%d", number);
                    const ImVec2 numSize = popupFont->CalcTextSizeA(19.0f, FLT_MAX, 0.0f, numBuf);
                    popupDraw->AddText(popupFont, 19.0f, circle - ImVec2(numSize.x * 0.5f, numSize.y * 0.5f), Theme::GetAccentTintU32(1.0f, 1.0f), numBuf);
                    popupDraw->AddText(popupFont, popupFont->FontSize * 1.02f, ImVec2(cardMin.x + 72.0f, cardMin.y + 15.0f), IM_COL32(245, 246, 250, 255), heading);
                    popupDraw->AddText(ImGui::GetFont(), ImGui::GetFontSize() * 0.92f, ImVec2(cardMin.x + 72.0f, cardMin.y + 39.0f), IM_COL32(176, 183, 198, 238), body);
                    if (F107 && icon) {
                        const ImVec2 iconSize = F107->CalcTextSizeA(24.0f, FLT_MAX, 0.0f, icon);
                        popupDraw->AddText(F107, 24.0f, ImVec2(cardMax.x - 42.0f - iconSize.x * 0.5f, cardMin.y + 37.0f - iconSize.y * 0.5f), Theme::GetAccentTintU32(1.0f, 0.92f), icon);
                    }
                };

                drawStep(1, "Search Target", "Find the character slot you want to replace.", ICON_FA_SEARCH, 96.0f);
                drawStep(2, "Select Slot", "Pick the matching character from the combo.", ICON_FA_LIST, 178.0f);
                drawStep(3, "Apply Skin", "Enable a skin result to inject it into that slot.", ICON_FA_MAGIC, 260.0f);

                popupDraw->AddLine(ImVec2(popMin.x + 20.0f, popMin.y + 356.0f), ImVec2(popMin.x + popSize.x - 20.0f, popMin.y + 356.0f), IM_COL32(255, 255, 255, 18), 1.0f);
                ImGui::SetCursorScreenPos(ImVec2(popMin.x + 28.0f, popMin.y + 372.0f));
                if (PopupButton("##Skip", ImVec2(190.0f, 42.0f), "Skip", false)) ImGui::CloseCurrentPopup();
                ImGui::SetCursorScreenPos(ImVec2(popMin.x + popSize.x - 28.0f - 190.0f, popMin.y + 372.0f));
                if (PopupButton("##Accept", ImVec2(190.0f, 42.0f), "Got it", true)) ImGui::CloseCurrentPopup();
                ImGui::EndPopup();
            }
            ImGui::PopStyleVar(2);
            ImGui::PopStyleColor(3);
            ImGui::SameLine(0.0f, gap);

            static std::vector<int> targetIndices;
            static std::vector<const char *> targetNames;
            targetIndices.clear();
            targetNames.clear();
            std::string targetQuery = targetSearch;
            for (char &ch : targetQuery) ch = (char)std::tolower((unsigned char)ch);
            targetNames.reserve(g_targetCharacters.size());
            targetIndices.reserve(g_targetCharacters.size());
            for (int i = 0; i < (int)g_targetCharacters.size(); ++i) {
                std::string name = g_targetCharacters[i].name;
                for (char &ch : name) ch = (char)std::tolower((unsigned char)ch);
                if (targetQuery.empty() || name.find(targetQuery) != std::string::npos) {
                    targetIndices.push_back(i);
                    targetNames.push_back(g_targetCharacters[i].name.c_str());
                }
            }
            if (!targetNames.empty()) {
                int currentInFiltered = 0;
                for (int i = 0; i < (int)targetIndices.size(); ++i) {
                    if (targetIndices[i] == g_selectedTargetCharIndex) {
                        currentInFiltered = i;
                        break;
                    }
                }
                const float comboW = ImMax(180.0f, availW - targetSearchW - infoSize - gap * 2.0f);
                if (SkinFilter("##Combo", &currentInFiltered, targetNames.data(), (int)targetNames.size(), ImVec2(comboW, searchH))) {
                    g_selectedTargetCharIndex = targetIndices[currentInFiltered];
                }
            } else {
                ImGui::TextColored(ImVec4(0.78f, 0.70f, 0.92f, 1.0f), "No matching characters");
            }
            ImGui::Dummy(ImVec2(0.0f, 4.0f));
        } else {
            ImGui::TextColored(ImVec4(0.78f, 0.70f, 0.92f, 1.0f), "Loading target characters...");
            ImGui::Dummy(ImVec2(0.0f, 6.0f));
        }
    }

    char query[64] = {};
    std::snprintf(query, sizeof(query), "%s", searchQuery);
    for (char &ch : query) ch = (char)std::tolower((unsigned char)ch);

    bool isEmpty = false;
    if (categoryIndex == 0) isEmpty = itemData.empty();
    else if (categoryIndex == 1) isEmpty = charData.empty();
    else if (categoryIndex == 2) isEmpty = watch.empty();
    else if (categoryIndex == 3) isEmpty = deadboxF.empty();
    else if (categoryIndex == 4) isEmpty = dropplane.empty();
    else if (categoryIndex == 6) isEmpty = snowboardData.empty();
    if (isEmpty && categoryIndex != 5) {
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.78f, 0.70f, 0.92f, 1.0f));
        ImGui::TextWrapped("Skin data is still loading. Open the related game inventory once and wait a moment.");
        ImGui::PopStyleColor();
        if (showKeyboard && ImGui::IsMouseClicked(0) && !skinSearchHot && !targetSearchHot && ImGui::GetIO().MousePos.y < ImGui::GetIO().DisplaySize.y * 0.515f) showKeyboard = false;
        if (showKeyboard) {
            if (activeInputID == "##Search") Keyboard("##Keyboard", targetSearch, IM_ARRAYSIZE(targetSearch), &showKeyboard);
            else Keyboard("##Keyboard", searchQuery, IM_ARRAYSIZE(searchQuery), &showKeyboard);
        }
        return;
    }

    bool found = false;
    if (categoryIndex == 0) {
        for (int i = 0; i < (int)itemData.size(); ++i) {
            const auto &item = itemData[i];
            std::string lower = item.itemName;
            for (char &ch : lower) ch = (char)std::tolower((unsigned char)ch);
            if (lower.find(query) == std::string::npos || !SkinMatches(item.itemName, rarityFilter)) continue;
            found = true;
            char rowId[48] = {};
            std::snprintf(rowId, sizeof(rowId), "weapon_%d", i);
            {
                const bool changed = SkinRow(rowId, item.itemName, &sBool[item.itemName]);
                if (changed && sBool[item.itemName]) ApplyWeaponSkin(item);
            }
        }
    } else if (categoryIndex == 1) {
        for (int i = 0; i < (int)charData.size(); ++i) {
            const auto &character = charData[i];
            std::string lower = character.charName;
            for (char &ch : lower) ch = (char)std::tolower((unsigned char)ch);
            if (lower.find(query) == std::string::npos || !SkinMatches(character.charName, rarityFilter)) continue;
            found = true;
            char rowId[48] = {};
            std::snprintf(rowId, sizeof(rowId), "character_%d", i);
            const bool changed = SkinRow(rowId, character.charName, &sBool[character.charName]);
            if (changed && sBool[character.charName]) CharSkin(character);
        }
    } else if (categoryIndex == 2) {
        for (int i = 0; i < (int)watch.size(); ++i) {
            const auto &w = watch[i];
            if (w.watchname.find("Watch") == std::string::npos) continue;
            std::string lower = w.watchname;
            for (char &ch : lower) ch = (char)std::tolower((unsigned char)ch);
            if (lower.find(query) == std::string::npos || !SkinMatches(w.watchname, rarityFilter)) continue;
            found = true;
            char rowId[48] = {};
            std::snprintf(rowId, sizeof(rowId), "watch_%d", i);
            const bool changed = SkinRow(rowId, w.watchname, &sBool[w.watchname]);
            if (changed && sBool[w.watchname]) ApplyWatchSkin(w);
        }
    } else if (categoryIndex == 3) {
        for (int i = 0; i < (int)deadboxF.size(); ++i) {
            const auto &d = deadboxF[i];
            std::string lower = d.deadname;
            for (char &ch : lower) ch = (char)std::tolower((unsigned char)ch);
            if (lower.find(query) == std::string::npos || !SkinMatches(d.deadname, rarityFilter)) continue;
            found = true;
            char rowId[48] = {};
            std::snprintf(rowId, sizeof(rowId), "deadbox_%d", i);
            const bool changed = SkinRow(rowId, d.deadname, &sBool[d.deadname]);
            if (changed && sBool[d.deadname]) ApplyDeadboxSkin(d);
        }
    } else if (categoryIndex == 4) {
        for (int i = 0; i < (int)dropplane.size(); ++i) {
            const auto &p = dropplane[i];
            std::string lower = p.planename;
            for (char &ch : lower) ch = (char)std::tolower((unsigned char)ch);
            if (lower.find(query) == std::string::npos || !SkinMatches(p.planename, rarityFilter)) continue;
            found = true;
            char rowId[48] = {};
            std::snprintf(rowId, sizeof(rowId), "plane_%d", i);
            const bool changed = SkinRow(rowId, p.planename, &sBool[p.planename]);
            if (changed && sBool[p.planename]) ApplyPlaneSkin(p);
        }
    } else if (categoryIndex == 5) {
        CamoContent();
        found = true;
    } else if (categoryIndex == 6) {
        for (int i = 0; i < (int)snowboardData.size(); ++i) {
            const auto &sb = snowboardData[i];
            std::string lower = sb.skinName;
            for (char &ch : lower) ch = (char)std::tolower((unsigned char)ch);
            if (lower.find(query) == std::string::npos || !SkinMatches(sb.skinName, rarityFilter)) continue;
            found = true;
            char rowId[48] = {};
            std::snprintf(rowId, sizeof(rowId), "snowboard_%d", i);
            const bool wasOn = sBool[sb.skinName];
            const bool changed = SkinRow(rowId, sb.skinName, &sBool[sb.skinName]);
            if (changed && sBool[sb.skinName]) {
                SelectSnowboardSkin(sb.skinId);
                for (const auto &other : snowboardData) {
                    if (other.skinName != sb.skinName) sBool[other.skinName] = false;
                }
            } else if (changed && wasOn && !sBool[sb.skinName]) {
                activeVehicleSkins.erase(31707110);
                activeVehicleSkinsById.clear();
                activeVehicleSkinConfs.erase(sb.skinId);
            }
        }
    }
    if (!found) ImGui::TextWrapped("No results found for '%s'.", searchQuery);
    if (showKeyboard && ImGui::IsMouseClicked(0) && !skinSearchHot && !targetSearchHot && ImGui::GetIO().MousePos.y < ImGui::GetIO().DisplaySize.y * 0.515f) showKeyboard = false;
    if (showKeyboard) {
        if (activeInputID == "##Search") Keyboard("##Keyboard", targetSearch, IM_ARRAYSIZE(targetSearch), &showKeyboard);
        else Keyboard("##Keyboard", searchQuery, IM_ARRAYSIZE(searchQuery), &showKeyboard);
    }
}

} // namespace runtime_preview_menu
