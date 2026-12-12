#ifndef FILEUTILS_H
#define FILEUTILS_H

#include <string>
#include <fstream>
#include <sstream>
#include <cstring>
#include <jni.h>
#include "Includes/Logger.h"
#include "Includes/Jni_Stuff.h"

extern JavaVM* VM;
extern char logintext[4096];

std::string GetFilesDirPath(JavaVM* vm) {
    JniEnvScope jni(vm);
    JNIEnv* env = jni.get();
    if (!env) {
        LOGE("Failed to get JNIEnv");
        return "";
    }

    jclass activityThreadClass = env->FindClass("android/app/ActivityThread");
    if (!activityThreadClass || ClearJniException(env)) {
        LOGE("Failed to find android/app/ActivityThread");
        return "";
    }

    jobject application = GetGlobalApplication(env, activityThreadClass);
    if (!application) {
        LOGE("Failed to get Application instance");
        env->DeleteLocalRef(activityThreadClass);
        return "";
    }

    jclass contextClass = env->GetObjectClass(application);
    if (!contextClass || ClearJniException(env)) {
        env->DeleteLocalRef(application);
        env->DeleteLocalRef(activityThreadClass);
        return "";
    }
    jmethodID getFilesDirMethod = env->GetMethodID(
        contextClass, "getFilesDir", "()Ljava/io/File;");
    if (!getFilesDirMethod || ClearJniException(env)) {
        env->DeleteLocalRef(contextClass);
        env->DeleteLocalRef(application);
        env->DeleteLocalRef(activityThreadClass);
        return "";
    }
    jobject filesDir = env->CallObjectMethod(application, getFilesDirMethod);
    if (!filesDir || ClearJniException(env)) {
        LOGE("Failed to get filesDir");
        env->DeleteLocalRef(contextClass);
        env->DeleteLocalRef(application);
        env->DeleteLocalRef(activityThreadClass);
        return "";
    }

    jclass fileClass = env->GetObjectClass(filesDir);
    if (!fileClass || ClearJniException(env)) {
        env->DeleteLocalRef(filesDir);
        env->DeleteLocalRef(contextClass);
        env->DeleteLocalRef(application);
        env->DeleteLocalRef(activityThreadClass);
        return "";
    }
    jmethodID getAbsolutePathMethod = env->GetMethodID(
        fileClass, "getAbsolutePath", "()Ljava/lang/String;");
    if (!getAbsolutePathMethod || ClearJniException(env)) {
        env->DeleteLocalRef(fileClass);
        env->DeleteLocalRef(filesDir);
        env->DeleteLocalRef(contextClass);
        env->DeleteLocalRef(application);
        env->DeleteLocalRef(activityThreadClass);
        return "";
    }
    jstring absolutePath = static_cast<jstring>(env->CallObjectMethod(filesDir, getAbsolutePathMethod));
    if (!absolutePath || ClearJniException(env)) {
        LOGE("Failed to get absolute path");
        env->DeleteLocalRef(fileClass);
        env->DeleteLocalRef(filesDir);
        env->DeleteLocalRef(contextClass);
        env->DeleteLocalRef(application);
        env->DeleteLocalRef(activityThreadClass);
        return "";
    }

    std::string path = CopyJString(env, absolutePath);
    env->DeleteLocalRef(activityThreadClass);
    env->DeleteLocalRef(application);
    env->DeleteLocalRef(contextClass);
    env->DeleteLocalRef(filesDir);
    env->DeleteLocalRef(fileClass);
    env->DeleteLocalRef(absolutePath);

    return path;
}

bool SaveLoginTextToFile(const char* logintext) {
    std::string filesDir = GetFilesDirPath(VM);
    if (filesDir.empty()) {
        return false;
    }

    std::string textfile = filesDir + "/codm.ini";
    std::ofstream file(textfile.c_str(), std::ios::out | std::ios::trunc);
    if (!file.is_open()) {
        return false;
    }

    file << logintext;
    file.close();
    return true;
}

bool LoadTextFromFile() {
    std::string filesDir = GetFilesDirPath(VM);
    if (filesDir.empty()) {
        return false;
    }

    std::string textfile = filesDir + "/codm.ini";
    std::ifstream file(textfile.c_str());
    std::stringstream buffer;

    if (file.is_open()) {
        buffer << file.rdbuf();
        file.close();
        const std::string value = buffer.str();
        strncpy(logintext, value.c_str(), sizeof(logintext) - 1);
        logintext[sizeof(logintext) - 1] = '\0';
        return true;
    }

    return false;
}

#endif
