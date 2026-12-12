#pragma once

#include <jni.h>
#include <string>
#include <ctime>
#include <cstdio>
#include <sys/sysinfo.h>

#include "../System/UI/TextureLoader.h"
#include "Assets/Image/bg.h"

extern JavaVM* jvm;
extern float menu[4];
extern ImFont* F50;
extern ImFont* F107;

namespace font {
    extern ImFont* inter_semibold;
}

namespace runtime_preview_menu {

struct Texture {
    GLuint id = 0;
};

struct StateRefs {
    bool &dark;
    float &tabAlpha;
    float &tabAdd;
    int &page;
    int &activeTab;
    bool &windowCollapsed;
    bool &isMenuVisible;
    double &collapseBarLastActiveTime;
    float &collapseBarOpacityAnim;
    float &collapseBarPressAnim;
};

static Texture g_menuBackground;

static bool g_popupFocusVisible = false;
static ImVec2 g_popupFocusMin(0.0f, 0.0f);
static ImVec2 g_popupFocusMax(0.0f, 0.0f);

inline void EnsureTexture(Texture &texture, const unsigned char *bytes, int size)
{
    if (texture.id != 0) {
        return;
    }
    texture.id = LoadTextureFromMemory(bytes, size);
}

inline void EnsureTexturesLoaded()
{
    EnsureTexture(g_menuBackground, bg_data, (int)sizeof(bg_data));
}

inline void ResetPopupFocusWindow()
{
    g_popupFocusVisible = false;
    g_popupFocusMin = ImVec2(0.0f, 0.0f);
    g_popupFocusMax = ImVec2(0.0f, 0.0f);
}

inline void RegisterPopupFocusWindow()
{
    const ImVec2 min = ImGui::GetWindowPos();
    const ImVec2 windowSize = ImGui::GetWindowSize();
    const ImVec2 max(min.x + windowSize.x, min.y + windowSize.y);
    if (!g_popupFocusVisible) {
        g_popupFocusVisible = true;
        g_popupFocusMin = min;
        g_popupFocusMax = max;
        return;
    }

    g_popupFocusMin.x = ImMin(g_popupFocusMin.x, min.x);
    g_popupFocusMin.y = ImMin(g_popupFocusMin.y, min.y);
    g_popupFocusMax.x = ImMax(g_popupFocusMax.x, max.x);
    g_popupFocusMax.y = ImMax(g_popupFocusMax.y, max.y);
}

inline void DrawPopupBackdropFocusLayer(ImDrawList *drawList)
{
    if (drawList == nullptr || !g_popupFocusVisible) {
        return;
    }

    drawList->PushClipRectFullScreen();
    const ImVec2 viewportMax = ImGui::GetIO().DisplaySize;
    const ImVec2 holeMin(
        ImClamp(g_popupFocusMin.x, 0.0f, viewportMax.x),
        ImClamp(g_popupFocusMin.y, 0.0f, viewportMax.y)
    );
    const ImVec2 holeMax(
        ImClamp(g_popupFocusMax.x, 0.0f, viewportMax.x),
        ImClamp(g_popupFocusMax.y, 0.0f, viewportMax.y)
    );
    const ImU32 dimColor = IM_COL32(8, 0, 14, 172);

    if (holeMin.y > 0.0f) drawList->AddRectFilled(ImVec2(0.0f, 0.0f), ImVec2(viewportMax.x, holeMin.y), dimColor);
    if (holeMin.x > 0.0f) drawList->AddRectFilled(ImVec2(0.0f, holeMin.y), ImVec2(holeMin.x, holeMax.y), dimColor);
    if (holeMax.x < viewportMax.x) drawList->AddRectFilled(ImVec2(holeMax.x, holeMin.y), ImVec2(viewportMax.x, holeMax.y), dimColor);
    if (holeMax.y < viewportMax.y) drawList->AddRectFilled(ImVec2(0.0f, holeMax.y), viewportMax, dimColor);

    drawList->AddRect(holeMin, holeMax, Theme::GetAccentTintU32(1.0f, 0.18f), 10.0f, 0, 1.0f);
    drawList->PopClipRect();
}

inline void CollapseMenu(StateRefs &state)
{
    state.windowCollapsed = true;
    state.isMenuVisible = false;
    state.collapseBarLastActiveTime = ImGui::GetTime();
    state.collapseBarOpacityAnim = 1.0f;
    state.collapseBarPressAnim = 0.0f;
}

} // namespace runtime_preview_menu

namespace ImGui {

inline bool AstralInput(const char *label, char *buf, size_t buf_size, const ImVec2 &size = ImVec2(0, 0))
{
    ImGuiWindow *window = GetCurrentWindow();
    if (window->SkipItems)
        return false;

    ImGuiContext &g = *GImGui;
    ImGuiIO &io = g.IO;
    const ImGuiStyle &style = g.Style;
    const ImGuiID id = window->GetID(label);

    static float cursorBlinkTimer = 0.0f;
    static bool cursorVisible = true;

    ImVec2 pos = window->DC.CursorPos;
    ImVec2 inputSize = size;
    if (inputSize.x <= 0.0f)
        inputSize.x = GetContentRegionAvail().x;
    if (inputSize.y <= 0.0f)
        inputSize.y = 50.0f;

    ImRect bb(pos, ImVec2(pos.x + inputSize.x, pos.y + inputSize.y));
    ItemSize(bb, style.FramePadding.y);
    if (!ItemAdd(bb, id))
        return false;

    bool hovered = false;
    bool held = false;
    ButtonBehavior(bb, id, &hovered, &held);
    const bool clicked = hovered && IsMouseClicked(0);
    const bool isActive = g.ActiveId == id;

    if (clicked) {
        SetActiveID(id, window);
        SetFocusID(id, window);
        FocusWindow(window);
    }

    if (isActive) {
        cursorBlinkTimer += io.DeltaTime;
        if (cursorBlinkTimer >= 1.0f) {
            cursorBlinkTimer = 0.0f;
            cursorVisible = !cursorVisible;
        }
    } else {
        cursorBlinkTimer = 0.0f;
        cursorVisible = true;
    }

    ImU32 bgColor = GetColorU32(isActive ? c::elements::background_hovered : hovered ? c::button::background_hovered : c::widget::background);
    ImU32 borderColor = GetColorU32(isActive ? c::accent : c::button::outline);
    ImDrawList *draw_list = window->DrawList;
    draw_list->AddRectFilled(bb.Min, bb.Max, bgColor, 4.0f);
    draw_list->AddRect(bb.Min, bb.Max, borderColor, 4.0f, 0, 1.0f);

    std::string text = buf ? buf : "";
    ImVec2 textPos(bb.Min.x + 15.0f, bb.Min.y + (inputSize.y - GetFontSize()) * 0.5f);
    PushClipRect(ImVec2(bb.Min.x + 10.0f, bb.Min.y), ImVec2(bb.Max.x - 10.0f, bb.Max.y), true);

    if (text.empty() && !isActive) {
        ImVec4 hintColor = c::text::text_hov;
        hintColor.w *= 0.70f;
        draw_list->AddText(textPos, GetColorU32(hintColor), "Type here...");
    } else {
        draw_list->AddText(textPos, GetColorU32(c::text::text_active), text.c_str());
        if (isActive && cursorVisible) {
            ImVec2 textSize = CalcTextSize(text.c_str());
            const float cursorX = textPos.x + textSize.x + 2.0f;
            draw_list->AddLine(ImVec2(cursorX, textPos.y), ImVec2(cursorX, textPos.y + GetFontSize()), GetColorU32(c::text::text_active), 2.0f);
        }
    }

    PopClipRect();

    if (isActive) {
        const float animProgress = fmod(cursorBlinkTimer, 1.0f);
        const float lineWidth = bb.GetWidth() * 0.3f;
        const float lineStart = bb.Min.x + (bb.GetWidth() - lineWidth) * 0.5f;
        const float lineEnd = lineStart + lineWidth;
        float alpha = animProgress > 0.5f ? (1.0f - animProgress) * 2.0f : animProgress * 2.0f;
        ImVec4 lineColorF = c::accent;
        lineColorF.w = alpha;
        draw_list->AddLine(ImVec2(lineStart, bb.Max.y - 2.0f), ImVec2(lineEnd, bb.Max.y - 2.0f), GetColorU32(lineColorF), 3.0f);
    }

    return false;
}

} // namespace ImGui

enum class SidebarSymbol { Font, Layers, Watch, Camo, Snowboard };

struct SidebarItem {
    const char *icon;
    const char *label;
    SidebarSymbol symbol = SidebarSymbol::Font;
};

static constexpr SidebarItem kSidebarItems[] = {
    {ICON_FA_HOME, "HOME"},
    {ICON_FA_EYE, "VISUAL"},
    {ICON_FA_CROSSHAIRS, "AIMBOT"},
    {ICON_FA_MICROCHIP, "MEMORY"},
    {ICON_FA_TH_LIST, "WEAPON"},
    {ICON_FA_USER, "CHARACTER"},
    {"", "WATCH", SidebarSymbol::Watch},
    {ICON_FA_CUBE, "DEADBOX"},
    {ICON_FA_PLANE, "PLANE"},
    {"", "CAMO", SidebarSymbol::Camo},
    {"", "SNOWBOARD", SidebarSymbol::Snowboard},
    {ICON_FA_ELLIPSIS_H, "MISC"},
};

inline int SidebarItemCount()
{
    return IM_ARRAYSIZE(kSidebarItems);
}

inline const char *SidebarLabelForPage(int page)
{
    const int index = ImClamp(page - 1, 0, SidebarItemCount() - 1);
    return kSidebarItems[index].label;
}

inline std::string AndroidStaticString(const char *className, const char *fieldName, const char *fallback)
{
    if (jvm == nullptr || className == nullptr || fieldName == nullptr)
        return fallback ? fallback : "";

    JNIEnv *env = nullptr;
    bool attached = false;
    if (jvm->GetEnv(reinterpret_cast<void **>(&env), JNI_VERSION_1_6) != JNI_OK) {
        if (jvm->AttachCurrentThread(&env, nullptr) != JNI_OK || env == nullptr)
            return fallback ? fallback : "";
        attached = true;
    }

    std::string result = fallback ? fallback : "";
    jclass klass = env->FindClass(className);
    if (klass != nullptr) {
        jfieldID field = env->GetStaticFieldID(klass, fieldName, "Ljava/lang/String;");
        if (field != nullptr) {
            jstring value = static_cast<jstring>(env->GetStaticObjectField(klass, field));
            if (value != nullptr) {
                const char *chars = env->GetStringUTFChars(value, nullptr);
                if (chars != nullptr) {
                    result = chars;
                    env->ReleaseStringUTFChars(value, chars);
                }
                env->DeleteLocalRef(value);
            }
        }
        env->DeleteLocalRef(klass);
    }

    if (attached)
        jvm->DetachCurrentThread();
    return result;
}

inline std::string DeviceName()
{
    static std::string cached;
    if (!cached.empty())
        return cached;
    const std::string brand = AndroidStaticString("android/os/Build", "BRAND", "Android");
    const std::string model = AndroidStaticString("android/os/Build", "MODEL", "Device");
    cached = brand.empty() || model.empty() || model.find(brand) != std::string::npos ? model : brand + " " + model;
    return cached;
}

inline std::string OsVersion()
{
    static std::string cached;
    if (cached.empty())
        cached = "Android " + AndroidStaticString("android/os/Build$VERSION", "RELEASE", "");
    return cached;
}

inline std::string PackageName()
{
    if (jvm == nullptr)
        return "CODM";
    JNIEnv *env = nullptr;
    bool attached = false;
    if (jvm->GetEnv(reinterpret_cast<void **>(&env), JNI_VERSION_1_6) != JNI_OK) {
        if (jvm->AttachCurrentThread(&env, nullptr) != JNI_OK || env == nullptr)
            return "CODM";
        attached = true;
    }

    std::string result = "CODM";
    jclass activityThreadClass = env->FindClass("android/app/ActivityThread");
    if (activityThreadClass != nullptr) {
        jfieldID currentThreadField = env->GetStaticFieldID(activityThreadClass, "sCurrentActivityThread", "Landroid/app/ActivityThread;");
        jobject currentThread = currentThreadField ? env->GetStaticObjectField(activityThreadClass, currentThreadField) : nullptr;
        jfieldID applicationField = env->GetFieldID(activityThreadClass, "mInitialApplication", "Landroid/app/Application;");
        jobject application = currentThread && applicationField ? env->GetObjectField(currentThread, applicationField) : nullptr;
        if (application != nullptr) {
            jclass contextClass = env->FindClass("android/content/Context");
            jmethodID getPackageName = contextClass ? env->GetMethodID(contextClass, "getPackageName", "()Ljava/lang/String;") : nullptr;
            jstring packageName = getPackageName ? static_cast<jstring>(env->CallObjectMethod(application, getPackageName)) : nullptr;
            if (packageName != nullptr) {
                const char *chars = env->GetStringUTFChars(packageName, nullptr);
                if (chars != nullptr) {
                    result = chars;
                    env->ReleaseStringUTFChars(packageName, chars);
                }
                env->DeleteLocalRef(packageName);
            }
            if (contextClass) env->DeleteLocalRef(contextClass);
            env->DeleteLocalRef(application);
        }
        if (currentThread) env->DeleteLocalRef(currentThread);
        env->DeleteLocalRef(activityThreadClass);
    }

    if (attached)
        jvm->DetachCurrentThread();
    return result;
}

inline std::string MemoryUsage()
{
    struct sysinfo info {};
    if (sysinfo(&info) != 0 || info.totalram == 0)
        return "Runtime";
    const unsigned long long total = static_cast<unsigned long long>(info.totalram) * info.mem_unit;
    const unsigned long long freeRam = static_cast<unsigned long long>(info.freeram) * info.mem_unit;
    const double usedGb = static_cast<double>(total - freeRam) / (1024.0 * 1024.0 * 1024.0);
    const double totalGb = static_cast<double>(total) / (1024.0 * 1024.0 * 1024.0);
    char buffer[64] = {};
    std::snprintf(buffer, sizeof(buffer), "%.2f GB / %.2f GB", usedGb, totalGb);
    return buffer;
}

inline std::string ExpiryLabel()
{
    const std::string countdown = getExpiryCountdown();
    if (!EXP.empty() && EXP != " ")
        return EXP + " (" + countdown + ")";
    return countdown.empty() ? "Unknown" : countdown;
}

struct LoginLayout {
    ImVec2 size;
    ImVec2 leftMin;
    ImVec2 leftMax;
    ImVec2 rightMin;
    ImVec2 rightMax;
    ImVec2 authMin;
    float authW;
};

inline LoginLayout LoginShell(ImDrawList *draw, const ImVec2 &pos, const ImVec2 &size)
{
    const float outerRounding = 10.0f;
    const float innerInset = 10.0f;
    const float innerRounding = 12.0f;
    const float outerGlowHeight = size.y * 0.42f;
    const ImVec2 innerMin = pos + ImVec2(innerInset, innerInset);
    const ImVec2 innerMax = pos + size - ImVec2(innerInset, innerInset);
    const float splitX = innerMin.x + ImMin(300.0f, (innerMax.x - innerMin.x) * 0.46f);
    LoginLayout layout{};
    layout.size = size;
    layout.leftMin = innerMin;
    layout.leftMax = ImVec2(splitX, innerMax.y);
    layout.rightMin = ImVec2(splitX, innerMin.y);
    layout.rightMax = innerMax;
    const float rightPad = 76.0f;
    layout.authMin = ImVec2(layout.rightMin.x + rightPad, layout.rightMin.y + 42.0f);
    layout.authW = (layout.rightMax.x - layout.rightMin.x) - rightPad * 2.0f;
    draw->AddRectFilled(pos, pos + size, IM_COL32(0, 0, 0, 110), outerRounding);
    draw->AddRectFilledMultiColor(pos, ImVec2(pos.x + size.x, pos.y + outerGlowHeight), Theme::GetAccentTintU32(0.22f, 0.10f), Theme::GetAccentTintU32(0.16f, 0.05f), IM_COL32(0, 0, 0, 0), IM_COL32(0, 0, 0, 0));
    draw->AddRectFilled(layout.leftMin, layout.leftMax, IM_COL32(0, 0, 0, 51), innerRounding, ImDrawFlags_RoundCornersLeft);
    draw->AddRectFilled(layout.rightMin, layout.rightMax, IM_COL32(0, 0, 0, 255), innerRounding, ImDrawFlags_RoundCornersRight);
    draw->AddRect(innerMin, innerMax, IM_COL32(0x20, 0x21, 0x23, 255), innerRounding, 0, 2.0f);
    return layout;
}

inline void LoginFeatureIcon(ImDrawList *draw, const ImVec2 &center, int iconType, ImU32 accent)
{
    if (iconType == 0) {
        draw->AddRect(ImVec2(center.x - 10.0f, center.y - 10.0f), ImVec2(center.x + 10.0f, center.y + 10.0f), accent, 2.0f, 0, 3.0f);
        draw->AddLine(ImVec2(center.x - 10.0f, center.y - 10.0f), ImVec2(center.x, center.y - 18.0f), accent, 2.0f);
        draw->AddLine(ImVec2(center.x + 10.0f, center.y - 10.0f), ImVec2(center.x, center.y - 18.0f), accent, 2.0f);
    } else if (iconType == 1) {
        draw->AddRect(ImVec2(center.x - 9.0f, center.y - 1.0f), ImVec2(center.x + 9.0f, center.y + 12.0f), accent, 2.0f, 0, 2.0f);
        draw->AddBezierCubic(ImVec2(center.x - 7.0f, center.y - 1.0f), ImVec2(center.x - 7.0f, center.y - 15.0f), ImVec2(center.x + 7.0f, center.y - 15.0f), ImVec2(center.x + 7.0f, center.y - 1.0f), accent, 2.0f, 18);
    } else {
        draw->AddLine(ImVec2(center.x, center.y - 12.0f), ImVec2(center.x - 7.0f, center.y + 1.0f), accent, 4.0f);
        draw->AddLine(ImVec2(center.x, center.y - 12.0f), ImVec2(center.x + 5.0f, center.y - 2.0f), accent, 4.0f);
        draw->AddLine(ImVec2(center.x - 3.0f, center.y), ImVec2(center.x - 8.0f, center.y + 13.0f), accent, 4.0f);
    }
}

inline void LoginFeatureRow(ImDrawList *draw, const ImVec2 &leftMin, float y, int iconType, const char *label, const char *value)
{
    ImFont *labelFont = font::inter_semibold ? font::inter_semibold : ImGui::GetFont();
    const ImVec2 iconMin(leftMin.x + 30.0f, y);
    draw->AddRectFilled(iconMin, ImVec2(iconMin.x + 58.0f, iconMin.y + 58.0f), Theme::GetAccentTintU32(0.26f, 0.40f), 10.0f);
    draw->AddRect(iconMin, ImVec2(iconMin.x + 58.0f, iconMin.y + 58.0f), Theme::GetAccentTintU32(0.88f, 0.30f), 10.0f, 0, 1.0f);
    LoginFeatureIcon(draw, ImVec2(iconMin.x + 29.0f, iconMin.y + 29.0f), iconType, Theme::GetAccentU32());
    draw->AddText(labelFont, 13.0f, ImVec2(iconMin.x + 78.0f, iconMin.y + 8.0f), IM_COL32(242, 242, 250, 255), label);
    draw->AddText(labelFont, 12.0f, ImVec2(iconMin.x + 78.0f, iconMin.y + 28.0f), IM_COL32(180, 184, 202, 245), value);
}

inline void LoginBrand(
    ImDrawList *draw,
    const ImVec2 &leftMin,
    const ImVec2 &leftMax,
    const char *brand,
    const char *version,
    const char *edition,
    const char *feature1Title,
    const char *feature1Text,
    const char *feature2Title,
    const char *feature2Text,
    const char *feature3Title,
    const char *feature3Text)
{
    ImFont *brandFont = F50 ? F50 : ImGui::GetFont();
    ImFont *labelFont = font::inter_semibold ? font::inter_semibold : ImGui::GetFont();
    const float brandSize = F50 ? 34.0f : brandFont->FontSize * 1.45f;
    const float versionSize = F50 ? 30.0f : brandFont->FontSize * 1.25f;
    const float centerX = (leftMin.x + leftMax.x) * 0.5f;
    const ImVec2 brandSizePx = brandFont->CalcTextSizeA(brandSize, FLT_MAX, 0.0f, brand);
    const ImVec2 versionSizePx = brandFont->CalcTextSizeA(versionSize, FLT_MAX, 0.0f, version);
    draw->AddText(brandFont, brandSize, ImVec2(centerX - brandSizePx.x * 0.5f, leftMin.y + 46.0f), Theme::GetAccentU32(), brand);
    draw->AddText(brandFont, versionSize, ImVec2(centerX - versionSizePx.x * 0.5f, leftMin.y + 90.0f), IM_COL32(255, 255, 255, 255), version);
    const ImVec2 editionSize = labelFont->CalcTextSizeA(13.0f, FLT_MAX, 0.0f, edition);
    draw->AddText(labelFont, 13.0f, ImVec2(centerX - editionSize.x * 0.5f, leftMin.y + 132.0f), IM_COL32(190, 190, 205, 245), edition);
    LoginFeatureRow(draw, leftMin, leftMin.y + 190.0f, 0, feature1Title, feature1Text);
    LoginFeatureRow(draw, leftMin, leftMin.y + 270.0f, 1, feature2Title, feature2Text);
    LoginFeatureRow(draw, leftMin, leftMin.y + 350.0f, 2, feature3Title, feature3Text);
}

inline void LoginWelcome(ImDrawList *draw, const ImVec2 &authMin, float authW, const char *welcomeA, const char *welcomeB, const char *subtitle)
{
    ImFont *titleFont = F50 ? F50 : ImGui::GetFont();
    ImFont *labelFont = font::inter_semibold ? font::inter_semibold : ImGui::GetFont();
    const ImVec2 welcomeASize = titleFont->CalcTextSizeA(24.0f, FLT_MAX, 0.0f, welcomeA);
    const ImVec2 welcomeBSize = titleFont->CalcTextSizeA(24.0f, FLT_MAX, 0.0f, welcomeB);
    const float x = authMin.x + (authW - welcomeASize.x - welcomeBSize.x) * 0.5f;
    draw->AddText(titleFont, 24.0f, ImVec2(x, authMin.y + 46.0f), IM_COL32(250, 242, 255, 255), welcomeA);
    draw->AddText(titleFont, 24.0f, ImVec2(x + welcomeASize.x, authMin.y + 46.0f), Theme::GetAccentU32(), welcomeB);
    const ImVec2 subSize = labelFont->CalcTextSizeA(13.0f, FLT_MAX, 0.0f, subtitle);
    draw->AddText(labelFont, 13.0f, ImVec2(authMin.x + (authW - subSize.x) * 0.5f, authMin.y + 80.0f), IM_COL32(150, 154, 172, 245), subtitle);
}

struct Geometry {
    ImVec2 bodyMin;
    ImVec2 bodyMax;
    ImVec2 sidebarMin;
    ImVec2 sidebarMax;
    ImVec2 contentMin;
    ImVec2 contentMax;
    ImVec2 titleCardMin;
    ImVec2 titleCardSize;
    ImVec2 saveButtonMin;
    ImVec2 loadButtonMin;
    ImVec2 closeButtonMin;
    ImVec2 actionButtonSize;
    ImVec2 hostMin;
    ImVec2 hostMax;
    ImVec2 contentInnerMin;
    ImVec2 contentInnerSize;
    float footerHeight;
};

inline Geometry BuildGeometry(
    const ImVec2 &windowPos,
    const ImVec2 &windowSize,
    float uiScale,
    float outerPad,
    float sidebarWidth,
    float contentPad,
    float headerHeight,
    const ImVec2 &headerActionSize,
    float headerActionGap)
{
    Geometry g{};
    g.bodyMin = ImVec2(windowPos.x + outerPad, windowPos.y + outerPad);
    g.bodyMax = ImVec2(windowPos.x + windowSize.x - outerPad, windowPos.y + windowSize.y - outerPad);
    g.sidebarMin = g.bodyMin;
    g.sidebarMax = ImVec2(g.sidebarMin.x + sidebarWidth, g.bodyMax.y);
    g.contentMin = ImVec2(g.sidebarMax.x + contentPad, g.bodyMin.y);
    g.contentMax = ImVec2(g.bodyMax.x, g.bodyMax.y);
    g.titleCardMin = ImVec2(g.contentMin.x + 6.0f * uiScale, g.contentMin.y);
    g.titleCardSize = ImVec2((g.contentMax.x - g.contentMin.x - 12.0f * uiScale) - (headerActionSize.x * 3.0f + headerActionGap * 2.0f + 14.0f * uiScale), headerHeight);
    const float headerActionY = g.titleCardMin.y + (headerHeight - headerActionSize.y) * 0.5f;
    const float headerActionX = g.contentMax.x - headerActionSize.x - 20.0f * uiScale;
    g.saveButtonMin = ImVec2(headerActionX - (headerActionSize.x + headerActionGap) * 2.0f, headerActionY);
    g.loadButtonMin = ImVec2(headerActionX - (headerActionSize.x + headerActionGap), headerActionY);
    g.closeButtonMin = ImVec2(headerActionX, headerActionY);
    g.actionButtonSize = headerActionSize;

    const float contentGapBelowHeader = 12.0f * uiScale;
    g.footerHeight = 34.0f * uiScale;
    const float footerGap = 8.0f * uiScale;
    g.hostMin = ImVec2(g.titleCardMin.x, g.titleCardMin.y + headerHeight + contentGapBelowHeader);
    g.hostMax = ImVec2(g.contentMax.x - 6.0f * uiScale, g.contentMax.y - g.footerHeight - footerGap);
    g.contentInnerMin = g.hostMin;
    g.contentInnerSize = ImVec2(ImMax(0.0f, g.hostMax.x - g.hostMin.x), ImMax(0.0f, g.hostMax.y - g.hostMin.y));
    return g;
}

inline void WindowShell(ImDrawList *draw, const ImVec2 &windowPos, const ImVec2 &windowSize, float uiScale)
{
    const float outerRounding = 12.0f * uiScale;
    const float outerFrameThickness = 14.0f * uiScale;
    const ImVec2 outerMin = windowPos;
    const ImVec2 outerMax(windowPos.x + windowSize.x, windowPos.y + windowSize.y);
    const ImVec2 innerSurfaceMin(windowPos.x + outerFrameThickness, windowPos.y + outerFrameThickness);
    const ImVec2 innerSurfaceMax(outerMax.x - outerFrameThickness, outerMax.y - outerFrameThickness);
    draw->AddRectFilled(outerMin, outerMax, IM_COL32(0, 0, 0, 128), outerRounding);
    draw->AddRectFilled(innerSurfaceMin, innerSurfaceMax, IM_COL32(0, 0, 0, 246), outerRounding - 4.0f);
    draw->AddRect(outerMin, outerMax, IM_COL32(0, 0, 0, 128), outerRounding, 0, 1.0f);
}

inline void HeaderTitle(ImDrawList *draw, const char *title, const ImVec2 &titleCardMin, const ImVec2 &titleCardSize, float uiScale)
{
    draw->AddRectFilled(titleCardMin, titleCardMin + titleCardSize, IM_COL32(0, 0, 0, 246), 11.0f * uiScale);
    ImFont *headerFont = F50 ? F50 : (font::inter_semibold ? font::inter_semibold : ImGui::GetFont());
    const float headerTextSize = (F50 ? 26.0f : headerFont->FontSize * 1.25f) * uiScale;
    const ImVec2 headerText = headerFont->CalcTextSizeA(headerTextSize, FLT_MAX, 0.0f, title);
    draw->AddText(headerFont, headerTextSize, ImVec2(titleCardMin.x + 18.0f * uiScale, titleCardMin.y + (titleCardSize.y - headerText.y) * 0.5f), IM_COL32(246, 240, 255, 255), title);
}

inline void SidebarBrand(ImDrawList *draw, const ImVec2 &sidebarMin, float sidebarWidth, float uiScale)
{
    ImFont *brandFont = F50 ? F50 : (font::inter_semibold ? font::inter_semibold : ImGui::GetFont());
    const float brandSize = 27.0f * uiScale;
    const float versionSize = 29.0f * uiScale;
    const char *brandAccent = "AST";
    const char *brandWhite = "RAL";
    const char *version = "V39";
    const ImVec2 brandAccentText = brandFont->CalcTextSizeA(brandSize, FLT_MAX, 0.0f, brandAccent);
    const ImVec2 brandWhiteText = brandFont->CalcTextSizeA(brandSize, FLT_MAX, 0.0f, brandWhite);
    const ImVec2 versionText = brandFont->CalcTextSizeA(versionSize, FLT_MAX, 0.0f, version);
    const float centerX = sidebarMin.x + sidebarWidth * 0.5f;
    const float brandX = centerX - (brandAccentText.x + brandWhiteText.x) * 0.5f;
    draw->AddText(brandFont, brandSize, ImVec2(brandX, sidebarMin.y + 30.0f * uiScale), Theme::GetAccentU32(), brandAccent);
    draw->AddText(brandFont, brandSize, ImVec2(brandX + brandAccentText.x, sidebarMin.y + 30.0f * uiScale), IM_COL32(255, 255, 255, 255), brandWhite);
    draw->AddText(brandFont, versionSize, ImVec2(centerX - versionText.x * 0.5f, sidebarMin.y + 64.0f * uiScale), IM_COL32(255, 255, 255, 255), version);
}

inline bool HeaderAction(
    ImDrawList *draw,
    const char *id,
    const char *icon,
    const char *label,
    const ImVec2 &p,
    const ImVec2 &size,
    ImU32 fill,
    ImU32 border,
    ImU32 textColor,
    float uiScale,
    ImFont *headerFont)
{
    ImGui::SetCursorScreenPos(p);
    ImGui::InvisibleButton(id, size);
    const bool hovered = ImGui::IsItemHovered();
    const bool held = ImGui::IsItemActive();
    const bool clicked = ImGui::IsItemClicked();
    ImU32 actualFill = fill;
    if (hovered) actualFill = IM_COL32(19, 19, 22, 255);
    if (held) actualFill = IM_COL32(28, 24, 34, 255);
    draw->AddRectFilled(p, p + size, actualFill, 7.0f * uiScale);
    draw->AddRect(p, p + size, border, 7.0f * uiScale, 0, 1.0f);
    ImFont *iconFont = F107 ? F107 : headerFont;
    ImFont *textFont = F50 ? F50 : (font::inter_semibold ? font::inter_semibold : ImGui::GetFont());
    const float iconSize = (F107 ? 14.0f : 12.0f) * uiScale;
    const float labelSize = (F50 ? 15.0f : textFont->FontSize * 0.86f) * uiScale;
    const ImVec2 iconText = iconFont->CalcTextSizeA(iconSize, FLT_MAX, 0.0f, icon);
    const ImVec2 labelText = textFont->CalcTextSizeA(labelSize, FLT_MAX, 0.0f, label);
    const float groupW = iconText.x + 9.0f * uiScale + labelText.x;
    const float x = p.x + (size.x - groupW) * 0.5f;
    draw->AddText(iconFont, iconSize, ImVec2(x, p.y + (size.y - iconText.y) * 0.5f), textColor, icon);
    draw->AddText(textFont, labelSize, ImVec2(x + iconText.x + 9.0f * uiScale, p.y + (size.y - labelText.y) * 0.5f), textColor, label);
    return clicked;
}

inline bool HeaderAction(
    ImDrawList *draw,
    const char *icon,
    const char *label,
    const ImVec2 &buttonMin,
    const ImVec2 &buttonSize,
    ImU32 fill,
    ImU32 border,
    ImU32 text,
    float uiScale,
    ImFont *fontFace)
{
    char id[64] = {};
    std::snprintf(id, sizeof(id), "header_%s", label ? label : "action");
    return HeaderAction(draw, id, icon, label, buttonMin, buttonSize, fill, border, text, uiScale, fontFace);
}

// The embedded font lacks several sidebar glyphs. Keep these shapes in menu units.
inline void DrawSidebarIcon(ImDrawList *draw, const SidebarItem &item, ImVec2 center, float scale, ImU32 ink)
{
    auto p = [&](float x, float y) { return center + ImVec2(x, y) * scale; };
    auto line = [&](float x, float y, float u, float v) {
        draw->AddLine(p(x, y), p(u, v), ink, 1.6f * scale);
    };
    switch (item.symbol) {
    case SidebarSymbol::Layers:
        for (int y : {-4, 0, 4}) {
            line(-8, y, 0, y + 4);
            line(0, y + 4, 8, y);
        }
        line(-8, -4, 0, -8);
        line(0, -8, 8, -4);
        break;
    case SidebarSymbol::Watch:
        draw->AddRect(p(-5, -5), p(5, 5), ink, 3 * scale, 0, 1.6f * scale);
        line(-3, -7, 3, -7);
        line(-3, 7, 3, 7);
        line(0, -3, 0, 0);
        line(0, 0, 2, 1);
        break;
    case SidebarSymbol::Camo:
        for (int y : {-7, 1})
            for (int x : {-7, 1})
                draw->AddRectFilled(p(x, y), p(x + 6, y + 6), ink, 1.5f * scale);
        break;
    case SidebarSymbol::Snowboard:
        draw->AddCircle(p(-4, 5), 3 * scale, ink, 16, 1.5f * scale);
        draw->AddCircle(p(4, -5), 3 * scale, ink, 16, 1.5f * scale);
        line(-6.4f, 3.2f, 1.6f, -6.8f);
        line(-1.6f, 6.8f, 6.4f, -3.2f);
        break;
    case SidebarSymbol::Font: {
        ImFont *font = F107 ? F107 : ImGui::GetFont();
        const float size = 17.f * scale;
        const ImVec2 extent = font->CalcTextSizeA(size, FLT_MAX, 0.f, item.icon);
        draw->AddText(font, size, center - extent * .5f, ink, item.icon);
        break;
    }
    }
}

inline bool SidebarButton(
    ImDrawList *draw,
    const char *id,
    const SidebarItem &item,
    const ImVec2 &buttonMin,
    const ImVec2 &buttonSize,
    bool active,
    float uiScale)
{
    ImGui::SetCursorScreenPos(buttonMin);
    ImGui::InvisibleButton(id, buttonSize);
    const bool hovered = ImGui::IsItemHovered();
    const bool clicked = ImGui::IsItemClicked();
    const ImVec2 buttonMax(buttonMin.x + buttonSize.x, buttonMin.y + buttonSize.y);
    if (active || hovered) {
        draw->AddRectFilled(buttonMin, buttonMax, active ? Theme::GetAccentU32(0.95f) : IM_COL32(28, 22, 38, 170), 9.0f * uiScale);
    }
    const ImU32 ink = active ? IM_COL32_WHITE : IM_COL32(208, 196, 230, 235);
    const ImVec2 center(buttonMin.x + 21.f * uiScale, buttonMin.y + buttonSize.y * .5f);
    DrawSidebarIcon(draw, item, center, uiScale, ink);
    ImFont *labelFont = font::inter_semibold ? font::inter_semibold : ImGui::GetFont();
    const float labelSize = labelFont->FontSize * 0.86f * uiScale;
    const char *label = item.label;
    const ImVec2 labelText = labelFont->CalcTextSizeA(labelSize, FLT_MAX, 0.0f, label);
    draw->AddText(labelFont, labelSize, ImVec2(buttonMin.x + 42.0f * uiScale, buttonMin.y + (buttonSize.y - labelText.y) * 0.5f), active ? IM_COL32(255, 255, 255, 255) : IM_COL32(198, 180, 226, 230), label);
    return clicked;
}

inline void SidebarNavigation(ImDrawList *draw, ImVec2 minPos, ImVec2 maxPos,
                              float scale, int &page, bool &expanded)
{
    constexpr int firstSkin = 5, lastSkin = 11;
    constexpr SidebarItem group{"", "Skins", SidebarSymbol::Layers};
    const int rows = SidebarItemCount() - (lastSkin - firstSkin) +
                     (expanded ? lastSkin - firstSkin + 1 : 0);
    const float gap = (expanded ? 3.f : 8.f) * scale;
    float y = minPos.y + 116.f * scale;
    const float bottom = maxPos.y - 126.f * scale; // eight units above the status card
    const float height = ImMin(39.f * scale, (bottom - y - (rows - 1) * gap) / rows);
    const float inset = 12.f * scale;
    bool toggle = false;
    auto button = [&](const SidebarItem &item, int id, bool nested, bool active) {
        const float x = minPos.x + inset + (nested ? 12.f * scale : 0.f);
        const ImVec2 size(maxPos.x - inset - x, height);
        ImGui::PushID(id);
        const bool clicked = SidebarButton(draw, "##nav", item, ImVec2(x, y), size, active, scale);
        ImGui::PopID();
        y += height + gap;
        return clicked;
    };
    for (int id = 1; id <= SidebarItemCount(); ++id) {
        if (id == firstSkin) {
            const ImVec2 tip(maxPos.x - inset - 16.f * scale, y + height * .5f);
            toggle = button(group, 0, false, !expanded && page >= firstSkin && page <= lastSkin);
            const float d = 4.f * scale;
            const float sign = expanded ? -1.f : 1.f;
            for (float side : {-1.f, 1.f})
                draw->AddLine(tip + ImVec2(side*d, -sign*d*.5f), tip + ImVec2(0, sign*d*.5f),
                              IM_COL32_WHITE, 1.6f * scale);
        }
        const bool nested = id >= firstSkin && id <= lastSkin;
        if (nested && !expanded) continue;
        if (button(kSidebarItems[id-1], id, nested, page == id)) page = id;
    }
    // Change the visible row count only after the current layout is complete.
    if (toggle) expanded = !expanded;
}

inline void SidebarStatus(ImDrawList *draw, const ImVec2 &sidebarMin, const ImVec2 &sidebarMax, float uiScale)
{
    const ImVec2 statusMin(sidebarMin.x + 12.0f * uiScale, sidebarMax.y - 118.0f * uiScale);
    const ImVec2 statusMax(sidebarMax.x - 12.0f * uiScale, sidebarMax.y - 16.0f * uiScale);
    draw->AddRectFilled(statusMin, statusMax, IM_COL32(0x11, 0x11, 0x11, 250), 7.0f * uiScale);
    draw->AddRect(statusMin, statusMax, IM_COL32(0x20, 0x21, 0x23, 255), 7.0f * uiScale, 0, 1.0f);
    draw->AddCircleFilled(ImVec2(statusMin.x + 20.0f * uiScale, statusMin.y + 25.0f * uiScale), 6.0f * uiScale, IM_COL32(78, 230, 83, 255), 16);
    ImFont *statusFont = font::inter_semibold ? font::inter_semibold : ImGui::GetFont();
    draw->AddText(statusFont, statusFont->FontSize * 0.76f * uiScale, ImVec2(statusMin.x + 32.0f * uiScale, statusMin.y + 15.0f * uiScale), IM_COL32(78, 230, 83, 255), "STATUS");
    draw->AddText(statusFont, statusFont->FontSize * 0.72f * uiScale, ImVec2(statusMin.x + 14.0f * uiScale, statusMin.y + 45.0f * uiScale), IM_COL32(78, 230, 83, 255), "Undetected");
    draw->AddText(statusFont, statusFont->FontSize * 0.72f * uiScale, ImVec2(statusMin.x + 14.0f * uiScale, statusMin.y + 68.0f * uiScale), IM_COL32(190, 190, 200, 235), "Last Update: Today");
}

inline void Card(const char *icon, const char *label, const char *value, const char *hint, ImU32 color)
{
    ImDrawList *draw = ImGui::GetWindowDrawList();
    const ImVec2 p = ImGui::GetCursorScreenPos();
    const float w = ImGui::GetContentRegionAvail().x;
    ImFont *iconFont = F107 ? F107 : ImGui::GetFont();
    ImFont *textFont = font::inter_semibold ? font::inter_semibold : ImGui::GetFont();
    const ImVec2 circle(p.x + 45.0f, p.y + 42.0f);
    draw->AddCircleFilled(circle, 30.0f, ImAlphaBlendColors(IM_COL32(20, 20, 26, 255), color & IM_COL32(255, 255, 255, 130)), 36);
    const float iconSize = F107 ? 24.0f : 20.0f;
    const ImVec2 iconText = iconFont->CalcTextSizeA(iconSize, FLT_MAX, 0.0f, icon);
    draw->AddText(iconFont, iconSize, circle - iconText * 0.5f, IM_COL32(235, 235, 242, 255), icon);
    draw->AddText(textFont, textFont->FontSize * 0.92f, ImVec2(p.x + 88.0f, p.y + 20.0f), IM_COL32(235, 235, 242, 255), label);
    draw->AddText(textFont, textFont->FontSize * 0.90f, ImVec2(p.x + 88.0f, p.y + 47.0f), Theme::GetAccentTintU32(1.0f, 0.95f), value);
    draw->AddText(textFont, textFont->FontSize * 0.78f, ImVec2(p.x + 88.0f, p.y + 72.0f), IM_COL32(172, 176, 188, 245), hint);
    ImGui::Dummy(ImVec2(w, 105.0f));
}

inline void Info(const char *label, const char *value, ImU32 valueColor = 0, const char *icon = nullptr)
{
    ImDrawList *draw = ImGui::GetWindowDrawList();
    const ImVec2 p = ImGui::GetCursorScreenPos();
    const float w = ImGui::GetContentRegionAvail().x;
    ImFont *iconFont = F107 ? F107 : ImGui::GetFont();
    ImFont *textFont = font::inter_semibold ? font::inter_semibold : ImGui::GetFont();
    const float rowH = 26.0f;
    if (icon && icon[0]) {
        draw->AddText(iconFont, F107 ? 12.0f : 10.0f, ImVec2(p.x + 4.0f, p.y + 5.0f), Theme::GetAccentTintU32(0.9f, 0.8f), icon);
    }
    draw->AddText(textFont, textFont->FontSize * 0.82f, ImVec2(p.x + 24.0f, p.y + 5.0f), IM_COL32(178, 181, 194, 245), label);
    const ImU32 actualValueColor = valueColor ? valueColor : IM_COL32(210, 217, 232, 255);
    const ImVec2 valueSize = textFont->CalcTextSizeA(textFont->FontSize * 0.82f, FLT_MAX, 0.0f, value);
    draw->AddText(textFont, textFont->FontSize * 0.82f, ImVec2(p.x + w - valueSize.x - 8.0f, p.y + 5.0f), actualValueColor, value);
    ImGui::Dummy(ImVec2(w, rowH));
}

inline void Accent()
{
    ImDrawList *draw = ImGui::GetWindowDrawList();
    const ImVec2 p = ImGui::GetCursorScreenPos();
    const float w = ImGui::GetContentRegionAvail().x;
    const ImVec2 size(w, 43.0f);
    ImGui::InvisibleButton("##accent_color_row", size);
    if (ImGui::IsItemClicked()) {
        Theme::g_menuHue += 0.08f;
        if (Theme::g_menuHue > 1.0f) Theme::g_menuHue -= 1.0f;
        Theme::ApplyAccentFromHue();
    }
    ImFont *iconFont = F107 ? F107 : ImGui::GetFont();
    ImFont *textFont = font::inter_semibold ? font::inter_semibold : ImGui::GetFont();
    draw->AddText(iconFont, F107 ? 14.0f : 12.0f, ImVec2(p.x + 8.0f, p.y + 12.0f), IM_COL32(205, 210, 224, 245), ICON_FA_CIRCLE_NOTCH);
    draw->AddText(textFont, textFont->FontSize * 0.82f, ImVec2(p.x + 40.0f, p.y + 7.0f), IM_COL32(232, 233, 240, 255), "Accent Color");
    draw->AddText(textFont, textFont->FontSize * 0.72f, ImVec2(p.x + 40.0f, p.y + 24.0f), IM_COL32(150, 154, 168, 245), "Choose your menu accent");
    const ImVec2 swatchMin(p.x + w - 84.0f, p.y + 6.0f);
    draw->AddRectFilled(swatchMin, swatchMin + ImVec2(40.0f, 31.0f), Theme::GetAccentU32(), 4.0f);
    draw->AddText(iconFont, F107 ? 14.0f : 12.0f, ImVec2(p.x + w - 33.0f, p.y + 13.0f), Theme::GetAccentTintU32(1.0f, 1.0f), ICON_FA_CHEVRON_DOWN);
}

inline bool ResetGuest(bool *)
{
    ImDrawList *draw = ImGui::GetWindowDrawList();
    const ImVec2 p = ImGui::GetCursorScreenPos();
    const float w = ImGui::GetContentRegionAvail().x;
    const ImVec2 rowSize(w, 43.0f);
    const ImVec2 buttonSize(84.0f, 34.0f);
    const ImVec2 buttonMin(p.x + w - buttonSize.x - 8.0f, p.y + (rowSize.y - buttonSize.y) * 0.5f);
    const ImVec2 buttonMax = buttonMin + buttonSize;

    ImGui::InvisibleButton("##reset_guest_row", rowSize);
    const bool rowHovered = ImGui::IsItemHovered();
    ImGui::SetCursorScreenPos(buttonMin);
    ImGui::InvisibleButton("##reset_guest_button", buttonSize);
    const bool hovered = ImGui::IsItemHovered();
    const bool held = ImGui::IsItemActive();
    const bool clicked = ImGui::IsItemClicked();

    ImFont *iconFont = F107 ? F107 : ImGui::GetFont();
    ImFont *textFont = font::inter_semibold ? font::inter_semibold : ImGui::GetFont();
    const ImU32 labelColor = rowHovered ? IM_COL32(245, 246, 252, 255) : IM_COL32(232, 233, 240, 255);
    const ImU32 hintColor = IM_COL32(150, 154, 168, 245);
    const ImU32 red = held ? IM_COL32(255, 88, 104, 255) : hovered ? IM_COL32(255, 70, 86, 255) : IM_COL32(255, 45, 64, 255);

    draw->AddText(iconFont, F107 ? 14.0f : 12.0f, ImVec2(p.x + 8.0f, p.y + 12.0f), IM_COL32(205, 210, 224, 245), ICON_FA_CIRCLE_NOTCH);
    draw->AddText(textFont, textFont->FontSize * 0.82f, ImVec2(p.x + 40.0f, p.y + 7.0f), labelColor, "Reset Guest");
    draw->AddText(textFont, textFont->FontSize * 0.72f, ImVec2(p.x + 40.0f, p.y + 24.0f), hintColor, "Reset guest data and settings");
    draw->AddRectFilled(buttonMin, buttonMax, hovered ? IM_COL32(34, 18, 24, 230) : IM_COL32(13, 14, 19, 230), 5.0f);
    draw->AddRect(buttonMin, buttonMax, red, 5.0f, 0, 1.7f);

    const char *text = "RESET";
    const float textSize = textFont->FontSize * 0.74f;
    const ImVec2 ts = textFont->CalcTextSizeA(textSize, FLT_MAX, 0.0f, text);
    draw->AddText(textFont, textSize, buttonMin + ImVec2((buttonSize.x - ts.x) * 0.5f, (buttonSize.y - ts.y) * 0.5f), red, text);
    return clicked;
}

inline void VisualPreview(bool box, bool skeleton, bool health, bool name, bool distance)
{
    ImDrawList *draw = ImGui::GetWindowDrawList();
    const ImVec2 p = ImGui::GetCursorScreenPos();
    const ImVec2 size = ImGui::GetContentRegionAvail();
    const ImVec2 max = p + size;
    draw->AddRectFilled(p, max, IM_COL32(18, 20, 25, 225), 4.0f);
    for (float x = p.x; x < max.x; x += 18.0f) draw->AddLine(ImVec2(x, p.y), ImVec2(x, max.y), IM_COL32(255, 255, 255, 12));
    for (float y = p.y; y < max.y; y += 18.0f) draw->AddLine(ImVec2(p.x, y), ImVec2(max.x, y), IM_COL32(255, 255, 255, 12));

    const float topPad = 10.0f;
    const float bottomPad = 10.0f;
    const float labelH = 22.0f;
    const float labelGap = 7.0f;
    const float availableH = ImMax(40.0f, size.y - topPad - bottomPad - labelH * 2.0f - labelGap * 2.0f);
    const float bodyH = ImMin(availableH, size.x * 0.42f);
    const float bodyW = bodyH * 0.58f;
    const float groupH = labelH * 2.0f + labelGap * 2.0f + bodyH;
    const float groupTop = p.y + ImMax(topPad, (size.y - groupH) * 0.5f);
    const ImVec2 center((p.x + max.x) * 0.5f, groupTop + labelH + labelGap + bodyH * 0.5f);
    const ImVec2 boxMin(center.x - bodyW * 0.5f, center.y - bodyH * 0.5f);
    const ImVec2 boxMax(center.x + bodyW * 0.5f, center.y + bodyH * 0.5f);

    if (name) {
        const char *text = "NAME";
        const ImVec2 ts = ImGui::CalcTextSize(text);
        const float labelW = ImMax(bodyW + 28.0f, ts.x + 28.0f);
        const ImVec2 labelMin(center.x - labelW * 0.5f, groupTop);
        draw->AddRectFilled(labelMin, labelMin + ImVec2(labelW, labelH), IM_COL32(0, 0, 0, 220), 2.0f);
        draw->AddText(ImVec2(center.x - ts.x * 0.5f, labelMin.y + (labelH - ts.y) * 0.5f), Theme::GetAccentTintU32(1.0f, 0.92f), text);
    }
    if (box) draw->AddRect(boxMin, boxMax, Theme::GetAccentTintU32(1.0f, 0.72f), 2.0f, 0, 2.5f);
    if (skeleton) {
        const float line = ImMax(1.5f, bodyH * 0.024f);
        draw->AddCircle(center - ImVec2(0.0f, bodyH * 0.30f), bodyH * 0.105f, IM_COL32(180, 155, 225, 235), 24, line);
        draw->AddLine(center - ImVec2(0.0f, bodyH * 0.18f), center + ImVec2(0.0f, bodyH * 0.16f), IM_COL32(180, 155, 225, 235), line);
        draw->AddLine(center - ImVec2(0.0f, bodyH * 0.02f), center - ImVec2(bodyW * 0.36f, bodyH * 0.12f), IM_COL32(180, 155, 225, 235), line);
        draw->AddLine(center - ImVec2(0.0f, bodyH * 0.02f), center + ImVec2(bodyW * 0.36f, -bodyH * 0.12f), IM_COL32(180, 155, 225, 235), line);
        draw->AddLine(center + ImVec2(0.0f, bodyH * 0.16f), center + ImVec2(-bodyW * 0.32f, bodyH * 0.42f), IM_COL32(180, 155, 225, 235), line);
        draw->AddLine(center + ImVec2(0.0f, bodyH * 0.16f), center + ImVec2(bodyW * 0.32f, bodyH * 0.42f), IM_COL32(180, 155, 225, 235), line);
    }
    if (health) draw->AddRectFilled(ImVec2(boxMin.x - 18.0f, boxMin.y), ImVec2(boxMin.x - 13.0f, boxMax.y), IM_COL32(43, 214, 140, 255), 2.0f);
    if (distance) {
        const char *text = "DISTANCE";
        const ImVec2 ts = ImGui::CalcTextSize(text);
        const float labelW = ImMax(bodyW * 0.82f, ts.x + 22.0f);
        const ImVec2 labelMin(center.x - labelW * 0.5f, boxMax.y + labelGap);
        draw->AddRectFilled(labelMin, labelMin + ImVec2(labelW, labelH), IM_COL32(0, 0, 0, 220), 2.0f);
        draw->AddText(ImVec2(center.x - ts.x * 0.5f, labelMin.y + (labelH - ts.y) * 0.5f), Theme::GetAccentTintU32(1.0f, 0.92f), text);
    }
    ImGui::Dummy(size);
}

inline void Footer(ImDrawList *draw, const ImVec2 &contentMin, const ImVec2 &contentMax, float footerHeight, float uiScale)
{
    const ImVec2 footerMin(contentMin.x + 6.0f * uiScale, contentMax.y - footerHeight);
    const ImVec2 footerMax(contentMax.x - 6.0f * uiScale, contentMax.y);
    draw->AddRectFilled(footerMin, footerMax, IM_COL32(0, 0, 0, 246), 8.0f * uiScale);
    ImFont *footerIconFont = F107 ? F107 : ImGui::GetFont();
    ImFont *footerFont = font::inter_semibold ? font::inter_semibold : ImGui::GetFont();
    const float footerIconSize = (F107 ? 15.0f : 13.0f) * uiScale;
    const float footerTextSize = footerFont->FontSize * 0.88f * uiScale;
    const std::string expiryText = "Expiry: " + ExpiryLabel();
    draw->AddText(footerIconFont, footerIconSize, ImVec2(footerMin.x + 16.0f * uiScale, footerMin.y + 9.0f * uiScale), IM_COL32(185, 186, 192, 255), ICON_FA_CLOCK);
    draw->AddText(footerFont, footerTextSize, ImVec2(footerMin.x + 38.0f * uiScale, footerMin.y + 8.0f * uiScale), IM_COL32(185, 186, 192, 255), expiryText.c_str());
    std::time_t now = std::time(nullptr);
    std::tm localTime{};
    localtime_r(&now, &localTime);
    char timeBuffer[64] = {};
    std::strftime(timeBuffer, sizeof(timeBuffer), "Time: %I:%M:%S %p", &localTime);
    ImVec2 timeSize = footerFont->CalcTextSizeA(footerTextSize, FLT_MAX, 0.0f, timeBuffer);
    const float timeX = footerMax.x - timeSize.x - 20.0f * uiScale;
    draw->AddText(footerIconFont, footerIconSize, ImVec2(timeX - 24.0f * uiScale, footerMin.y + 9.0f * uiScale), IM_COL32(185, 186, 192, 255), ICON_FA_CLOCK);
    draw->AddText(footerFont, footerTextSize, ImVec2(timeX, footerMin.y + 8.0f * uiScale), IM_COL32(185, 186, 192, 255), timeBuffer);
}

struct HomeLayout {
    float gap;
    float cardH;
    float cardW;
    float middleH;
    float colW;
    float bottomH;
    ImVec2 cardSize;
    ImVec2 middleSize;
    ImVec2 bottomSize;
    ImVec2 versionPos;
    ImVec2 buildPos;
    ImVec2 licensePos;
    ImVec2 quickPos;
    ImVec2 systemPos;
    ImVec2 developerPos;
    ImVec2 gamePos;
};

inline HomeLayout HomeGrid(const ImVec2 &contentRegion, float uiScale)
{
    HomeLayout layout{};
    layout.gap = 12.0f * uiScale;
    layout.cardH = 150.0f * uiScale;
    layout.cardW = ImMax(1.0f, (contentRegion.x - layout.gap * 2.0f) / 3.0f);
    layout.middleH = 242.0f * uiScale;
    layout.colW = ImMax(1.0f, (contentRegion.x - layout.gap) * 0.5f);
    layout.bottomH = ImMax(146.0f * uiScale, contentRegion.y - layout.cardH - layout.middleH - layout.gap * 2.0f - 4.0f * uiScale);
    layout.cardSize = ImVec2(layout.cardW, layout.cardH);
    layout.middleSize = ImVec2(layout.colW, layout.middleH);
    layout.bottomSize = ImVec2(layout.colW, layout.bottomH);
    layout.versionPos = ImGui::GetCursorScreenPos();
    layout.buildPos = ImVec2(layout.versionPos.x + layout.cardW + layout.gap, layout.versionPos.y);
    layout.licensePos = ImVec2(layout.versionPos.x + (layout.cardW + layout.gap) * 2.0f, layout.versionPos.y);
    layout.quickPos = ImVec2(layout.versionPos.x, layout.versionPos.y + layout.cardH + layout.gap);
    layout.systemPos = ImVec2(layout.quickPos.x + layout.colW + layout.gap, layout.quickPos.y);
    layout.developerPos = ImVec2(layout.quickPos.x, layout.quickPos.y + layout.middleH + layout.gap);
    layout.gamePos = ImVec2(layout.developerPos.x + layout.colW + layout.gap, layout.developerPos.y);
    return layout;
}

struct TwoColumnLayout {
    ImVec2 start;
    ImVec2 left;
    ImVec2 right;
    ImVec2 size;
};

inline TwoColumnLayout TwoColumns(float childWidth, float childHeight, float columnGap)
{
    TwoColumnLayout layout{};
    layout.start = ImGui::GetCursorScreenPos();
    layout.left = layout.start;
    layout.right = ImVec2(layout.start.x + childWidth + columnGap, layout.start.y);
    layout.size = ImVec2(childWidth, childHeight);
    return layout;
}

struct VisualLayout : TwoColumnLayout {
    float adjustableH;
    float previewH;
    ImVec2 adjustablePos;
    ImVec2 previewPos;
};

inline VisualLayout VisualGrid(float childWidth, float childHeight, float columnGap, float uiScale)
{
    VisualLayout layout{};
    const TwoColumnLayout base = TwoColumns(childWidth, childHeight, columnGap);
    layout.start = base.start;
    layout.left = base.left;
    layout.right = base.right;
    layout.size = base.size;
    layout.adjustableH = ImMin(300.0f * uiScale, ImMax(180.0f * uiScale, childHeight * 0.56f));
    layout.previewH = ImMax(110.0f * uiScale, childHeight - layout.adjustableH - columnGap);
    layout.adjustablePos = layout.right;
    layout.previewPos = ImVec2(layout.right.x, layout.right.y + layout.adjustableH + columnGap);
    return layout;
}

struct MemoryLayout : TwoColumnLayout {
    float battleH;
    float sliderH;
    ImVec2 battlePos;
    ImVec2 sliderPos;
};

inline MemoryLayout MemoryGrid(float childWidth, float childHeight, float columnGap)
{
    MemoryLayout layout{};
    const TwoColumnLayout base = TwoColumns(childWidth, childHeight, columnGap);
    layout.start = base.start;
    layout.left = base.left;
    layout.right = base.right;
    layout.size = base.size;
    layout.battleH = 218.0f;
    layout.sliderH = ImMax(150.0f, childHeight - layout.battleH - columnGap);
    layout.battlePos = layout.right;
    layout.sliderPos = ImVec2(layout.right.x, layout.right.y + layout.battleH + columnGap);
    return layout;
}

struct MiscLayout {
    float gap;
    float leftW;
    float rightW;
    float height;
    ImVec2 leftPos;
    ImVec2 rightPos;
};

inline MiscLayout MiscGrid(const ImVec2 &contentRegion, float childHeight, float uiScale)
{
    MiscLayout layout{};
    layout.gap = 8.0f * uiScale;
    layout.leftW = ImMax(310.0f * uiScale, contentRegion.x * 0.49f);
    layout.rightW = ImMax(260.0f * uiScale, contentRegion.x - layout.leftW - layout.gap);
    layout.height = childHeight;
    layout.leftPos = ImGui::GetCursorScreenPos();
    layout.rightPos = ImVec2(layout.leftPos.x + layout.leftW + layout.gap, layout.leftPos.y);
    return layout;
}

struct RuntimeInfo {
    char resolution[64];
    std::string package;
    std::string os;
    std::string device;
    std::string memory;
};

inline RuntimeInfo CollectRuntimeInfo(const ImVec2 &displaySize)
{
    RuntimeInfo info{};
    std::snprintf(info.resolution, sizeof(info.resolution), "%.0f x %.0f", displaySize.x, displaySize.y);
    info.package = PackageName();
    info.os = OsVersion();
    info.device = DeviceName();
    info.memory = MemoryUsage();
    return info;
}

inline float MiscFilterWidth(float uiScale)
{
    return (ImGui::GetContentRegionAvail().x - 24.0f * uiScale) / 4.0f;
}

inline float PriceHeader(float uiScale)
{
    ImDrawList *draw = ImGui::GetWindowDrawList();
    const ImVec2 pos = ImGui::GetCursorScreenPos();
    const float width = ImGui::GetContentRegionAvail().x;
    draw->AddText(ImVec2(pos.x + 12.0f * uiScale, pos.y), IM_COL32(130, 135, 153, 245), "PLAN");
    draw->AddText(ImVec2(pos.x + width * 0.34f, pos.y), IM_COL32(130, 135, 153, 245), "LOCAL");
    draw->AddText(ImVec2(pos.x + width * 0.64f, pos.y), IM_COL32(130, 135, 153, 245), "FOREIGN");
    ImGui::Dummy(ImVec2(width, 22.0f * uiScale));
    return width;
}

inline bool MiscFilterPill(const char *id, const char *icon, const char *label, bool active, const ImVec2 &size, ImU32 color, float uiScale)
{
    ImVec2 p = ImGui::GetCursorScreenPos();
    ImGui::InvisibleButton(id, size);
    const bool clicked = ImGui::IsItemClicked();
    const bool hovered = ImGui::IsItemHovered();
    ImDrawList *dl = ImGui::GetWindowDrawList();
    const ImVec2 max(p.x + size.x, p.y + size.y);
    dl->AddRectFilled(p, max, active ? Theme::GetAccentTintU32(0.62f, 0.95f) : IM_COL32(12, 14, 19, hovered ? 245 : 225), 5.0f * uiScale);
    dl->AddRect(p, max, active ? Theme::GetAccentTintU32(0.95f, 0.40f) : IM_COL32(255, 255, 255, 22), 5.0f * uiScale);
    ImFont *iconFont = F107 ? F107 : ImGui::GetFont();
    const float iconSize = ImGui::GetFontSize() * 0.82f * uiScale;
    const float textSize = ImGui::GetFontSize() * 0.78f * uiScale;
    ImVec2 is = iconFont->CalcTextSizeA(iconSize, FLT_MAX, 0.0f, icon);
    ImVec2 ts = ImGui::GetFont()->CalcTextSizeA(textSize, FLT_MAX, 0.0f, label);
    const float x = p.x + (size.x - is.x - 8.0f * uiScale - ts.x) * 0.5f;
    if (icon && icon[0]) dl->AddText(iconFont, iconSize, ImVec2(x, p.y + (size.y - is.y) * 0.5f), active ? IM_COL32(255, 255, 255, 255) : color, icon);
    dl->AddText(ImGui::GetFont(), textSize, ImVec2(x + is.x + 8.0f * uiScale, p.y + (size.y - ts.y) * 0.5f), active ? IM_COL32(255, 255, 255, 255) : IM_COL32(210, 213, 224, 235), label);
    return clicked;
}

inline void MiscFeedItem(const char *kind, const char *body, const char *date, const char *icon, ImU32 color, float uiScale)
{
    ImVec2 p = ImGui::GetCursorScreenPos();
    const float w = ImGui::GetContentRegionAvail().x;
    const float h = 76.0f * uiScale;
    ImDrawList *dl = ImGui::GetWindowDrawList();
    dl->AddRectFilled(p, ImVec2(p.x + w, p.y + h), IM_COL32(15, 16, 22, 210), 7.0f * uiScale);
    dl->AddRect(p, ImVec2(p.x + w, p.y + h), IM_COL32(65, 67, 78, 220), 7.0f * uiScale, 0, 1.6f);
    dl->AddCircleFilled(ImVec2(p.x + 28.0f * uiScale, p.y + 28.0f * uiScale), 13.0f * uiScale, IM_COL32(42, 34, 56, 210));
    ImFont *iconFont = F107 ? F107 : ImGui::GetFont();
    dl->AddText(iconFont, ImGui::GetFontSize() * 0.95f * uiScale, ImVec2(p.x + 23.0f * uiScale, p.y + 21.0f * uiScale), color, icon);
    dl->AddText(ImGui::GetFont(), ImGui::GetFontSize() * 0.84f * uiScale, ImVec2(p.x + 52.0f * uiScale, p.y + 14.0f * uiScale), color, kind);
    ImVec2 ds = ImGui::CalcTextSize(date);
    dl->AddText(ImVec2(p.x + w - ds.x - 12.0f * uiScale, p.y + 14.0f * uiScale), Theme::GetAccentU32(0.92f), date);
    dl->AddText(ImGui::GetFont(), ImGui::GetFontSize() * 0.88f * uiScale, ImVec2(p.x + 52.0f * uiScale, p.y + 36.0f * uiScale), IM_COL32(204, 209, 229, 242), body, nullptr, ImMax(120.0f, w - 70.0f * uiScale));
    ImGui::SetCursorScreenPos(ImVec2(p.x, p.y + h + 8.0f * uiScale));
}

inline void PriceRow(const char *plan, const char *peso, const char *price, float uiScale)
{
    ImVec2 p = ImGui::GetCursorScreenPos();
    const float w = ImGui::GetContentRegionAvail().x;
    const float h = 35.0f * uiScale;
    ImDrawList *dl = ImGui::GetWindowDrawList();
    dl->AddRectFilled(p, ImVec2(p.x + w, p.y + h), IM_COL32(20, 21, 27, 228), 7.0f * uiScale);
    dl->AddRect(p, ImVec2(p.x + w, p.y + h), IM_COL32(68, 70, 82, 225), 7.0f * uiScale, 0, 1.6f);
    dl->AddText(ImVec2(p.x + 12.0f * uiScale, p.y + 10.0f * uiScale), IM_COL32(220, 224, 238, 245), plan);
    dl->AddText(ImVec2(p.x + w * 0.34f, p.y + 10.0f * uiScale), IM_COL32(191, 196, 214, 245), peso);
    dl->AddText(ImVec2(p.x + w * 0.64f, p.y + 10.0f * uiScale), IM_COL32(220, 224, 238, 245), price);
    const ImVec2 cartMin(p.x + w - 34.0f * uiScale, p.y + 5.0f * uiScale);
    const ImVec2 cartMax(p.x + w - 8.0f * uiScale, p.y + h - 5.0f * uiScale);
    dl->AddRectFilled(cartMin, cartMax, Theme::GetAccentTintU32(0.45f, 0.72f), 6.0f * uiScale);
    dl->AddRect(cartMin, cartMax, Theme::GetAccentTintU32(0.90f, 0.95f), 6.0f * uiScale, 0, 1.0f);
    ImFont *cartFont = F107 ? F107 : ImGui::GetFont();
    const char *cartGlyph = F107 ? ICON_FA_SHOPPING_CART : "$";
    const float cartSize = (F107 ? 13.0f : 12.0f) * uiScale;
    const ImVec2 cartText = cartFont->CalcTextSizeA(cartSize, FLT_MAX, 0.0f, cartGlyph);
    dl->AddText(cartFont, cartSize, ImVec2(cartMin.x + (cartMax.x - cartMin.x - cartText.x) * 0.5f, cartMin.y + (cartMax.y - cartMin.y - cartText.y) * 0.5f), IM_COL32(244, 239, 255, 255), cartGlyph);
    ImGui::SetCursorScreenPos(ImVec2(p.x, p.y + h + 8.0f * uiScale));
}
