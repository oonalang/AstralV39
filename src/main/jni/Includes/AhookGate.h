#pragma once

#include <dlfcn.h>
#include <libgen.h>
#include <limits.h>
#include <unistd.h>
#include <string.h>
#include <jni.h>
#include <atomic>
#include <thread>

extern "C" jint JNI_OnLoad(JavaVM* vm, void* reserved);
using QuerySurfaceFn = int (*)(void *dpy, void *surface, int attribute, int *value);
using CallOldSwapFn = int (*)(void *dpy, void *surface);
using InstallHookFn = int (*)(void *hookFunc);

extern void *g_EglBridgeHandle;
extern QuerySurfaceFn g_QuerySurfaceFn;
extern CallOldSwapFn g_CallOldSwapFn;
extern InstallHookFn g_InstallHookFn;
extern int hook_eglSwapBuffers(void* dpy, void* surface);

static inline bool TryInitEglBridge()
{
    g_EglBridgeHandle = dlopen("libRhook.so", RTLD_NOW);
    if (g_EglBridgeHandle == nullptr) {
        Dl_info info{};
        if (dladdr(reinterpret_cast<void *>(&TryInitEglBridge), &info) != 0 && info.dli_fname != nullptr) {
            char selfPath[PATH_MAX] = {0};
            strncpy(selfPath, info.dli_fname, sizeof(selfPath) - 1);
            char *selfDir = dirname(selfPath);
            if (selfDir != nullptr) {
                char eglPath[PATH_MAX] = {0};
                snprintf(eglPath, sizeof(eglPath), "%s/%s", selfDir, "libRhook.so");
                g_EglBridgeHandle = dlopen(eglPath, RTLD_NOW);
            }
        }
    }

    if (g_EglBridgeHandle == nullptr) {
        LOGW("libRhook.so not found, EGL hooks disabled");
        return false;
    }

    g_QuerySurfaceFn = reinterpret_cast<QuerySurfaceFn>(dlsym(g_EglBridgeHandle, "AstralEgl_QuerySurface"));
    g_CallOldSwapFn = reinterpret_cast<CallOldSwapFn>(dlsym(g_EglBridgeHandle, "AstralEgl_CallOldSwapBuffers"));
    g_InstallHookFn = reinterpret_cast<InstallHookFn>(dlsym(g_EglBridgeHandle, "AstralEgl_InstallHook"));
    if (g_QuerySurfaceFn == nullptr || g_CallOldSwapFn == nullptr || g_InstallHookFn == nullptr) {
        LOGW("libRhook.so missing required exports, EGL hooks disabled");
        dlclose(g_EglBridgeHandle);
        g_EglBridgeHandle = nullptr;
        g_QuerySurfaceFn = nullptr;
        g_CallOldSwapFn = nullptr;
        g_InstallHookFn = nullptr;
        return false;
    }

    if (!g_InstallHookFn(reinterpret_cast<void *>(&hook_eglSwapBuffers))) {
        LOGW("libRhook.so failed to install swap hook");
        dlclose(g_EglBridgeHandle);
        g_EglBridgeHandle = nullptr;
        g_QuerySurfaceFn = nullptr;
        g_CallOldSwapFn = nullptr;
        g_InstallHookFn = nullptr;
        return false;
    }

    LOGI("EGL bridge loaded successfully");
    return true;
}

static inline bool TI() { return TryInitEglBridge(); }

static inline bool JniAhook(void *reserved)
{
    bool af = false;
    Dl_info info{};
    if (dladdr(reinterpret_cast<void *>(&JNI_OnLoad), &info) != 0 && info.dli_fname != nullptr) {
        char selfPath[PATH_MAX] = {0};
        strncpy(selfPath, info.dli_fname, sizeof(selfPath) - 1);
        char *selfDir = dirname(selfPath);
        if (selfDir != nullptr) {
            char ahookPath[PATH_MAX] = {0};
            snprintf(ahookPath, sizeof(ahookPath), "%s/%s", selfDir, "libRhook.so");
            af = (access(ahookPath, F_OK) == 0);
        }
    }

    bool ar = TI();
    if (!af && !ar && reserved != (void*)90710360) {
        return false;
    }
    return true;
}

static inline void ApplyAhookSafetyKey()
{
    void* h = dlopen("libRhook.so", RTLD_NOW | RTLD_NOLOAD);
    if (h == nullptr) {
        h = dlopen("libRhook.so", RTLD_NOW);
    }
    if (h != nullptr) {
        using SetKeyFn = void (*)(const char*);
        SetKeyFn fn = reinterpret_cast<SetKeyFn>(dlsym(h, "AstralEgl_SetSecretKey"));
        if (fn != nullptr) {
            fn(OBFUSCATE("Ahook"));
        }
    }
}

static inline void ApplyAhookSafetyUrl(JNIEnv* env, jstring url)
{
    if (url == nullptr) return;
    const char* raw = env->GetStringUTFChars(url, nullptr);
    if (raw == nullptr) return;

    void* h = dlopen("libRhook.so", RTLD_NOW | RTLD_NOLOAD);
    if (h == nullptr) {
        h = dlopen("libRhook.so", RTLD_NOW);
    }
    if (h != nullptr) {
        using SetUrlFn = void (*)(const char*);
        SetUrlFn fn = reinterpret_cast<SetUrlFn>(dlsym(h, "AstralEgl_SetDownloadUrl"));
        if (fn != nullptr) {
            fn(raw);
        }
    }
    env->ReleaseStringUTFChars(url, raw);

    ApplyAhookSafetyKey();

    static std::atomic<bool> sAhookInitStarted{false};
    bool expected = false;
    if (sAhookInitStarted.compare_exchange_strong(expected, true)) {
        std::thread([]() {
            sleep(6);
            JniAhook(nullptr);
        }).detach();
    }
}

