#pragma once

#include <atomic>
#include <jni.h>

extern std::atomic_bool g_StreamHide;
extern std::atomic_bool g_OverlayMode;

bool ApplyStreamHide(JNIEnv *env, jobject view, bool enabled);


