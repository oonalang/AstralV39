#include "Includes/Logger.h"
#include "Includes/Macros.h"
#include "Includes/obfuscate.h"
#include "Includes/Utils.h"
#include "Includes/AhookGate.h"
#include "Includes/StreamHide.h"
#include "ImGui/Call_ImGui.h"
#include "IL2CppSDKGenerator/BasicStructs/Call_BasicStructs.h"
#include "IL2CppSDKGenerator/IL2Cpp/Call_IL2Cpp.h"
#include "Hacks/Hacks.h"
#include "IL2CppSDKGenerator/KittyMemory/MemoryPatch.h"

#include <sys/stat.h>
#include <dirent.h>
#include <unistd.h>
#include <dlfcn.h>
#include <libgen.h>
#include <limits.h>
#include <string>
#include <functional>
#include <cstring>
#include <cfloat>
#include <memory>
#include <mutex>
#include <jni.h>
#include <pthread.h>
#include <stdio.h>
#include <iostream>
#include <fstream>
#include <sstream>
#include <chrono>
#include <ctime>
#include <thread>
#include <cmath>
#include <algorithm>

#include "ctorHook/ConstructorHook.hpp"
#include "Skin/KillIcon.h"
#include "Skin/KillDecorations.h"
#include "MythicAttachmentSystem.h"
#include "ctorHook/ctorOffset.h"
#include "BlueprintEquipment.h"
#include "Trigger/NativeProfile.h"
#include "Trigger/TriggerRuntime.h"
#include "Trigger/TriggerOverlay.h"
#include "System/Hooks/SlideFatigue.h"
#include "System/Hooks/Pickup.h"
#include "System/Hooks/Hitbox.h"
#include "Skin/Camo.h"
class _BOOL4;
class _BOOL8;
class _WORD;
class _DWORD;
class _QWORD;

#define CREATE_COLOR(r, g, b, a) new float[4] {(float)(r) / 255.0f, (float)(g) / 255.0f, (float)(b) / 255.0f, (float)(a) / 255.0f}
bool ClearDisplay = true;
bool SnowB = false;
float SnowBsize = 0.0f;
bool isSpeedHackEnabled = false;
float speedHackMultiplier = 1.0f;
bool isJumpAdjustmentEnabled = false;
float jumpHeightMultiplier = 1.0f;
bool RedWallhackShow = false;
char logintext[4096];
float menu[4] = {0x88 / 255.0f, 0x5B / 255.0f, 0xCE / 255.0f, 1.0f};

float g_LastLogoOpacity = 1.0f;
float g_LastLogoSize = 1.0f;

#define _BYTE uint8_t
#define _WORD  uint8_t
#define _DWORD uint64_t
#define _QWORD uint64_t
#define _BOOL4 uint8_t

#include <fstream>
using namespace std;

#include <Substrate/SubstrateHook.h>
#include <Substrate/CydiaSubstrate.h>

#include "Includes/Includes.h"
#include "ImGui/imgui_core.h"

ImFont* F50 = nullptr;
ImFont* F107 = nullptr;
ImFont* SOCIAL = nullptr;
ImFont* Bold = nullptr;
JavaVM* jvm = nullptr;
JavaVM* VM = nullptr;

namespace font {
    ImFont* inter_semibold = nullptr;
    ImFont* icomoon_page = nullptr;
}

static int g_GlWidth, g_GlHeight;
static bool g_App = false;
static constexpr int kEglWidthAttribute = 0x3057;
static constexpr int kEglHeightAttribute = 0x3056;

static void RequestTriggerInitialization();

static void RequestNativeFeatureInit()
{
    static std::atomic<bool> running{false};
    if (!m_unity || running.exchange(true, std::memory_order_acq_rel)) return;
    std::thread([] {
        const uintptr_t base = static_cast<std::uintptr_t>(m_unity);
        const auto install = [](void* address, void* replacement, void** original) {
            hook(address, replacement, original);
        };
        for (unsigned attempt = 0; attempt < 80; ++attempt) {
            slide_fatigue::Install(base, install);
            pickup::Install(base, install);
            if (hitbox::Read().enabled) hitbox::Install(base, install);
            if (slide_fatigue::available.load() && pickup::available.load() &&
                (!hitbox::Read().enabled || hitbox::available.load() ||
                 !hitbox::NeedsProbe()))
                break;
            std::this_thread::sleep_for(std::chrono::milliseconds(250));
        }
        running.store(false, std::memory_order_release);
    }).detach();
}

static void RequestTriggerInitialization()
{
    static std::atomic<bool> running{false};
    if (!m_unity || running.exchange(true, std::memory_order_acq_rel)) return;
    std::thread([] {
        const uintptr_t base = static_cast<std::uintptr_t>(m_unity);
        for (unsigned attempt = 0; attempt < 40; ++attempt) {
            if (PhantomTrigger::InitializeNativeTrigger(base)) break;
            std::this_thread::sleep_for(std::chrono::milliseconds(250));
        }
        running.store(false, std::memory_order_release);
    }).detach();
}

struct My_Patches
{
    MemoryPatch A1;
    MemoryPatch NoCrouch;
} Patches;


bool showKeyboard = false;
static bool g_RuntimeClearDisplayInit = false;

struct ClearDisplayDefaultInit {
    ClearDisplayDefaultInit()
    {
        Config.ExtraMenu.ClearDisplay = true;
    }
} g_ClearDisplayDefaultInit;

struct sRegion
{
    uintptr_t start, end;
};

std::chrono::steady_clock::time_point appStartTime = std::chrono::steady_clock::now();

static bool windowCollapsed = false;
static double collapseBarLastActiveTime = 0.0;
static float collapseBarOpacityAnim = 1.0f;
static float collapseBarPressAnim = 0.0f;
static float uncollapseOpenAnim = 1.0f;
static bool dark = true;
static float tabAlpha = 0.0f;
static float tabAdd = 0.0f;
static int page = 1;
static int activeTab = 1;
static bool isLogin = false;
static std::string err;
static std::string storedKey = "";
static char s[256];
static bool g_LoginTextLoaded = false;
static std::mutex g_LoginTaskMutex;
static bool g_LoginPending = false;
static bool g_LoginReady = false;
static std::string g_LoginKey;
static std::string g_LoginResult;
static bool g_ClipboardPending = false;
static bool g_ClipboardReady = false;
static std::string g_ClipboardResult;
bool g_LogoPreviewMode = false;

std::vector<sRegion> trapRegions;
std::string md5(std::string s);
uintptr_t g_il2cpp;
static bool isMenuVisible = true;

void *g_EglBridgeHandle = nullptr;
QuerySurfaceFn g_QuerySurfaceFn = nullptr;
CallOldSwapFn g_CallOldSwapFn = nullptr;
InstallHookFn g_InstallHookFn = nullptr;

static std::mutex g_ImGuiMutex;
static int g_OverlayWidth = 0;
static int g_OverlayHeight = 0;
static bool g_OverlayDown = false;
static float g_OverlayX = 0.0f;
static float g_OverlayY = 0.0f;
static bool g_OverlayBackend = false;
static int g_TouchX = 0;
static int g_TouchY = 0;
static int g_TouchW = 0;
static int g_TouchH = 0;

static std::unique_ptr<ImDrawList> g_EspFrame;
static int g_EspFrameWidth = 0;
static int g_EspFrameHeight = 0;
static constexpr float kMenuBaseWidth = 1040.0f;
static constexpr float kMenuBaseHeight = 814.0f;
static constexpr float kMenuLayoutHeight = 760.0f;

static void StartClipboardTask()
{
    {
        std::lock_guard<std::mutex> lock(g_LoginTaskMutex);
        if (g_ClipboardPending)
            return;
        g_ClipboardPending = true;
        g_ClipboardReady = false;
        g_ClipboardResult.clear();
    }

    std::thread([] {
        const std::string value = getClipboard();
        std::lock_guard<std::mutex> lock(g_LoginTaskMutex);
        g_ClipboardResult = value;
        g_ClipboardReady = true;
        g_ClipboardPending = false;
    }).detach();
}

static bool ConsumeClipboardTask(std::string &value)
{
    std::lock_guard<std::mutex> lock(g_LoginTaskMutex);
    if (!g_ClipboardReady)
        return false;

    value = g_ClipboardResult;
    g_ClipboardResult.clear();
    g_ClipboardReady = false;
    return true;
}

static bool IsLoginPending()
{
    std::lock_guard<std::mutex> lock(g_LoginTaskMutex);
    return g_LoginPending;
}

static bool IsClipboardPending()
{
    std::lock_guard<std::mutex> lock(g_LoginTaskMutex);
    return g_ClipboardPending;
}

static void StartLoginTask(const char *key)
{
    const std::string attempt = key ? key : "";
    {
        std::lock_guard<std::mutex> lock(g_LoginTaskMutex);
        if (g_LoginPending)
            return;
        g_LoginPending = true;
        g_LoginReady = false;
        g_LoginKey.clear();
        g_LoginResult.clear();
    }

    std::thread([attempt] {
        const std::string result = Login(attempt.c_str());
        std::lock_guard<std::mutex> lock(g_LoginTaskMutex);
        g_LoginKey = attempt;
        g_LoginResult = result;
        g_LoginReady = true;
        g_LoginPending = false;
    }).detach();
}

static bool ConsumeLoginTask(std::string &key, std::string &result)
{
    std::lock_guard<std::mutex> lock(g_LoginTaskMutex);
    if (!g_LoginReady)
        return false;

    key = g_LoginKey;
    result = g_LoginResult;
    g_LoginKey.clear();
    g_LoginResult.clear();
    g_LoginReady = false;
    return true;
}

static void GetEspProjectionSize(int renderWidth, int renderHeight,
                                 int &projectionWidth, int &projectionHeight)
{
    projectionWidth = renderWidth;
    projectionHeight = renderHeight;

    if (!m_unity)
        return;

    const int unityWidth = get_width();
    const int unityHeight = get_height();
    if (unityWidth > 0 && unityHeight > 0 &&
        unityWidth <= 10000 && unityHeight <= 10000)
    {
        projectionWidth = unityWidth;
        projectionHeight = unityHeight;
    }
}

static void UpdateEspFrame(int width, int height)
{
    if (width <= 0 || height <= 0 || !m_unity)
        return;

    static auto nextFrame = std::chrono::steady_clock::time_point{};
    const auto now = std::chrono::steady_clock::now();
    if (now < nextFrame)
        return;

    std::unique_lock<std::mutex> lock(g_ImGuiMutex, std::try_to_lock);
    if (!lock.owns_lock() || !g_App || ImGui::GetCurrentContext() == nullptr)
        return;

    nextFrame = now + std::chrono::milliseconds(16);

    if (!g_EspFrame)
        g_EspFrame.reset(new ImDrawList(ImGui::GetDrawListSharedData()));

    int projectionWidth = width;
    int projectionHeight = height;
    GetEspProjectionSize(width, height, projectionWidth, projectionHeight);

    ImDrawList *frame = g_EspFrame.get();
    frame->_ResetForNewFrame();
    frame->PushTextureID(ImGui::GetIO().Fonts->TexID);
    frame->PushClipRect(ImVec2(0.0f, 0.0f),
                        ImVec2(static_cast<float>(projectionWidth), static_cast<float>(projectionHeight)),
                        false);

    const float oldScreenWidth = screenWidth;
    const float oldScreenHeight = screenHeight;
    const int oldGlWidth = glWidth;
    const int oldGlHeight = glHeight;
    screenWidth = static_cast<float>(projectionWidth);
    screenHeight = static_cast<float>(projectionHeight);
    glWidth = projectionWidth;
    glHeight = projectionHeight;
    DrawESP(frame, projectionWidth, projectionHeight, get_dpi());
    screenWidth = oldScreenWidth;
    screenHeight = oldScreenHeight;
    glWidth = oldGlWidth;
    glHeight = oldGlHeight;

    frame->PopClipRect();
    frame->PopTextureID();

    g_EspFrameWidth = projectionWidth;
    g_EspFrameHeight = projectionHeight;
}

static void ScaleEspFrame(int width, int height)
{
    if (!g_EspFrame || width <= 0 || height <= 0 ||
        g_EspFrameWidth <= 0 || g_EspFrameHeight <= 0 ||
        (g_EspFrameWidth == width && g_EspFrameHeight == height))
        return;

    const float scaleX = static_cast<float>(width) / static_cast<float>(g_EspFrameWidth);
    const float scaleY = static_cast<float>(height) / static_cast<float>(g_EspFrameHeight);
    for (int i = 0; i < g_EspFrame->VtxBuffer.Size; ++i)
    {
        g_EspFrame->VtxBuffer[i].pos.x *= scaleX;
        g_EspFrame->VtxBuffer[i].pos.y *= scaleY;
    }
    for (int i = 0; i < g_EspFrame->CmdBuffer.Size; ++i)
    {
        ImVec4 &clip = g_EspFrame->CmdBuffer[i].ClipRect;
        clip.x *= scaleX;
        clip.y *= scaleY;
        clip.z *= scaleX;
        clip.w *= scaleY;
    }

    g_EspFrameWidth = width;
    g_EspFrameHeight = height;
}

static bool PrependEspFrame(ImDrawData *drawData, int width, int height)
{
    if (drawData == nullptr || !g_EspFrame ||
        g_EspFrame->CmdBuffer.Size <= 0 || g_EspFrame->VtxBuffer.Size <= 0)
        return false;

    ScaleEspFrame(width, height);
    const int oldCount = drawData->CmdListsCount;
    drawData->AddDrawList(g_EspFrame.get());
    if (drawData->CmdListsCount == oldCount)
        return false;

    ImDrawList *esp = drawData->CmdLists[oldCount];
    for (int i = oldCount; i > 0; --i)
        drawData->CmdLists[i] = drawData->CmdLists[i - 1];
    drawData->CmdLists[0] = esp;
    return true;
}

static bool IsMenuWindowActive(const ImGuiWindow *window)
{
    return window != nullptr && window->Active && !window->Hidden
        && window->Size.x > 1.0f && window->Size.y > 1.0f;
}

static float GetMenuScale(int displayWidth, int displayHeight)
{
    constexpr float refEdge = 720.0f;
    constexpr float minScale = 0.68f;
    constexpr float maxScale = 1.75f;

    const float width = static_cast<float>(std::max(1, displayWidth));
    const float height = static_cast<float>(std::max(1, displayHeight));
    const float edge = std::min(width, height);
    const float responsive = std::max(1.0f, std::min(edge / refEdge, maxScale));
    const float limitWidth = std::max(360.0f, width - 32.0f);
    const float limitHeight = std::max(300.0f, height - 14.0f);
    const float fit = std::min(1.0f, std::min(
        limitWidth / (kMenuBaseWidth * responsive),
        limitHeight / (kMenuBaseHeight * responsive)));
    return std::max(minScale, std::min(responsive * fit, maxScale));
}

static ImVec2 GetMenuOrigin(int displayWidth, int displayHeight)
{
    return ImVec2(
        static_cast<float>(displayWidth) * 0.5f,
        static_cast<float>(displayHeight) * 0.5f);
}

static ImVec2 MapMenuInput(float x, float y, int displayWidth, int displayHeight,
                           float menuScale)
{
    if (menuScale <= 0.0f)
        return ImVec2(x, y);

    ImGuiWindow *login = ImGui::FindWindowByName("Login Menu");
    ImGuiWindow *menu = ImGui::FindWindowByName("@Sovereign_astral");
    if (!IsMenuWindowActive(login) && !IsMenuWindowActive(menu))
        return ImVec2(x, y);

    const ImVec2 origin = GetMenuOrigin(displayWidth, displayHeight);
    return ImVec2(
        origin.x + (x - origin.x) / menuScale,
        origin.y + (y - origin.y) / menuScale);
}

static void ScaleMenuDrawData(int displayWidth, int displayHeight, float menuScale)
{
    if (std::abs(menuScale - 1.0f) < 0.001f)
        return;

    ImDrawData *drawData = ImGui::GetDrawData();
    if (drawData == nullptr)
        return;

    ImDrawList *background = ImGui::GetBackgroundDrawList();
    ImGuiWindow *indicator = ImGui::FindWindowByName("##indicator");
    const ImVec2 origin = GetMenuOrigin(displayWidth, displayHeight);
    for (int listIndex = 0; listIndex < drawData->CmdListsCount; ++listIndex) {
        ImDrawList *list = drawData->CmdLists[listIndex];
        if (list == nullptr || list == background
            || (indicator != nullptr && list == indicator->DrawList)) {
            continue;
        }

        for (int vertexIndex = 0; vertexIndex < list->VtxBuffer.Size; ++vertexIndex) {
            ImVec2 &pos = list->VtxBuffer[vertexIndex].pos;
            pos.x = origin.x + (pos.x - origin.x) * menuScale;
            pos.y = origin.y + (pos.y - origin.y) * menuScale;
        }
        for (int commandIndex = 0; commandIndex < list->CmdBuffer.Size; ++commandIndex) {
            ImVec4 &clip = list->CmdBuffer[commandIndex].ClipRect;
            clip.x = origin.x + (clip.x - origin.x) * menuScale;
            clip.y = origin.y + (clip.y - origin.y) * menuScale;
            clip.z = origin.x + (clip.z - origin.x) * menuScale;
            clip.w = origin.y + (clip.w - origin.y) * menuScale;
        }
    }
}

static void UpdateTouchRect(int displayWidth, int displayHeight, float menuScale)
{
    ImGuiWindow *window = ImGui::FindWindowByName("Login Menu");
    bool indicator = false;
    if (!IsMenuWindowActive(window))
        window = ImGui::FindWindowByName("@Sovereign_astral");
    if (!IsMenuWindowActive(window)) {
        window = ImGui::FindWindowByName("##indicator");
        indicator = true;
    }

    int x = 0;
    int y = 0;
    int width = 1;
    int height = 1;
    if (displayWidth > 0 && displayHeight > 0 && IsMenuWindowActive(window)
        && std::isfinite(window->Pos.x) && std::isfinite(window->Pos.y)
        && std::isfinite(window->Size.x) && std::isfinite(window->Size.y)) {
        const float scale = indicator ? 1.0f : menuScale;
        const ImVec2 origin = indicator
            ? ImVec2(0.0f, 0.0f)
            : GetMenuOrigin(displayWidth, displayHeight);
        const float leftScaled = origin.x + (window->Pos.x - origin.x) * scale;
        const float topScaled = origin.y + (window->Pos.y - origin.y) * scale;
        const float rightScaled = leftScaled + window->Size.x * scale;
        const float bottomScaled = topScaled + window->Size.y * scale;
        const int maxX = std::max(0, displayWidth - 1);
        const int maxY = std::max(0, displayHeight - 1);
        const int left = std::max(0, std::min(
            static_cast<int>(std::floor(leftScaled)), maxX));
        const int top = std::max(0, std::min(
            static_cast<int>(std::floor(topScaled)), maxY));
        const int right = std::max(left + 1, std::min(
            static_cast<int>(std::ceil(rightScaled)), displayWidth));
        const int bottom = std::max(top + 1, std::min(
            static_cast<int>(std::ceil(bottomScaled)), displayHeight));
        x = left;
        y = top;
        width = right - left;
        height = bottom - top;
    }

    g_TouchX = x;
    g_TouchY = y;
    g_TouchW = width;
    g_TouchH = height;
}

static void RenderOverlayFrame(int width, int height, bool fromOverlay)
{
    if (width <= 0 || height <= 0)
        return;

    std::lock_guard<std::mutex> lock(g_ImGuiMutex);
    g_GlWidth = width;
    g_GlHeight = height;
    glWidth = width;
    glHeight = height;
    if (fromOverlay)
        glViewport(0, 0, width, height);
    g_StreamHide.store(Config.ExtraMenu.HideRecording || Config.ExtraMenu.Handcam, std::memory_order_relaxed);
    const float menuScale = GetMenuScale(width, height);

    if (!g_App)
    {
        ImGui::CreateContext();
        ImGuiIO& io = ImGui::GetIO();
        io.IniFilename = NULL;
        io.LogFilename = NULL;
        io.ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange;
        io.MouseDoubleClickTime = 0.3f;
        io.MouseDragThreshold = 2.f;
        ImGui_ImplAndroid_Init(nullptr);
        ImGui_ImplOpenGL3_Init("#version 300 es");

        ImFontConfig inter_config;
        inter_config.MergeMode = false;
        inter_config.PixelSnapH = true;
        inter_config.FontDataOwnedByAtlas = false;
        font::inter_semibold = io.Fonts->AddFontFromMemoryTTF(
            (void*)inter_semibold,
            sizeof(inter_semibold),
            16.f,
            &inter_config
        );

        ImFontConfig page_config;
        page_config.MergeMode = false;
        page_config.PixelSnapH = true;
        page_config.FontDataOwnedByAtlas = false;
        font::icomoon_page = io.Fonts->AddFontFromMemoryTTF(
            (void*)icomoon_page,
            sizeof(icomoon_page),
            18.f,
            &page_config
        );

        static const ImWchar icons_ranges[] = { 0XE000, 0XF8FF, 0 };
        ImFontConfig iconsConfig;
        iconsConfig.MergeMode = true;
        iconsConfig.PixelSnapH = true;
        iconsConfig.OversampleH = 2.5f;
        iconsConfig.OversampleV = 2.5f;
        iconsConfig.FontDataOwnedByAtlas = false;
        F107 = io.Fonts->AddFontFromMemoryCompressedTTF(
            (void*)font_awesome_data1,
            (int)font_awesome_size1,
            25.0f,
            &iconsConfig,
            icons_ranges
        );
        F50 = io.Fonts->AddFontFromMemoryTTF((void *)F50_data, F50_size, 30.0f, NULL, io.Fonts->GetGlyphRangesDefault());
        if (!F107) {
            F107 = font::inter_semibold;
        }
        if (font::inter_semibold) {
            io.FontDefault = font::inter_semibold;
        }
        io.Fonts->Build();

        ImGui_ImplOpenGL3_CreateFontsTexture();

        memset(&Config, 0, sizeof(sConfig));

        Config.sColorsESPPLAYER.LinePLAYER = CREATE_COLOR(255, 0, 0, 255);
        Config.sColorsESPPLAYER.BoxPLAYER = CREATE_COLOR(255, 0, 0, 255);
        Config.sColorsESPPLAYER.NamePLAYER = CREATE_COLOR(255, 0, 0, 255);
        Config.sColorsESPPLAYER.DistancePLAYER = CREATE_COLOR(255, 0, 0, 255);
        Config.sColorsESPPLAYER.HealthPLAYER = CREATE_COLOR(255, 0, 0, 255);
        Config.sColorsESPPLAYER.SkeletonPLAYER = CREATE_COLOR(255, 0, 0, 255);
        Config.sColorsESPBOT.LineBOT = CREATE_COLOR(0, 255, 0, 180);
        Config.sColorsESPBOT.BoxBOT = CREATE_COLOR(0, 255, 0, 180);
        Config.sColorsESPBOT.NameBOT = CREATE_COLOR(0, 255, 0, 180);
        Config.sColorsESPBOT.HealthBOT = CREATE_COLOR(0, 255, 0, 180);
        Config.sColorsESPBOT.DistanceBOT = CREATE_COLOR(0, 255, 0, 180);
        Config.sColorsESPBOT.SkeletonBOT = CREATE_COLOR(0, 255, 0, 180);
        Config.sColorsESPOTHERS.PovOTHERS = CREATE_COLOR(225, 0, 0, 180);

        Config.Aim.AimAssistSize = 35.0f;
        Config.Aim.Cross = 45.0f;
        Config.Aim.Target = EAimTarget::Heads;
        Config.Aim.Trigger = EAimTrigger::None;
        Config.Aim.By = EAim::Distance;

        Config.Bline = 2.0f;
        Config.Pline = 2.0f;

        g_App = true;
    }
    else if (fromOverlay && !g_OverlayBackend)
    {
        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplOpenGL3_Init("#version 300 es");
        ImGui_ImplOpenGL3_CreateFontsTexture();
    }
    if (fromOverlay)
        g_OverlayBackend = true;

    ImGuiIO *io = &ImGui::GetIO();
    screenWidth = (float)width;
    screenHeight = (float)height;
    io->DisplaySize = ImVec2((float)width, (float)height);
    ImGui_ImplOpenGL3_NewFrame();
    if (fromOverlay)
        ImGui_ImplAndroid_NewFrame(width, height);
    ImGui::NewFrame();

    ImDrawList *draw = ImGui::GetBackgroundDrawList();

    slide_fatigue::Publish(Config.ExtraMenu.NoSlideFatigue);
    pickup::Publish(Config.ExtraMenu.FastPickup, Config.ExtraMenu.PickupRange);
    hitbox::Publish(Config.ExtraMenu.Hit, Config.ExtraMenu.HitboxScale);
    static auto lastNativeProbe = std::chrono::steady_clock::now();
    if (Config.ExtraMenu.Hit && hitbox::NeedsProbe() &&
        std::chrono::steady_clock::now() - lastNativeProbe >= std::chrono::seconds(1)) {
        lastNativeProbe = std::chrono::steady_clock::now();
        RequestNativeFeatureInit();
    }
    BlueprintEquipment::ApplyPending();
    UpdateCamoOverride();
    KillDecorations::Tick();

    if (!fromOverlay && m_unity)
        DrawESP(ImGui::GetBackgroundDrawList(), screenWidth, screenHeight, get_dpi());
    PhantomTrigger::DrawCrosshair(ImGui::GetBackgroundDrawList(), screenWidth, screenHeight);
    floating_info::Render(draw, screenWidth, screenHeight);

    if (windowCollapsed)
    {
        const float collapsedAlphaSetting = ImClamp(GetLogoOpacity(), 0.0f, 1.0f);
        const float collapsedScaleSetting = ImClamp(GetLogoSizeMultiplier(), 0.1f, 2.0f);
        const ImVec2 display = ImGui::GetIO().DisplaySize;
        const float line_w = 136.0f * c::scale * collapsedScaleSetting;
        const float line_h = 6.0f * c::scale * collapsedScaleSetting;
        const float click_w = line_w + 64.0f * c::scale;
        const float click_h = 42.0f * c::scale;
        const ImVec2 handlePos((display.x - line_w) * 0.5f, display.y - 26.0f * c::scale);
        const ImVec2 clickPos(handlePos.x - (click_w - line_w) * 0.5f, handlePos.y - (click_h - line_h) * 0.5f);
        collapseBarOpacityAnim = 1.0f;

        ImGui::SetNextWindowPos(clickPos, ImGuiCond_Always);
        ImGui::SetNextWindowSize(ImVec2(click_w, click_h), ImGuiCond_Always);
        ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0, 0, 0, 0));
        ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0, 0, 0, 0));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);

        if (ImGui::Begin("##indicator", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoSavedSettings))
        {
            ImVec2 windowPos = ImGui::GetWindowPos();
            ImGui::SetCursorPos(ImVec2(0, 0));
            ImGui::InvisibleButton("##restoreclick", ImVec2(line_w, click_h));

            bool barHeld = ImGui::IsItemActive();
            collapseBarPressAnim = ImLerp(collapseBarPressAnim, barHeld ? 1.0f : 0.0f, ImGui::GetIO().DeltaTime * 18.0f);

            if (ImGui::IsItemClicked())
            {
                windowCollapsed = false;
                isMenuVisible = true;
                uncollapseOpenAnim = 0.0f;
            }

            float drawAlpha = ImClamp(collapseBarOpacityAnim * collapsedAlphaSetting, 0.0f, 1.0f);
            ImDrawList* indicatorDraw = ImGui::GetWindowDrawList();
            const ImVec2 lineMin(windowPos.x + (click_w - line_w) * 0.5f, windowPos.y + (click_h - line_h) * 0.5f);
            const ImVec2 lineMax(lineMin.x + line_w, lineMin.y + line_h);
            const float press = collapseBarPressAnim;
            indicatorDraw->AddRectFilled(
                ImVec2(lineMin.x - 8.0f * c::scale, lineMin.y - 8.0f * c::scale),
                ImVec2(lineMax.x + 8.0f * c::scale, lineMax.y + 8.0f * c::scale),
                IM_COL32(0, 0, 0, (int)(60.0f * drawAlpha)),
                14.0f * c::scale
            );
            indicatorDraw->AddRectFilled(
                lineMin,
                lineMax,
                IM_COL32(255, 255, 255, (int)((220.0f + 35.0f * press) * drawAlpha)),
                line_h * 0.5f
            );
        }
        ImGui::End();
        ImGui::PopStyleColor(2);
        ImGui::PopStyleVar(3);
    }

    if (isMenuVisible && !windowCollapsed)
    {
        if (!g_RuntimeClearDisplayInit) {
            Config.ExtraMenu.ClearDisplay = true;
            g_RuntimeClearDisplayInit = true;
        }

        if (!g_LoginTextLoaded && VM != nullptr)
        {
            if (LoadTextFromFile() && logintext[0] != '\0')
            {
                strncpy(s, logintext, sizeof(s) - 1);
                s[sizeof(s) - 1] = '\0';
                g_LoginTextLoaded = true;
            }
        }

        std::string pastedKey;
        if (ConsumeClipboardTask(pastedKey))
        {
            if (!pastedKey.empty())
            {
                strncpy(s, pastedKey.c_str(), sizeof(s) - 1);
                s[sizeof(s) - 1] = '\0';
                err.clear();
            }
            else
            {
                err = "Clipboard unavailable";
            }
        }

        std::string loginKey;
        std::string loginResult;
        if (ConsumeLoginTask(loginKey, loginResult))
        {
            err = loginResult;
            if (loginResult == "OK")
            {
                showKeyboard = false;
                strncpy(s, loginKey.c_str(), sizeof(s) - 1);
                s[sizeof(s) - 1] = '\0';
                strncpy(logintext, loginKey.c_str(), sizeof(logintext) - 1);
                logintext[sizeof(logintext) - 1] = '\0';
                SaveLoginTextToFile(loginKey.c_str());
                g_LoginTextLoaded = true;
                err.clear();
                ui_loading::Start(7.0f);
            }
        }

        const bool loginPending = IsLoginPending();
        const bool clipboardPending = IsClipboardPending();

        runtime_preview_menu::EnsureTexturesLoaded();
        Theme::ApplyThemeState();

        ImVec2 viewportCenter = ImGui::GetMainViewport()->GetCenter();
        ImVec2 displaySize = ImGui::GetIO().DisplaySize;
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));

        if (!isLogin && !ui_loading::IsActive())
        {
            ImGui::SetNextWindowPos(viewportCenter, ImGuiCond_Always, ImVec2(0.5f, 0.5f));
            const float loginW = ImMin(740.0f, ImMax(520.0f, displaySize.x - 72.0f));
            const float loginH = ImMin(540.0f, ImMax(420.0f, displaySize.y - 72.0f));
            ImGui::SetNextWindowSize(ImVec2(loginW, loginH), ImGuiCond_Always);
            ImGui::SetNextWindowBgAlpha(0.0f);

            if (ImGui::Begin(OBFUSCATE("Login Menu"), nullptr, ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoMove))
            {
                const ImVec2 pos = ImGui::GetWindowPos();
                ImDrawList* draw = ImGui::GetWindowDrawList();

                const char *loginBrand = "ASTRAL";
                const char *loginVersion = "V39";
                const char *loginEdition = "Premium Edition";
                const char *loginFeature1Title = "ADVANCED FEATURES";
                const char *loginFeature1Text = "Powerful tools and enhancements\nbuilt for the modern operator.";
                const char *loginFeature2Title = "SECURE & PROTECTED";
                const char *loginFeature2Text = "Anti-ban protection and secure\ninfrastructure you can trust.";
                const char *loginFeature3Title = "STAY AHEAD";
                const char *loginFeature3Text = "Regular updates and new features\nto keep you dominating.";
                const char *loginWelcomeText = "WELCOME ";
                const char *loginWelcomeAccent = "BACK";
                const char *loginSubtitle = "Sign in to access Astral V39";
                const char *loginPasteText = "PASTE";
                const char *loginButtonText = "LOGIN";

                const LoginLayout login = LoginShell(draw, pos, ImVec2(loginW, loginH));
                LoginBrand(draw, login.leftMin, login.leftMax, loginBrand, loginVersion, loginEdition, loginFeature1Title, loginFeature1Text, loginFeature2Title, loginFeature2Text, loginFeature3Title, loginFeature3Text);
                LoginWelcome(draw, login.authMin, login.authW, loginWelcomeText, loginWelcomeAccent, loginSubtitle);

                const ImVec2 authMin = login.authMin;
                const float authW = login.authW;
                const float inputWidth = authW;
                const float inputHeight = 56.0f;
                bool loginInputClicked = false;
                bool loginInputActive = false;
                bool loginInputHovered = false;
                ImGui::SetCursorScreenPos(ImVec2(authMin.x, authMin.y + 152.0f));
                if (!loginPending)
                {
                    ImGui::AstralInput("##key_login", s, sizeof(s), ImVec2(inputWidth, inputHeight));
                    loginInputClicked = ImGui::IsItemClicked();
                    loginInputActive = ImGui::IsItemActive();
                    loginInputHovered = ImGui::IsItemHovered();
                }
                else
                {
                    ImGui::TextColored(Theme::GetAccentTint(0.85f, 1.0f), "SIGNING IN...");
                }

                if (loginInputClicked || loginInputActive)
                    showKeyboard = true;

                if (showKeyboard && !loginPending && !loginInputActive && !loginInputHovered && ImGui::IsMouseClicked(0))
                {
                    ImGuiIO& io = ImGui::GetIO();
                    float screenHeight = io.DisplaySize.y;
                    float keyboardHeight = screenHeight * 0.60f;
                    if (ImGui::GetMousePos().y < screenHeight - keyboardHeight)
                        showKeyboard = false;
                }

                const float buttonY = authMin.y + 232.0f;
                const float pasteButtonWidth = (authW - 12.0f) * 0.36f;
                ImGui::SetCursorScreenPos(ImVec2(authMin.x, buttonY));
                ImGui::PushStyleColor(ImGuiCol_Button, c::button::background);
                ImGui::PushStyleColor(ImGuiCol_ButtonHovered, c::button::background_hovered);
                ImGui::PushStyleColor(ImGuiCol_ButtonActive, c::button::background_active);
                ImGui::PushStyleColor(ImGuiCol_Border, c::button::outline);
                ImGui::PushStyleColor(ImGuiCol_Text, c::text::text_active);
                ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 10.0f);
                ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 1.0f);
                if (font::inter_semibold) ImGui::PushFont(font::inter_semibold);
                if (!clipboardPending && !loginPending && ImGui::Button(loginPasteText, ImVec2(pasteButtonWidth, 58.0f)))
                {
                    err.clear();
                    StartClipboardTask();
                }
                if (font::inter_semibold) ImGui::PopFont();
                ImGui::SameLine(0.0f, 12.0f);
                ImGui::PushStyleColor(ImGuiCol_Button, Theme::GetAccentTint(0.62f, 1.0f));
                ImGui::PushStyleColor(ImGuiCol_ButtonHovered, Theme::GetAccentTint(0.72f, 1.0f));
                ImGui::PushStyleColor(ImGuiCol_ButtonActive, Theme::GetAccentTint(0.52f, 1.0f));
                if (F50) ImGui::PushFont(F50);
                if (!loginPending && ImGui::Button(loginButtonText, ImVec2((authW - 12.0f) * 0.64f, 58.0f)))
                {
                    if (s[0] == '\0')
                    {
                        err = "Key is empty";
                    }
                    else
                    {
                        err.clear();
                        StartLoginTask(s);
                    }
                }
                if (F50) ImGui::PopFont();
                ImGui::PopStyleColor(3);
                ImGui::PopStyleVar(2);
                ImGui::PopStyleColor(5);

                if (!err.empty() && err != "OK")
                {
                    ImGui::SetCursorScreenPos(ImVec2(authMin.x, buttonY + 78.0f));
                    ImGui::TextColored(ImColor(255, 90, 90, 255), "Error: %s", err.c_str());
                }

                if (showKeyboard && !loginPending)
                    Keyboard("##VirtualKeyboardLogin", s, sizeof(s), &showKeyboard);
            }
            ImGui::End();
        }
        else if (!isLogin && ui_loading::IsActive())
        {
            if (ui_loading::RenderWindow((ImTextureID)(intptr_t)runtime_preview_menu::g_menuBackground.id))
            {
                isLogin = true;
            }
        }
        else
        {
            uncollapseOpenAnim = ImClamp(uncollapseOpenAnim + ImGui::GetIO().DeltaTime * 5.0f, 0.0f, 1.0f);
            float openEase = uncollapseOpenAnim * uncollapseOpenAnim * (3.0f - 2.0f * uncollapseOpenAnim);
            float openAlpha = 0.2f + 0.8f * openEase;
            ImGui::PushStyleVar(ImGuiStyleVar_Alpha, openAlpha);

            const ImVec2 mainWindowSize(kMenuBaseWidth, kMenuBaseHeight);
            ImGui::SetNextWindowPos(viewportCenter, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
            ImGui::SetNextWindowSize(mainWindowSize, ImGuiCond_Always);
            ImGui::SetNextWindowBgAlpha(0.0f);
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
            ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);

            ImGui::Begin("@Sovereign_astral", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBackground);
            {
                runtime_preview_menu::StateRefs State{dark, tabAlpha, tabAdd, page, activeTab, windowCollapsed, isMenuVisible, collapseBarLastActiveTime, collapseBarOpacityAnim, collapseBarPressAnim};
                {
                    using namespace runtime_preview_menu;
                    using namespace ImGui;
                    int &Page = State.page;
                    int &Tab = State.activeTab;
                    Theme::ApplyAccentFromHue();

                    ImGuiStyle *Style = &ImGui::GetStyle();
                    c::ApplyMainWindowStyle(*Style);
                    c::UpdateTheme(State.dark, menu, ImGui::GetIO().DeltaTime);
                    Theme::ApplyThemeState();

                    const ImVec2 WinSize = ImGui::GetWindowSize();
                    const ImVec2 WinPos = ImGui::GetWindowPos();
                    const float uiScale = ImClamp(WinSize.y / kMenuLayoutHeight, 0.68f, 1.75f);
                    ImDrawList *DrawList = ImGui::GetWindowDrawList();

                    WindowShell(DrawList, WinPos, WinSize, uiScale);

                    const float outerPad = 18.0f * uiScale;
                    const float sidebarWidth = 178.0f * uiScale;
                    const float contentPad = 4.0f * uiScale;
                    const float headerHeight = 76.0f * uiScale;
                    const float headerActionGap = 12.0f * uiScale;
                    const ImVec2 headerActionSize(138.0f * uiScale, 50.0f * uiScale);
                    const float columnGap = 12.0f * uiScale;

                    const Geometry Geom = BuildGeometry(WinPos, WinSize, uiScale, outerPad, sidebarWidth, contentPad, headerHeight, headerActionSize, headerActionGap);
                    const ImVec2 &sidebarMin = Geom.sidebarMin;
                    const ImVec2 &sidebarMax = Geom.sidebarMax;
                    const ImVec2 &contentMin = Geom.contentMin;
                    const ImVec2 &contentMax = Geom.contentMax;
                    const ImVec2 &titleCardMin = Geom.titleCardMin;
                    const ImVec2 &titleCardSize = Geom.titleCardSize;
                    const ImVec2 &hostMin = Geom.hostMin;
                    const ImVec2 &hostMax = Geom.hostMax;
                    const ImVec2 &InnerMin = Geom.contentInnerMin;
                    const ImVec2 &InnerSize = Geom.contentInnerSize;
                    const float footerHeight = Geom.footerHeight;

                    Page = ImClamp(Page, 1, 12);
                    Tab = ImClamp(Tab, 1, 12);

                    const char *headerTitle = SidebarLabelForPage(Page);
                    ImFont *headerFont = F50 ? F50 : (font::inter_semibold ? font::inter_semibold : ImGui::GetFont());
                    HeaderTitle(DrawList, headerTitle, titleCardMin, titleCardSize, uiScale);
                    
                    if (HeaderAction(DrawList, ICON_FA_SAVE, "SAVE", Geom.saveButtonMin, Geom.actionButtonSize, Theme::GetAccentU32(), Theme::GetAccentU32(), IM_COL32(245, 244, 249, 255), uiScale, headerFont)) {
                        SaveConfig();
                        SaveConfiguration("astral_config");
                    }
                    if (HeaderAction(DrawList, ICON_FA_FOLDER_OPEN, "LOAD", Geom.loadButtonMin, Geom.actionButtonSize, IM_COL32(0x0e, 0x0e, 0x0f, 255), IM_COL32(0x2d, 0x2d, 0x2e, 255), IM_COL32(0xba, 0xbb, 0xbf, 255), uiScale, headerFont)) {
                        LoadConfig();
                        LoadConfiguration("astral_config");
                    }
                    if (HeaderAction(DrawList, ICON_FA_TIMES, "CLOSE", Geom.closeButtonMin, Geom.actionButtonSize, IM_COL32(0x0e, 0x0e, 0x0f, 255), IM_COL32(0x2d, 0x2d, 0x2e, 255), IM_COL32(0xba, 0xbb, 0xbf, 255), uiScale, headerFont)) {
                        runtime_preview_menu::CollapseMenu(State);
                    }

                    DrawList->AddRectFilled(sidebarMin, sidebarMax, IM_COL32(0x11, 0x11, 0x11, 250), 12.0f * uiScale);
                    DrawList->AddRect(sidebarMin, sidebarMax, IM_COL32(0x20, 0x21, 0x23, 255), 12.0f * uiScale, 0, 1.0f);
                    SidebarBrand(DrawList, sidebarMin, sidebarWidth, uiScale);

                    const int sidebarButtonCount = SidebarItemCount();
                    const float sidebarButtonGap = 8.0f * uiScale;
                    const float sidebarButtonHeight = 39.0f * uiScale;
                    const float sidebarStartY = sidebarMin.y + 116.0f * uiScale;
                    const ImVec2 sidebarButtonSize(sidebarWidth - 24.0f * uiScale, sidebarButtonHeight);
                    for (int i = 0; i < sidebarButtonCount; ++i) {
                        const ImVec2 buttonMin(sidebarMin.x + 12.0f * uiScale, sidebarStartY + i * (sidebarButtonHeight + sidebarButtonGap));
                        const std::string buttonId = "sidebar" + std::to_string(i);
                        if (SidebarButton(DrawList, buttonId.c_str(), kSidebarItems[i].icon, kSidebarItems[i].label, buttonMin, sidebarButtonSize, Page == (i + 1), uiScale)) {
                            Page = i + 1;
                        }
                    }

                    SidebarStatus(DrawList, sidebarMin, sidebarMax, uiScale);

                    State.tabAlpha = ImClamp(
                        State.tabAlpha + (4.0f * ImGui::GetIO().DeltaTime * (Page == Tab ? 1.0f : -1.0f)),
                        0.0f,
                        1.0f
                    );
                    if (State.tabAlpha == 0.0f && State.tabAdd == 0.0f) {
                        Tab = Page;
                    }

                    DrawList->AddRectFilled(hostMin, hostMax, IM_COL32(0, 0, 0, 246), 0.0f);

                    ImGui::SetCursorScreenPos(InnerMin);
                    ImGui::BeginChild("Content", InnerSize, false, ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
                    {
                        const bool pushedContentFont = (font::inter_semibold != nullptr);
                        if (pushedContentFont) {
                            ImGui::PushFont(font::inter_semibold);
                        }

                        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, State.tabAlpha * Style->Alpha);

                        const ImVec2 contentRegion = ImGui::GetContentRegionAvail();
                        const float childHeight = ImMax(0.0f, contentRegion.y);
                        const float childWidth = ImMax(0.0f, (contentRegion.x - columnGap) * 0.5f);

                        if (Tab == 1)
                        {
                            const HomeLayout home = HomeGrid(contentRegion, uiScale);
                            const ImGuiWindowFlags metricCardFlags = ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;

                            ImGui::SetCursorScreenPos(home.versionPos);
                            
                            if (ImGui::BeginChild("VERSION", home.cardSize, true, metricCardFlags)) {
                                Card(ICON_FA_CUBE, "VERSION", "Astral V39", "Premium Edition", Theme::GetAccentU32());
                            }
                            ImGui::EndChild();

                            ImGui::SetCursorScreenPos(home.buildPos);
                            
                            if (ImGui::BeginChild("BUILD", home.cardSize, true, metricCardFlags)) {
                                Card(ICON_FA_WRENCH, "BUILD", "v39.0.0", "Stable Release", IM_COL32(58, 135, 255, 255));
                            }
                            ImGui::EndChild();

                            ImGui::SetCursorScreenPos(home.licensePos);
                            const std::string licenseValue = userType.empty() ? "Unknown" : userType;
                            const std::string licenseHint = s[0] ? s : "No key loaded";
                            
                            if (ImGui::BeginChild("LICENSE", home.cardSize, true, metricCardFlags)) {
                                Card(ICON_FA_LOCK, "LICENSE", licenseValue.c_str(), licenseHint.c_str(), IM_COL32(255, 204, 42, 255));
                            }
                            ImGui::EndChild();

                            ImGui::SetCursorScreenPos(home.quickPos);
                            const ImGuiWindowFlags homeChildFlags = ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;
                            
                            if (ImGui::BeginChild("QUICK TOGGLES", home.middleSize, true, homeChildFlags)) {
                                ImGui::Checkbox(ICON_FA_DESKTOP, "Clear Display", "Removes all visual clutter", &Config.ExtraMenu.ClearDisplay);
                                Accent();
                                if (ResetGuest(&Config.ExtraMenu.ClearDisplay))
                                    ResetBannedGuestAccount();
                            }
                            ImGui::EndChild();

                            ImGui::SetCursorScreenPos(home.systemPos);
                            const RuntimeInfo runtime = CollectRuntimeInfo(displaySize);
                            
                            if (ImGui::BeginChild("SYSTEM INFORMATION", home.middleSize, true, homeChildFlags)) {
                                Info("Package", runtime.package.c_str(), 0, ICON_FA_CUBE);
                                Info("Platform", "Android", 0, ICON_FA_MOBILE);
                                Info("Device", runtime.device.c_str(), 0, ICON_FA_DESKTOP);
                                Info("OS Version", runtime.os.c_str(), 0, ICON_FA_INFO_CIRCLE);
                                Info("Resolution", runtime.resolution, 0, ICON_FA_EXPAND);
                                Info("Memory Usage", runtime.memory.c_str(), 0, ICON_FA_MICROCHIP);
                            }
                            ImGui::EndChild();

                            ImGui::SetCursorScreenPos(home.developerPos);
                            if (ImGui::BeginChild("DEVELOPER INFO", home.bottomSize, true, homeChildFlags)) {
                                Info("Developer", "Astral", 0, ICON_FA_CODE);
                                Info("Build Version", "Variant 39", 0, ICON_FA_WRENCH);
                                Info("Username", "@Sovereign_astral", 0, ICON_FA_USER);
                                Info("Channel", "t.me/astralv4", 0, ICON_FA_LINK);
                            }
                            ImGui::EndChild();

                            ImGui::SetCursorScreenPos(home.gamePos);
                            if (ImGui::BeginChild("GAME INFO", home.bottomSize, true, homeChildFlags)) {
                                Info("Game Version", "1.6.55", 0, ICON_FA_GAMEPAD);
                                Info("Region", "Garena", 0, ICON_FA_GLOBE);
                                Info("Chipset", "Android", IM_COL32(43, 214, 140, 255), ICON_FA_MICROCHIP);
                                Info("Architecture", "arm64", 0, ICON_FA_SERVER);
                            }
                            ImGui::EndChild();
                            ImGui::SetCursorScreenPos(ImVec2(home.developerPos.x, home.developerPos.y + home.bottomH));
                        }

                        if (Tab == 2)
                        {
                            const VisualLayout visual = VisualGrid(childWidth, childHeight, columnGap, uiScale);
                            
                            ImGui::SetCursorScreenPos(visual.left);
                            if (ImGui::BeginChild("VISUAL CHECKBOX", visual.size, true)) {
                                ImGui::Checkbox(ICON_FA_EYE, "Line", "Draw ESP line", &Config.ESPMenu.isPlayerLine);
                                ImGui::Checkbox(ICON_FA_SQUARE, "Box", "Draw player boxes", &Config.ESPMenu.Box);
                                ImGui::Checkbox(ICON_FA_USER, "Skeleton", "Draw player skeletons", &Config.ESPMenu.Skeleton);
                                ImGui::Checkbox(ICON_FA_HEART, "Health", "Show player health", &Config.ESPMenu.Health);
                                ImGui::Checkbox(ICON_FA_ID_CARD, "Name", "Show player names", &Config.ESPMenu.Name);
                                ImGui::Checkbox(ICON_FA_LOCATION_ARROW, "Distance", "Show distance marker", &Config.ESPMenu.Distance);
                                ImGui::Checkbox(ICON_FA_TH_LIST, "Count", "Show enemy count", &Config.ESPMenu.Count);
                                ImGui::Checkbox(ICON_FA_EXCLAMATION_TRIANGLE, "360 Alert", "Show directional alert", &Config.ESPMenu.Alert);
                                ImGui::Checkbox(ICON_FA_CROSSHAIRS, "Aimline", "Show aim direction line", &Config.ESPMenu.Aimline);
                                ImGui::Checkbox(ICON_FA_CIRCLE, "Wallhack Yellow", "Use yellow wallhack tint", &Config.ExtraMenu.WallHack);
                                ImGui::Checkbox(ICON_FA_EYE_SLASH, "Stream Hide", "Hide the overlay from screenshots and recordings", &Config.ExtraMenu.HideRecording);
                                if (ImGui::Checkbox(ICON_FA_VIDEO, "Handcam Mode", "Hide the menu and hide from recordings", &Config.ExtraMenu.Handcam) && Config.ExtraMenu.Handcam) {
                                    Config.ExtraMenu.HideRecording = true;
                                    Config.ExtraMenu.ClearDisplay = true;
                                    showKeyboard = false;
                                    runtime_preview_menu::CollapseMenu(State);
                                }
                            }
                            ImGui::EndChild();

                            ImGui::SetCursorScreenPos(visual.adjustablePos);
                            if (ImGui::BeginChild("ESP ADJUSTABLE", ImVec2(childWidth, visual.adjustableH), true, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse)) {
                                
                                int boxType = (int)Config.ESPMenu.BoxType;
                                static const char *boxTypes[] = {"Fill", "Outline", "Corner", "3D"};                               
                                if (ImGui::Combo(ICON_FA_SQUARE, "Box Type", "Select ESP box style", &boxType, boxTypes, IM_ARRAYSIZE(boxTypes))) Config.ESPMenu.BoxType = (EspBoxType)boxType;
                                
                                int lineTarget = (int)Config.ESPMenu.Target;
                                static const char *linePositions[] = {"Top", "Mid", "Bottom"};                              
                                if (ImGui::Combo(ICON_FA_EYE, "Line Position", "Select ESP line starts", &lineTarget, linePositions, IM_ARRAYSIZE(linePositions))) Config.ESPMenu.Target = (LineTarget)lineTarget;
                                
                                int healthPos = (int)Config.ESPMenu.HealthPosition;
                                static const char *healthPositions[] = {"Top", "Side"};                               
                                if (ImGui::Combo(ICON_FA_HEART, "Health Position", "Select health displayed", &healthPos, healthPositions, IM_ARRAYSIZE(healthPositions))) Config.ESPMenu.HealthPosition = (EspHealthPosition)healthPos;
                            }
                            ImGui::EndChild();

                            ImGui::SetCursorScreenPos(visual.previewPos);                           
                            if (ImGui::BeginChild("VISUAL PREVIEW", ImVec2(childWidth, visual.previewH), true)) {
                                VisualPreview(Config.ESPMenu.Box, Config.ESPMenu.Skeleton, Config.ESPMenu.Health, Config.ESPMenu.Name, Config.ESPMenu.Distance);
                            }
                            ImGui::EndChild();
                        }

                        if (Tab == 3)
                        {
                            const TwoColumnLayout aimbot = TwoColumns(childWidth, childHeight, columnGap);
                            
                            ImGui::SetCursorScreenPos(aimbot.left);
                            if (ImGui::BeginChild("AIMBOT", aimbot.size, true)) {
                                ImGui::Checkbox(ICON_FA_CROSSHAIRS, "Aimbot 360", "Lock target around full view", &Config.Aim.Aimbot360);
                                ImGui::Checkbox(ICON_FA_BULLSEYE, "Aim Assist", "Assist aim movement toward target", &Config.Aim.AimSilent);
                                ImGui::Checkbox(ICON_FA_LOCATION_ARROW, "Bullet Track", "Track bullets toward target", &Config.Aim.AimSilent);
                                {
                                    auto tr = PhantomTrigger::GetSettings();
                                    if (ImGui::Checkbox(ICON_FA_BOLT, "Triggerbot", "Fire automatically when crosshair is on an enemy", &tr.enabled)
                                        && tr.enabled)
                                        RequestTriggerInitialization();
                                    static const char* trModes[] = {"Both", "ADS Only"};
                                    int trMode = tr.mode == PhantomTrigger::Mode::ADSOnly ? 1 : 0;
                                    if (ImGui::Combo(ICON_FA_CROSSHAIRS, "Triggerbot Mode", "When triggerbot can fire", &trMode, trModes, IM_ARRAYSIZE(trModes)))
                                        tr.mode = trMode == 1 ? PhantomTrigger::Mode::ADSOnly : PhantomTrigger::Mode::Both;
                                    ImGui::Checkbox(ICON_FA_CIRCLE, "Trigger Dot", "Show triggerbot dot crosshair", &tr.showDot);
                                    static const char* trDelayModes[] = {"Custom", "Randomized"};
                                    int trDelayMode = tr.delayMode == PhantomTrigger::DelayMode::Randomized ? 1 : 0;
                                    if (ImGui::Combo(ICON_FA_CLOCK, "Trigger Delay Mode", "Custom delay or random 10-30ms", &trDelayMode, trDelayModes, IM_ARRAYSIZE(trDelayModes)))
                                        tr.delayMode = trDelayMode == 1 ? PhantomTrigger::DelayMode::Randomized : PhantomTrigger::DelayMode::Custom;
                                    if (tr.delayMode == PhantomTrigger::DelayMode::Custom) {
                                        int dMin = tr.delayMinMs < 0 ? tr.delayMaxMs : tr.delayMinMs;
                                        int dMax = tr.delayMaxMs;
                                        ImGui::SliderInt("Trigger Delay Min", &dMin, 0, 1000, "%d ms");
                                        ImGui::SliderInt("Trigger Delay Max", &dMax, 0, 1000, "%d ms");
                                        tr.delayMinMs = dMin; tr.delayMaxMs = dMax;
                                    }
                                    PhantomTrigger::SetSettings(tr);
                                    ImGui::TextDisabled("Status: %s", PhantomTrigger::DecisionStatusText(PhantomTrigger::GetDecisionStatus()));
                                    if (PhantomTrigger::GetRuntimeStatus() == PhantomTrigger::RuntimeStatus::WaitingForBinaryVerification &&
                                        ImGui::Button("Retry trigger setup"))
                                        RequestTriggerInitialization();
                                    auto& dotA = TriggerDotStyle::appearance;
                                    ImGui::SliderFloat("Dot Size", &dotA.radius, 1.0f, 12.0f, "%.1f");
                                    ImGui::SliderFloat("Dot Opacity", &dotA.opacity, 0.1f, 1.0f, "%.2f");
                                    TriggerDotStyle::Normalize(dotA);
                                }
                                ImGui::SliderFloat("Aim Assist Size", &Config.Aim.AimAssistSize, 0.0f, 100.0f, "%.0f");
                                ImGui::SliderFloat("FOV Size", &Config.Aim.Cross, 0.0f, 180.0f, "%.0f");
                            }
                            ImGui::EndChild();

                            ImGui::SetCursorScreenPos(aimbot.right);
                            if (ImGui::BeginChild("COMBAT OPTIONS", aimbot.size, true)) {
                                static const char *priorities[] = {"Closest", "Lowest Health", "Nearest"};
                                int by = (int)Config.Aim.By;                               
                                if (ImGui::Combo(ICON_FA_CROSSHAIRS, "Target Priority", "Select targets prioritized", &by, priorities, IM_ARRAYSIZE(priorities))) Config.Aim.By = (EAim)by;

                                static const char *targets[] = {"Head", "Chest", "Body"};
                                int target = (int)Config.Aim.Target;                               
                                if (ImGui::Combo(ICON_FA_CROSSHAIRS, "Location", "Select aim on target", &target, targets, IM_ARRAYSIZE(targets))) Config.Aim.Target = (EAimTarget)target;

                                static const char *points[] = {"Neck", "Chest", "Pelvis"}; 
                                int trigger = (int)Config.Aim.Trigger;                                                  
                                if (ImGui::Combo(ICON_FA_CROSSHAIRS, "Multi-Point", "Select hit points", &trigger, points, IM_ARRAYSIZE(points))) Config.Aim.Trigger = (EAimTrigger)trigger;
                            }
                            ImGui::EndChild();
                        }

                        if (Tab == 4)
                        {
                            const MemoryLayout memory = MemoryGrid(childWidth, childHeight, columnGap);
                            
                            ImGui::SetCursorScreenPos(memory.left);
                            if (ImGui::BeginChild("MEMORY HACKS", memory.size, true)) {
                                ImGui::Checkbox(ICON_FA_CROSSHAIRS, "Hitbox", "Expand enemy hit detection", &Config.ExtraMenu.Hit);
                                if (Config.ExtraMenu.Hit) {
                                    ImGui::SliderFloat("Hitbox Size", &Config.ExtraMenu.HitboxScale, hitbox::minimumScale, hitbox::maximumScale, "%.2fx");
                                    Config.ExtraMenu.HitboxScale = hitbox::NormalizeScale(Config.ExtraMenu.HitboxScale);
                                    hitbox::Publish(Config.ExtraMenu.Hit, Config.ExtraMenu.HitboxScale);
                                    if (!hitbox::available.load())
                                        ImGui::TextDisabled("%s", hitbox::status.load() == hitbox::Status::Waiting ? "Waiting for game hit checks" : "Hitbox unavailable for this build");
                                }
                                ImGui::Checkbox(ICON_FA_MAGIC, "No Recoil", "Reduce weapon recoil", &Config.ExtraMenu.Recoil);
                                ImGui::Checkbox(ICON_FA_BULLSEYE, "No Spread", "Tighten bullet spread", &Config.ExtraMenu.Spread);
                                ImGui::Checkbox(ICON_FA_EYE, "No Shake", "Reduce camera shake", &Config.ExtraMenu.Shake);
                                ImGui::Checkbox(ICON_FA_FIRE, "No Overheat", "Prevent weapon overheat", &Config.ExtraMenu.Rpd);
                                ImGui::Checkbox(ICON_FA_BOLT, "Firerate", "Increase weapon fire speed", &Config.ExtraMenu.Fire);
                                ImGui::Checkbox(ICON_FA_SYNC, "Fast Reload", "Reduce reload time", &Config.ExtraMenu.Reload);
                                ImGui::Checkbox(ICON_FA_SEARCH, "Fast Scope", "Speed up aim scope", &Config.ExtraMenu.Scope);
                                ImGui::Checkbox(ICON_FA_RANDOM, "Quick Switch", "Switch weapons faster", &Config.ExtraMenu.Switch);
                                ImGui::Checkbox(ICON_FA_UNLOCK, "Unlock Attachments", "Unlock all weapon attachments", &Config.ExtraMenu.Attachment);
                                ImGui::Checkbox(ICON_FA_UNLOCK, "Unlock Blueprints", "Unlock weapon blueprints", &Config.ExtraMenu.Blueprints);
                                {
                                    ImGui::TextColored(ImVec4(0.78f, 0.75f, 0.86f, 1.f), "Blueprint tier filter: %s", BlueprintTierFilter::Preview().c_str());
                                    bool allBp = BlueprintTierFilter::GetMask() == 0;
                                    if (ImGui::Checkbox("All blueprints", &allBp)) BlueprintTierFilter::SetMask(0);
                                    bool mythicBp = BlueprintTierFilter::HasSelection(BlueprintTierFilter::Mythic);
                                    if (ImGui::Checkbox("Mythic blueprints", &mythicBp)) BlueprintTierFilter::Toggle(BlueprintTierFilter::Mythic);
                                    bool legendaryBp = BlueprintTierFilter::HasSelection(BlueprintTierFilter::Legendary);
                                    if (ImGui::Checkbox("Legendary blueprints", &legendaryBp)) BlueprintTierFilter::Toggle(BlueprintTierFilter::Legendary);
                                    bool epicBp = BlueprintTierFilter::HasSelection(BlueprintTierFilter::Epic);
                                    if (ImGui::Checkbox("Epic blueprints", &epicBp)) BlueprintTierFilter::Toggle(BlueprintTierFilter::Epic);
                                    bool commonBp = BlueprintTierFilter::HasSelection(BlueprintTierFilter::Common);
                                    if (ImGui::Checkbox("Common blueprints", &commonBp)) BlueprintTierFilter::Toggle(BlueprintTierFilter::Common);
                                }
                                ImGui::Checkbox(ICON_FA_SHIELD, "Weapon Kinetic", "Enable kinetic weapon option", &Config.ExtraMenu.Kinetic);
                            }
                            ImGui::EndChild();

                            ImGui::SetCursorScreenPos(memory.battlePos);
                            if (ImGui::BeginChild("BATTLE ROYALE", ImVec2(childWidth, memory.battleH), true)) {
                                ImGui::Checkbox(ICON_FA_BOLT, "No Sprint Fire Delay", "Fire right after sprinting", &Config.ExtraMenu.NoSprintFire);
                                ImGui::Checkbox(ICON_FA_ARROW_DOWN, "No Crouch", "Block crouch", &Config.ExtraMenu.NoCrouch);
                                ImGui::BeginDisabled(!slide_fatigue::available.load());
                                if (ImGui::Checkbox(ICON_FA_FORWARD, "No Slide Fatigue", "Remove slide fatigue", &Config.ExtraMenu.NoSlideFatigue))
                                    slide_fatigue::Publish(Config.ExtraMenu.NoSlideFatigue);
                                ImGui::EndDisabled();
                                if (!slide_fatigue::available.load() && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
                                    ImGui::SetTooltip("Unavailable for this game build");
                                ImGui::BeginDisabled(!pickup::available.load());
                                const bool fastPickupChanged = ImGui::Checkbox(ICON_FA_HAND_HOLDING, "Fast Pickup", "Pick up items faster", &Config.ExtraMenu.FastPickup);
                                const bool pickupRangeChanged = ImGui::SliderFloat("Pickup Range", &Config.ExtraMenu.PickupRange, pickup::defaultRange, pickup::maximumRange, "%.2fx");
                                ImGui::EndDisabled();
                                if (fastPickupChanged || pickupRangeChanged)
                                    pickup::Publish(Config.ExtraMenu.FastPickup, Config.ExtraMenu.PickupRange);
                                if (!pickup::available.load() && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
                                    ImGui::SetTooltip("Unavailable for this game build");
                                ImGui::Checkbox(ICON_FA_FORWARD, "Fast Dive", "Speed up dive movement", &Config.ExtraMenu.Diving);
                                ImGui::Checkbox(ICON_FA_ARROW_DOWN, "No Parachute", "Skip parachute deploy", &Config.ExtraMenu.Parachute);
                                ImGui::Checkbox(ICON_FA_EYE_SLASH, "Anti Flashbang", "Reduce flash effect", &Config.ExtraMenu.Flash);
                            }
                            ImGui::EndChild();

                            ImGui::SetCursorScreenPos(memory.sliderPos);
                            if (ImGui::BeginChild("MOVEMENT SLIDERS", ImVec2(childWidth, memory.sliderH), true)) {
                                ImGui::SliderFloat("Slide Distance", &SlideRange, 0.0f, 30.0f, "%.1f");
                                ImGui::SliderFloat("SpeedHack", &speedHackMultiplier, 0.5f, 2.0f, "%.1fx");
                                ImGui::SliderFloat("High Jump", &jumpHeightMultiplier, 0.5f, 5.0f, "%.2fx");
                            }
                            ImGui::EndChild();
                        }

                        if (Tab == 5)
                        {
                            if (ImGui::BeginChild("WEAPON SKINS", ImVec2(contentRegion.x, childHeight), true)) {
                                SkinContent(0);
                            }
                            ImGui::EndChild();
                        }

                        if (Tab == 6)
                        {
                            if (ImGui::BeginChild("CHARACTER SKINS", ImVec2(contentRegion.x, childHeight), true)) {
                                SkinContent(1);
                            }
                            ImGui::EndChild();
                        }

                        if (Tab == 7)
                        {
                            if (ImGui::BeginChild("WATCH SKINS", ImVec2(contentRegion.x, childHeight), true)) {
                                SkinContent(2);
                            }
                            ImGui::EndChild();
                        }

                        if (Tab == 8)
                        {
                            if (ImGui::BeginChild("DEADBOX SKINS", ImVec2(contentRegion.x, childHeight), true)) {
                                SkinContent(3);
                            }
                            ImGui::EndChild();
                        }

                        if (Tab == 9)
                        {
                            if (ImGui::BeginChild("PLANE SKINS", ImVec2(contentRegion.x, childHeight), true)) {
                                SkinContent(4);
                            }
                            ImGui::EndChild();
                        }

                        if (Tab == 10)
                        {
                            if (ImGui::BeginChild("CAMO", ImVec2(contentRegion.x, childHeight), true)) {
                                SkinContent(5);
                            }
                            ImGui::EndChild();
                        }

                        if (Tab == 11)
                        {
                            if (ImGui::BeginChild("SNOWBOARD SKINS", ImVec2(contentRegion.x, childHeight), true)) {
                                SkinContent(6);
                            }
                            ImGui::EndChild();
                        }

                        if (Tab == 12)
                        {
                            const MiscLayout misc = MiscGrid(contentRegion, childHeight, uiScale);
                            static int activeFilter = 0;
                            
                            ImGui::SetCursorScreenPos(misc.leftPos);
                            const char *filters[] = {"ALL", "ADDED", "REMOVED", "FIXED"};
                            const char *filterIcons[] = {"", ICON_FA_PLUS, ICON_FA_MINUS, ICON_FA_WRENCH};
                            const ImU32 colors[] = {Theme::GetAccentU32(), IM_COL32(64, 235, 135, 255), IM_COL32(255, 82, 98, 255), IM_COL32(83, 150, 255, 255)};
                            
                            if (ImGui::BeginChild("CHANGELOG", ImVec2(misc.leftW, misc.height), true, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse)) {
                                const float pillW = MiscFilterWidth(uiScale);
                                for (int i = 0; i < 4; ++i) {
                                    if (i > 0) ImGui::SameLine(0.0f, 8.0f * uiScale);
                                    char id[32]; std::snprintf(id, sizeof(id), "##misc_filter_%d", i);
                                    if (MiscFilterPill(id, filterIcons[i], filters[i], activeFilter == i, ImVec2(pillW, 31.0f * uiScale), colors[i], uiScale)) activeFilter = i;
                                }
                                
                                ImGui::Dummy(ImVec2(1.0f, 16.0f * uiScale));
                                
                                if (activeFilter == 0 || activeFilter == 1) {
                                    MiscFeedItem("ADDED", "Separated Weapon, Character, Deadbox, and Misc into real sidebar tabs.", "March 10, 2026", ICON_FA_PLUS, colors[1], uiScale);
                                    MiscFeedItem("ADDED", "Added popup focus dimming so active modals stand out from the rest of the UI.", "March 10, 2026", ICON_FA_PLUS, colors[1], uiScale);
                                    MiscFeedItem("ADDED", "Added icons to the Info popup and PHP / Dollars columns to the Pricelist popup.", "March 10, 2026", ICON_FA_PLUS, colors[1], uiScale);
                                    MiscFeedItem("ADDED", "Added V39 loading scanner animation with synchronized status cards.", "March 11, 2026", ICON_FA_PLUS, colors[1], uiScale);
                                    MiscFeedItem("ADDED", "Added dynamic device, memory, package, and license information on Home.", "March 11, 2026", ICON_FA_PLUS, colors[1], uiScale);
                                }
                                
                                if (activeFilter == 0 || activeFilter == 3) {
                                    MiscFeedItem("FIXED", "Fixed silent aim not working with some sniper rifles.", "March 08, 2026", ICON_FA_WRENCH, colors[3], uiScale);
                                    MiscFeedItem("FIXED", "Fixed pricelist cart buttons not rendering on some icon fonts.", "March 08, 2026", ICON_FA_WRENCH, colors[3], uiScale);
                                    MiscFeedItem("FIXED", "Fixed mobile header title drifting away from selected sidebar text.", "March 08, 2026", ICON_FA_WRENCH, colors[3], uiScale);
                                    MiscFeedItem("FIXED", "Fixed Home footer expiry using a hardcoded no-expiry value.", "March 08, 2026", ICON_FA_WRENCH, colors[3], uiScale);
                                    MiscFeedItem("FIXED", "Fixed combo fields using old full-width V36 row styling.", "March 08, 2026", ICON_FA_WRENCH, colors[3], uiScale);
                                }
                                
                                if (activeFilter == 0 || activeFilter == 2) {
                                    MiscFeedItem("REMOVED", "Removed old legacy aim key system.", "March 03, 2026", ICON_FA_MINUS, colors[2], uiScale);
                                    MiscFeedItem("REMOVED", "Removed red wallhack from the Visual tab.", "March 03, 2026", ICON_FA_MINUS, colors[2], uiScale);
                                    MiscFeedItem("REMOVED", "Removed camo test controls from Memory.", "March 03, 2026", ICON_FA_MINUS, colors[2], uiScale);
                                    MiscFeedItem("REMOVED", "Removed activation detail card below Pricelist.", "March 03, 2026", ICON_FA_MINUS, colors[2], uiScale);
                                    MiscFeedItem("REMOVED", "Removed duplicate header title mapping from Main.cpp.", "March 03, 2026", ICON_FA_MINUS, colors[2], uiScale);
                                }
                            }
                            ImGui::EndChild();

                            ImGui::SetCursorScreenPos(misc.rightPos);
                            if (ImGui::BeginChild("PRICELIST", ImVec2(misc.rightW, misc.height), true, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse)) {
                                PriceHeader(uiScale);
                                PriceRow("1 Day", "PHP 50", "$1.00", uiScale);
                                PriceRow("3 Days", "PHP 100", "$2.00", uiScale);
                                PriceRow("7 Days", "PHP 150", "$4.00", uiScale);
                                PriceRow("14 Days", "PHP 280", "$7.00", uiScale);
                                PriceRow("30 Days", "PHP 600", "$15.00", uiScale);
                                PriceRow("60 Days", "PHP 1,000", "$28.00", uiScale);
                                PriceRow("90 Days", "PHP 1,250", "$66.00", uiScale);
                                PriceRow("Lifetime", "PHP 2,000", "$150.00", uiScale);
                            }
                            ImGui::EndChild();
                        }

                        ImGui::PopStyleVar();
                        
                        if (pushedContentFont) {
                            ImGui::PopFont();
                        }
                    }
                    ImGui::EndChild();
                    
                    runtime_preview_menu::ResetPopupFocusWindow();
                    runtime_preview_menu::DrawPopupBackdropFocusLayer(ImGui::GetForegroundDrawList());

                    Footer(DrawList, contentMin, contentMax, footerHeight, uiScale);

                }

                if (Config.ExtraMenu.WallHack) {
                    Patches.A1.Modify();
                } else {
                    Patches.A1.Restore();
                }
                if (Config.ExtraMenu.NoCrouch) {
                    Patches.NoCrouch.Modify();
                } else {
                    Patches.NoCrouch.Restore();
                }
            }
            ImGui::PopStyleVar(2);
            ImGui::End();
            ImGui::PopStyleVar();
        }

        ImGui::PopStyleVar();
    }

    if (fromOverlay)
    {
        io->MouseDown[0] = g_OverlayDown;
        io->MousePos = MapMenuInput(g_OverlayX, g_OverlayY, width, height, menuScale);
    }
    else
    {
        auto Input_get_touchCount = (int (*)())(Class_Input_get_touchCount);
        if (m_unity && Config.ImGuiMenu.thiz != 0 && Input_get_touchCount != nullptr && Input_get_touchCount() > 0)
        {
            auto Input_GetTouch = (Touch(*)(uintptr_t, int))(Class_Input_GetTouch);
            auto Input_get_mousePosition = (Vector3(*)(uintptr_t))(Class_Input_get_mousePosition);
            if (Input_GetTouch == nullptr || Input_get_mousePosition == nullptr)
            {
                io->MouseDown[0] = false;
            }
            else
            {
                const Touch touch = Input_GetTouch(Config.ImGuiMenu.thiz, 0);
                const Vector3 mouse = Input_get_mousePosition(Config.ImGuiMenu.thiz);
                const ImVec2 menuInput = MapMenuInput(
                    mouse.x,
                    static_cast<float>(height) - mouse.y,
                    width,
                    height,
                    menuScale);
                switch (touch.m_Phase)
                {
                    case TouchPhase::Began:
                    case TouchPhase::Stationary:
                        io->MouseDown[0] = true;
                        io->MousePos = menuInput;
                        break;
                    case TouchPhase::Ended:
                    case TouchPhase::Canceled:
                        io->MouseDown[0] = false;
                        io->MousePos = menuInput;
                        break;
                    case TouchPhase::Moved:
                        io->MousePos = menuInput;
                        break;
                    default:
                        break;
                }
            }
        }
        else
        {
            io->MouseDown[0] = false;
        }
    }

    ImGui::EndFrame();
    ImGui::Render();

    ScaleMenuDrawData(width, height, menuScale);

    if (fromOverlay)
    {
        PrependEspFrame(ImGui::GetDrawData(), width, height);
        glClear(GL_COLOR_BUFFER_BIT);
    }

    UpdateTouchRect(width, height, menuScale);

    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

int hook_eglSwapBuffers(void *dpy, void *surface)
{
    if (g_QuerySurfaceFn == nullptr || g_CallOldSwapFn == nullptr)
        return 0;

    g_QuerySurfaceFn(dpy, surface, kEglWidthAttribute, &g_GlWidth);
    g_QuerySurfaceFn(dpy, surface, kEglHeightAttribute, &g_GlHeight);

    if (g_GlWidth <= 0 || g_GlHeight <= 0)
        return g_CallOldSwapFn(dpy, surface);

    if (g_OverlayMode.load(std::memory_order_relaxed))
    {
        UpdateEspFrame(g_GlWidth, g_GlHeight);
        return g_CallOldSwapFn(dpy, surface);
    }

    RenderOverlayFrame(g_GlWidth, g_GlHeight, false);
    return g_CallOldSwapFn(dpy, surface);
}

void Anogs_Thread()
{
    InitializeProtection();
}

void* ASkinThread(void*)
{
    BP_TH(nullptr);
    return nullptr;
}

void Unity_Thread()
{
    while (!m_unity)
    {
        m_unity = Tools::GetBaseAddress("libunity.so");
        sleep(1);
    }
    LOGI("libunity.so: %p", m_unity);

    UpdateAllOffset();

    MemoryPatch::createWithHex("libunity.so", 0x5698664, "00 00 80 D2 C0 03 5F D6").Modify();
    MemoryPatch::createWithHex("libunity.so", 0xA050F60, "00 00 80 D2 C0 03 5F D6").Modify();

    Patches.A1 = MemoryPatch::createWithHex("libunity.so", 0x51EC608, "1F 20 03 D5 E0 03 13 AA");
    Patches.NoCrouch = MemoryPatch::createWithHex("libunity.so", 0x54A83A4, "00 00 80 D2 C0 03 5F D6");

    DobbyHook((void *)getAbsoluteAddress("libunity.so", 0xD5319D4), (void *)&WeaponFireComponent_Instant_CreateBulletLine, (void **)&oWeaponFireComponent_Instant_CreateBulletLine);
    DobbyHook((void *)getAbsoluteAddress("libunity.so", 0xD53DA64), (void *)&WeaponFireComponent_Instant_CreateBulletProjectile, (void **)&oWeaponFireComponent_Instant_CreateBulletProjectile);

    InitializeAllHooks();
    BlueprintEquipment::Install();
    InstallMythicAttachmentCollectorsFresh(m_unity);
    RequestNativeFeatureInit();
    RequestTriggerInitialization();
    TryInitEglBridge();
}

__attribute__((constructor))
void lib_main()
{
    pthread_t ASkin;
    pthread_create(&ASkin, 0, ASkinThread, 0);
}

JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM* vm, void* reserved)
{
    jvm = vm;
    VM = vm;

    std::thread(Unity_Thread).detach();
    std::thread(Anogs_Thread).detach();

    return JNI_VERSION_1_6;
}

extern "C" JNIEXPORT void JNICALL
Java_com_android_support_OverlayView_init(JNIEnv *, jclass)
{
    std::lock_guard<std::mutex> lock(g_ImGuiMutex);
    if (!g_App || ImGui::GetCurrentContext() == nullptr)
        return;
}

extern "C" JNIEXPORT void JNICALL
Java_com_android_support_OverlayView_resize(JNIEnv *, jclass, jint width, jint height)
{
    std::lock_guard<std::mutex> lock(g_ImGuiMutex);
    g_OverlayWidth = width;
    g_OverlayHeight = height;
    glViewport(0, 0, width, height);
}

extern "C" JNIEXPORT void JNICALL
Java_com_android_support_OverlayView_step(JNIEnv *, jobject)
{
    int width = 0;
    int height = 0;
    {
        std::lock_guard<std::mutex> lock(g_ImGuiMutex);
        width = g_OverlayWidth;
        height = g_OverlayHeight;
    }
    RenderOverlayFrame(width, height, true);
}

extern "C" JNIEXPORT void JNICALL
Java_com_android_support_OverlayView_shutdown(JNIEnv *, jclass)
{
    std::lock_guard<std::mutex> lock(g_ImGuiMutex);
    g_OverlayMode.store(false, std::memory_order_relaxed);
    g_OverlayDown = false;
    g_OverlayWidth = 0;
    g_OverlayHeight = 0;
    g_OverlayBackend = false;
    g_TouchX = g_TouchY = g_TouchW = g_TouchH = 0;
    g_EspFrame.reset();
    g_EspFrameWidth = g_EspFrameHeight = 0;

    if (g_App && ImGui::GetCurrentContext() != nullptr)
    {
        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplAndroid_Shutdown();
        ImGui::DestroyContext();
        g_App = false;
    }
}

extern "C" JNIEXPORT void JNICALL
Java_com_android_support_OverlayView_touch(
    JNIEnv *, jclass, jboolean down, jfloat x, jfloat y)
{
    std::lock_guard<std::mutex> lock(g_ImGuiMutex);
    g_OverlayDown = down == JNI_TRUE;
    g_OverlayX = x;
    g_OverlayY = y;
}

extern "C" JNIEXPORT jstring JNICALL
Java_com_android_support_OverlayView_getWindowRect(JNIEnv *env, jclass)
{
    std::lock_guard<std::mutex> lock(g_ImGuiMutex);
    char rect[64] = {};
    std::snprintf(rect, sizeof(rect), "%d|%d|%d|%d", g_TouchX, g_TouchY, g_TouchW, g_TouchH);
    return env->NewStringUTF(rect);
}
