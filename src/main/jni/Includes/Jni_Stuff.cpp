#include <jni.h>
#include "obfuscate.h"
#include "Logger.h"
#include "AhookGate.h"

extern "C" JNIEXPORT void JNICALL
Java_com_android_support_MainActivity_applyAhookSafetyUrl(JNIEnv* env, jclass, jstring url)
{
    ApplyAhookSafetyUrl(env, url);
}
