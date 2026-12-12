#include "StreamHide.h"

#include "../IL2CppSDKGenerator/IL2Cpp/Fake_dlfcn.h"

#include <cstdint>
#include <dlfcn.h>
#include <mutex>

std::atomic_bool g_StreamHide{false};
std::atomic_bool g_OverlayMode{false};

namespace {
constexpr uint32_t kSkipScreenshot = 0x40;
constexpr const char *kSetFlagsSymbol =
    "_ZN7android21SurfaceComposerClient11Transaction8setFlagsERKNS_2spINS_14SurfaceControlEEEjj";
constexpr const char *kGetControlSymbol =
    "_ZN7android51android_view_SurfaceControl_getNativeSurfaceControlEP7_JNIEnvP8_jobject";

struct SurfaceSp {
    void *ptr;
};

using FromJavaFn = void *(*)(JNIEnv *, jobject);
using ReleaseFn = void (*)(void *);
using CreateTxFn = void *(*)();
using ApplyTxFn = void (*)(void *);
using DeleteTxFn = void (*)(void *);
using GetControlFn = void *(*)(JNIEnv *, jobject);
using SetFlagsFn = void *(*)(void *, const SurfaceSp &, uint32_t, uint32_t);

struct SurfaceApi {
    void *androidLib = nullptr;
    void *runtimeLib = nullptr;
    void *runtimeMap = nullptr;
    void *guiLib = nullptr;
    void *guiMap = nullptr;
    FromJavaFn fromJava = nullptr;
    ReleaseFn release = nullptr;
    CreateTxFn create = nullptr;
    ApplyTxFn apply = nullptr;
    DeleteTxFn destroy = nullptr;
    GetControlFn getNativeControl = nullptr;
    SetFlagsFn setFlags = nullptr;
    std::once_flag fieldOnce;
    jfieldID nativeField = nullptr;

    SurfaceApi() {
        androidLib = dlopen("libandroid.so", RTLD_NOW | RTLD_LOCAL);
        if (androidLib == nullptr) {
            return;
        }

        fromJava = reinterpret_cast<FromJavaFn>(
            dlsym(androidLib, "ASurfaceControl_fromJava"));
        release = reinterpret_cast<ReleaseFn>(
            dlsym(androidLib, "ASurfaceControl_release"));
        create = reinterpret_cast<CreateTxFn>(
            dlsym(androidLib, "ASurfaceTransaction_create"));
        apply = reinterpret_cast<ApplyTxFn>(
            dlsym(androidLib, "ASurfaceTransaction_apply"));
        destroy = reinterpret_cast<DeleteTxFn>(
            dlsym(androidLib, "ASurfaceTransaction_delete"));

        getNativeControl = reinterpret_cast<GetControlFn>(
            dlsym(RTLD_DEFAULT, kGetControlSymbol));
        if (getNativeControl == nullptr) {
            runtimeLib = dlopen("libandroid_runtime.so", RTLD_NOW | RTLD_NOLOAD);
            if (runtimeLib != nullptr) {
                getNativeControl = reinterpret_cast<GetControlFn>(
                    dlsym(runtimeLib, kGetControlSymbol));
            }
        }
        if (getNativeControl == nullptr) {
            runtimeMap = dlopen_ex("libandroid_runtime.so", RTLD_NOW);
            if (runtimeMap != nullptr) {
                getNativeControl = reinterpret_cast<GetControlFn>(
                    dlsym_ex(runtimeMap, kGetControlSymbol));
            }
        }

        setFlags = reinterpret_cast<SetFlagsFn>(
            dlsym(RTLD_DEFAULT, kSetFlagsSymbol));
        if (setFlags == nullptr) {
            guiLib = dlopen("libgui.so", RTLD_NOW | RTLD_NOLOAD);
            if (guiLib != nullptr) {
                setFlags = reinterpret_cast<SetFlagsFn>(
                    dlsym(guiLib, kSetFlagsSymbol));
            }
        }
        if (setFlags == nullptr) {
            guiMap = dlopen_ex("libgui.so", RTLD_NOW);
            if (guiMap != nullptr) {
                setFlags = reinterpret_cast<SetFlagsFn>(
                    dlsym_ex(guiMap, kSetFlagsSymbol));
            }
        }
    }

    bool ready() const {
        return create != nullptr && apply != nullptr &&
               destroy != nullptr && setFlags != nullptr;
    }

    void *getControl(JNIEnv *env, jobject surface, bool &owned) {
        owned = false;
        if (fromJava != nullptr && release != nullptr) {
            void *control = fromJava(env, surface);
            owned = control != nullptr;
            return control;
        }
        if (getNativeControl != nullptr) {
            return getNativeControl(env, surface);
        }

        std::call_once(fieldOnce, [this, env, surface]() {
            jclass surfaceClass = env->GetObjectClass(surface);
            if (surfaceClass != nullptr) {
                nativeField = env->GetFieldID(surfaceClass, "mNativeObject", "J");
                env->DeleteLocalRef(surfaceClass);
            }
            if (env->ExceptionCheck()) {
                env->ExceptionClear();
                nativeField = nullptr;
            }
        });
        if (nativeField == nullptr) {
            return nullptr;
        }

        void *control = reinterpret_cast<void *>(static_cast<uintptr_t>(
            env->GetLongField(surface, nativeField)));
        if (env->ExceptionCheck()) {
            env->ExceptionClear();
            return nullptr;
        }
        return control;
    }
};
} // namespace

extern "C" JNIEXPORT void JNICALL
Java_com_android_support_Menu_notifyOverlayMode(JNIEnv *, jclass, jboolean active) {
    g_OverlayMode.store(active == JNI_TRUE, std::memory_order_relaxed);
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_android_support_OverlayView_isStreamHideEnabled(JNIEnv *, jclass) {
    return g_StreamHide.load(std::memory_order_relaxed) ? JNI_TRUE : JNI_FALSE;
}

bool ApplyStreamHide(JNIEnv *env, jobject view, bool enabled) {
    if (env == nullptr || view == nullptr) {
        return false;
    }

    jclass viewClass = env->GetObjectClass(view);
    if (viewClass == nullptr) {
        return false;
    }
    jmethodID getSurfaceControl = env->GetMethodID(
        viewClass, "getSurfaceControl", "()Landroid/view/SurfaceControl;");
    env->DeleteLocalRef(viewClass);
    if (getSurfaceControl == nullptr || env->ExceptionCheck()) {
        env->ExceptionClear();
        return false;
    }

    jobject surface = env->CallObjectMethod(view, getSurfaceControl);
    if (surface == nullptr || env->ExceptionCheck()) {
        env->ExceptionClear();
        if (surface != nullptr) {
            env->DeleteLocalRef(surface);
        }
        return false;
    }

    static SurfaceApi api;
    bool success = false;
    if (api.ready()) {
        bool owned = false;
        void *control = api.getControl(env, surface, owned);
        if (control != nullptr) {
            void *tx = api.create();
            if (tx != nullptr) {
                SurfaceSp controlRef{control};
                const uint32_t flags = enabled ? kSkipScreenshot : 0;
                api.setFlags(tx, controlRef, flags, kSkipScreenshot);
                api.apply(tx);
                api.destroy(tx);
                success = true;
            }
            if (owned && api.release != nullptr) {
                api.release(control);
            }
        }
    }
    env->DeleteLocalRef(surface);
    return success;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_android_support_OverlayView_applySkipScreenshot(
    JNIEnv *env, jobject view, jboolean enabled) {
    return ApplyStreamHide(env, view, enabled == JNI_TRUE) ? JNI_TRUE : JNI_FALSE;
}


