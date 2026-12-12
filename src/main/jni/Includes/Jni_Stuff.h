#pragma once

#include "../Substrate/json.hpp"
#include <jni.h>
#include <curl/curl.h>
#include <openssl/rsa.h>
#include <openssl/pem.h>
#include <openssl/md5.h>
#include <iomanip>
#include <sstream>
#include <ctime>

using json = nlohmann::json;
extern JavaVM* jvm;
inline std::string g_Token, g_Auth;
inline bool bValid = false;
inline std::string EXP = " ";
inline std::string usedKey = " ";
inline std::string mod_status = " ";
inline std::string max_dev = " ";
inline std::string userType = "Free";
inline int keyUserCount = 0;
inline time_t expiryTimestamp = 0;

inline time_t parseExpiryDate(const std::string& dateStr) {
    struct tm tm = {};
    std::istringstream ss(dateStr);
    ss >> std::get_time(&tm, "%Y-%m-%d");

    tm.tm_hour = 23;
    tm.tm_min = 59;
    tm.tm_sec = 59;

    return mktime(&tm);
}

class JniEnvScope final {
public:
    explicit JniEnvScope(JavaVM* vm) : vm_(vm) {
        if (vm_ == nullptr)
            return;

        const jint state = vm_->GetEnv(
            reinterpret_cast<void**>(&env_), JNI_VERSION_1_6);
        if (state == JNI_EDETACHED) {
            if (vm_->AttachCurrentThread(&env_, nullptr) == JNI_OK)
                attached_ = true;
            else
                env_ = nullptr;
        } else if (state != JNI_OK) {
            env_ = nullptr;
        }
    }

    ~JniEnvScope() {
        if (attached_ && vm_ != nullptr)
            vm_->DetachCurrentThread();
    }

    JNIEnv* get() const { return env_; }

private:
    JavaVM* vm_ = nullptr;
    JNIEnv* env_ = nullptr;
    bool attached_ = false;
};

inline bool ClearJniException(JNIEnv* env) {
    if (env == nullptr || !env->ExceptionCheck())
        return false;

    env->ExceptionClear();
    return true;
}

inline std::string CopyJString(JNIEnv* env, jstring value) {
    if (env == nullptr || value == nullptr || env->ExceptionCheck()) {
        ClearJniException(env);
        return {};
    }

    const char* chars = env->GetStringUTFChars(value, nullptr);
    if (chars == nullptr || ClearJniException(env))
        return {};

    std::string result(chars);
    env->ReleaseStringUTFChars(value, chars);
    return result;
}

inline jobject GetGlobalApplication(JNIEnv* env, jclass activityThreadClass) {
    if (env == nullptr || activityThreadClass == nullptr)
        return nullptr;

    jmethodID currentApplication = env->GetStaticMethodID(
        activityThreadClass,
        "currentApplication",
        "()Landroid/app/Application;");
    if (currentApplication != nullptr && !ClearJniException(env)) {
        jobject application = env->CallStaticObjectMethod(
            activityThreadClass, currentApplication);
        if (application != nullptr && !ClearJniException(env))
            return application;
        ClearJniException(env);
    }

    jmethodID currentThread = env->GetStaticMethodID(
        activityThreadClass,
        "currentActivityThread",
        "()Landroid/app/ActivityThread;");
    if (currentThread == nullptr || ClearJniException(env))
        return nullptr;

    jobject thread = env->CallStaticObjectMethod(activityThreadClass, currentThread);
    if (thread == nullptr || ClearJniException(env))
        return nullptr;

    jmethodID getApplication = env->GetMethodID(
        activityThreadClass,
        "getApplication",
        "()Landroid/app/Application;");
    if (getApplication == nullptr || ClearJniException(env)) {
        env->DeleteLocalRef(thread);
        return nullptr;
    }

    jobject application = env->CallObjectMethod(thread, getApplication);
    env->DeleteLocalRef(thread);
    if (application == nullptr || ClearJniException(env))
        return nullptr;

    return application;
}

inline std::string getExpiryCountdown() {
    if (expiryTimestamp == 0) {
        return "Unknown";
    }

    time_t now = time(nullptr);
    if (now > expiryTimestamp) {
        return "EXPIRED";
    }

    time_t diff = expiryTimestamp - now;
    int days = diff / (24 * 3600);
    diff = diff % (24 * 3600);
    int hours = diff / 3600;
    diff = diff % 3600;
    int minutes = diff / 60;
    int seconds = diff % 60;

    std::stringstream ss;
    ss << days << "d " << hours << "h " << minutes << "m " << seconds << "s";
    return ss.str();
}
inline JNIEnv* AttachCurrentThread3(JavaVM* vm) {
    JNIEnv* env = nullptr;
    if (vm->GetEnv(reinterpret_cast<void**>(&env), JNI_VERSION_1_6) != JNI_OK) {
        vm->AttachCurrentThread(&env, nullptr);
    }
    return env;
}

inline std::string GetAndroidID(JNIEnv *env, jobject context) {
    if (env == nullptr || context == nullptr)
        return {};

    jclass contextClass = env->FindClass("android/content/Context");
    if (contextClass == nullptr || ClearJniException(env))
        return {};
    jmethodID getContentResolverMethod = env->GetMethodID(
        contextClass, "getContentResolver", "()Landroid/content/ContentResolver;");
    if (getContentResolverMethod == nullptr || ClearJniException(env))
        return {};

    jclass settingSecureClass = env->FindClass("android/provider/Settings$Secure");
    if (settingSecureClass == nullptr || ClearJniException(env))
        return {};
    jmethodID getStringMethod = env->GetStaticMethodID(
        settingSecureClass, "getString",
        "(Landroid/content/ContentResolver;Ljava/lang/String;)Ljava/lang/String;");
    if (getStringMethod == nullptr || ClearJniException(env))
        return {};

    jobject resolver = env->CallObjectMethod(context, getContentResolverMethod);
    if (resolver == nullptr || ClearJniException(env))
        return {};
    jstring settingName = env->NewStringUTF("android_id");
    if (settingName == nullptr || ClearJniException(env)) {
        env->DeleteLocalRef(resolver);
        return {};
    }
    jstring value = static_cast<jstring>(env->CallStaticObjectMethod(
        settingSecureClass, getStringMethod, resolver, settingName));
    env->DeleteLocalRef(settingName);
    env->DeleteLocalRef(resolver);
    if (value == nullptr || ClearJniException(env))
        return {};

    std::string result = CopyJString(env, value);
    env->DeleteLocalRef(value);
    env->DeleteLocalRef(settingSecureClass);
    env->DeleteLocalRef(contextClass);
    return result;
}

inline bool isVipKey(const std::string& key) {
    return key.substr(0, 4) == "VIP-";
}

inline std::string GetDeviceModel(JNIEnv *env) {
    if (env == nullptr)
        return {};
    jclass buildClass = env->FindClass("android/os/Build");
    if (buildClass == nullptr || ClearJniException(env))
        return {};
    jfieldID modelId = env->GetStaticFieldID(buildClass, "MODEL", "Ljava/lang/String;");
    if (modelId == nullptr || ClearJniException(env))
        return {};
    auto str = static_cast<jstring>(env->GetStaticObjectField(buildClass, modelId));
    if (str == nullptr || ClearJniException(env))
        return {};
    std::string result = CopyJString(env, str);
    env->DeleteLocalRef(str);
    env->DeleteLocalRef(buildClass);
    return result;
}

inline std::string GetDeviceBrand(JNIEnv *env) {
    if (env == nullptr)
        return {};
    jclass buildClass = env->FindClass("android/os/Build");
    if (buildClass == nullptr || ClearJniException(env))
        return {};
    jfieldID modelId = env->GetStaticFieldID(buildClass, "BRAND", "Ljava/lang/String;");
    if (modelId == nullptr || ClearJniException(env))
        return {};
    auto str = static_cast<jstring>(env->GetStaticObjectField(buildClass, modelId));
    if (str == nullptr || ClearJniException(env))
        return {};
    std::string result = CopyJString(env, str);
    env->DeleteLocalRef(str);
    env->DeleteLocalRef(buildClass);
    return result;
}

inline std::string GetDeviceUniqueIdentifier(JNIEnv *env, const char *uuid) {
    if (env == nullptr || uuid == nullptr)
        return {};
    jclass uuidClass = env->FindClass("java/util/UUID");
    if (uuidClass == nullptr || ClearJniException(env))
        return {};

    auto len = strlen(uuid);

    jbyteArray myJByteArray = env->NewByteArray(static_cast<jsize>(len));
    if (myJByteArray == nullptr || ClearJniException(env))
        return {};
    env->SetByteArrayRegion(myJByteArray, 0, len, (jbyte *) uuid);
    if (ClearJniException(env))
        return {};

    jmethodID nameUUIDFromBytesMethod = env->GetStaticMethodID(uuidClass, "nameUUIDFromBytes", "([B)Ljava/util/UUID;");
    jmethodID toStringMethod = env->GetMethodID(uuidClass, "toString", "()Ljava/lang/String;");
    if (nameUUIDFromBytesMethod == nullptr || toStringMethod == nullptr || ClearJniException(env))
        return {};

    auto obj = env->CallStaticObjectMethod(uuidClass, nameUUIDFromBytesMethod, myJByteArray);
    if (obj == nullptr || ClearJniException(env))
        return {};
    auto str = static_cast<jstring>(env->CallObjectMethod(obj, toStringMethod));
    if (str == nullptr || ClearJniException(env))
        return {};
    std::string result = CopyJString(env, str);
    env->DeleteLocalRef(str);
    env->DeleteLocalRef(obj);
    env->DeleteLocalRef(myJByteArray);
    env->DeleteLocalRef(uuidClass);
    return result;
}

inline std::string CalcMD5(std::string s) {
    std::string result;
    unsigned char hash[MD5_DIGEST_LENGTH];
    char tmp[4];
    MD5_CTX md5;
    MD5_Init(&md5);
    MD5_Update(&md5, s.c_str(), s.length());
    MD5_Final(hash, &md5);
    for (unsigned char i : hash) {
        sprintf(tmp, "%02x", i);
        result += tmp;
    }
    return result;
}

struct MemoryStruct {
    char *memory;
    size_t size;
};

inline size_t WriteMemoryCallback(void *contents, size_t size, size_t nmemb, void *userp) {
    size_t realsize = size * nmemb;
    struct MemoryStruct *mem = (struct MemoryStruct *) userp;

    mem->memory = (char *) realloc(mem->memory, mem->size + realsize + 1);
    if (mem->memory == NULL) {
        return 0;
    }
    memcpy(&(mem->memory[mem->size]), contents, realsize);
    mem->size += realsize;
    mem->memory[mem->size] = 0;
    return realsize;
}

inline int ShowSoftKeyboardInput() {
    jint result;
    jint flags = 0;

    JNIEnv *env;
    jvm->AttachCurrentThread(&env, NULL);

    jclass looperClass = env->FindClass("android/os/Looper");
    auto prepareMethod = env->GetStaticMethodID(looperClass, "prepare", "()V");
    env->CallStaticVoidMethod(looperClass, prepareMethod);

    jclass activityThreadClass = env->FindClass("android/app/ActivityThread");
    jfieldID sCurrentActivityThreadField = env->GetStaticFieldID(activityThreadClass, "sCurrentActivityThread", "Landroid/app/ActivityThread;");
    jobject sCurrentActivityThread = env->GetStaticObjectField(activityThreadClass, sCurrentActivityThreadField);

    jfieldID mInitialApplicationField = env->GetFieldID(activityThreadClass, "mInitialApplication", "Landroid/app/Application;");
    jobject mInitialApplication = env->GetObjectField(sCurrentActivityThread, mInitialApplicationField);

    jclass contextClass = env->FindClass("android/content/Context");
    jfieldID fieldINPUT_METHOD_SERVICE = env->GetStaticFieldID(contextClass, "INPUT_METHOD_SERVICE", "Ljava/lang/String;");
    jobject INPUT_METHOD_SERVICE = env->GetStaticObjectField(contextClass, fieldINPUT_METHOD_SERVICE);
    jmethodID getSystemServiceMethod = env->GetMethodID(contextClass, "getSystemService", "(Ljava/lang/String;)Ljava/lang/Object;");
    jobject callObjectMethod = env->CallObjectMethod(mInitialApplication, getSystemServiceMethod, INPUT_METHOD_SERVICE);

    jclass classInputMethodManager = env->FindClass("android/view/inputmethod/InputMethodManager");
    jmethodID toggleSoftInputId = env->GetMethodID(classInputMethodManager, "toggleSoftInput", "(II)V");

    if (result) {
        env->CallVoidMethod(callObjectMethod, toggleSoftInputId, 2, flags);
    } else {
        env->CallVoidMethod(callObjectMethod, toggleSoftInputId, flags, flags);
    }

    env->DeleteLocalRef(classInputMethodManager);
    env->DeleteLocalRef(callObjectMethod);
    env->DeleteLocalRef(contextClass);
    env->DeleteLocalRef(mInitialApplication);
    env->DeleteLocalRef(activityThreadClass);
    jvm->DetachCurrentThread();

    return result;
}

inline int PollUnicodeChars() {
    JNIEnv *env;
    jvm->AttachCurrentThread(&env, NULL);

    jclass looperClass = env->FindClass("android/os/Looper");
    auto prepareMethod = env->GetStaticMethodID(looperClass, "prepare", "()V");
    env->CallStaticVoidMethod(looperClass, prepareMethod);

    jclass activityThreadClass = env->FindClass("android/app/ActivityThread");
    jfieldID sCurrentActivityThreadField = env->GetStaticFieldID(activityThreadClass, "sCurrentActivityThread", "Landroid/app/ActivityThread;");
    jobject sCurrentActivityThread = env->GetStaticObjectField(activityThreadClass, sCurrentActivityThreadField);

    jfieldID mInitialApplicationField = env->GetFieldID(activityThreadClass, "mInitialApplication", "Landroid/app/Application;");
    jobject mInitialApplication = env->GetObjectField(sCurrentActivityThread, mInitialApplicationField);

    jclass keyEventClass = env->FindClass("android/view/KeyEvent");
    jmethodID getUnicodeCharMethod = env->GetMethodID(keyEventClass, "getUnicodeChar", "(I)I");

    ImGuiIO& io = ImGui::GetIO();

    int return_key = env->CallIntMethod(keyEventClass, getUnicodeCharMethod);

    env->DeleteLocalRef(keyEventClass);
    env->DeleteLocalRef(mInitialApplication);
    env->DeleteLocalRef(activityThreadClass);
    jvm->DetachCurrentThread();

    return return_key;
}

inline std::string getClipboard() {
    JniEnvScope jni(jvm);
    JNIEnv *env = jni.get();
    if (env == nullptr)
        return {};

    jclass activityThreadClass = env->FindClass("android/app/ActivityThread");
    if (activityThreadClass == nullptr || ClearJniException(env))
        return {};
    jobject application = GetGlobalApplication(env, activityThreadClass);
    if (application == nullptr)
        return {};

    jclass contextClass = env->FindClass("android/content/Context");
    if (contextClass == nullptr || ClearJniException(env))
        return {};
    jmethodID getSystemService = env->GetMethodID(
        contextClass, "getSystemService", "(Ljava/lang/String;)Ljava/lang/Object;");
    if (getSystemService == nullptr || ClearJniException(env))
        return {};

    jstring serviceName = env->NewStringUTF("clipboard");
    if (serviceName == nullptr || ClearJniException(env))
        return {};
    jobject clipboardManager = env->CallObjectMethod(application, getSystemService, serviceName);
    env->DeleteLocalRef(serviceName);
    if (clipboardManager == nullptr || ClearJniException(env))
        return {};

    jclass clipboardClass = env->FindClass("android/content/ClipboardManager");
    if (clipboardClass == nullptr || ClearJniException(env))
        return {};
    jmethodID getText = env->GetMethodID(
        clipboardClass, "getText", "()Ljava/lang/CharSequence;");
    if (getText == nullptr || ClearJniException(env))
        return {};

    jobject text = env->CallObjectMethod(clipboardManager, getText);
    if (text == nullptr || ClearJniException(env))
        return {};
    jclass charSequenceClass = env->FindClass("java/lang/CharSequence");
    if (charSequenceClass == nullptr || ClearJniException(env))
        return {};
    jmethodID toString = env->GetMethodID(
        charSequenceClass, "toString", "()Ljava/lang/String;");
    if (toString == nullptr || ClearJniException(env))
        return {};
    jstring textString = static_cast<jstring>(env->CallObjectMethod(text, toString));
    if (textString == nullptr || ClearJniException(env))
        return {};

    std::string result = CopyJString(env, textString);
    env->DeleteLocalRef(textString);
    env->DeleteLocalRef(charSequenceClass);
    env->DeleteLocalRef(text);
    env->DeleteLocalRef(clipboardClass);
    env->DeleteLocalRef(clipboardManager);
    env->DeleteLocalRef(contextClass);
    env->DeleteLocalRef(application);
    env->DeleteLocalRef(activityThreadClass);
    return result;
}

inline std::string Login(const char *user_key) {
    if (user_key == nullptr || user_key[0] == '\0')
        return "Key is empty";

    bValid = false;
    g_Token.clear();
    g_Auth.clear();
    usedKey = user_key;

    std::string UUID;
    {
        JniEnvScope jni(jvm);
        JNIEnv *env = jni.get();
        if (env == nullptr)
            return "JNI unavailable";

        jclass activityThreadClass = env->FindClass("android/app/ActivityThread");
        if (activityThreadClass == nullptr || ClearJniException(env))
            return "Android context unavailable";
        jobject application = GetGlobalApplication(env, activityThreadClass);
        if (application == nullptr)
            return "Android context unavailable";

        std::string hwid = user_key;
        hwid += GetAndroidID(env, application);
        hwid += GetDeviceModel(env);
        hwid += GetDeviceBrand(env);
        UUID = GetDeviceUniqueIdentifier(env, hwid.c_str());
        env->DeleteLocalRef(application);
        env->DeleteLocalRef(activityThreadClass);
    }

    if (UUID.empty())
        return "Device identity unavailable";

    std::string errMsg;

	if (isVipKey(user_key)) {
        userType = "Premium";
    } else {
        userType = "Free";
    }

    struct MemoryStruct chunk{};
    chunk.memory = (char *) malloc(1);
    if (chunk.memory == nullptr)
        return "Response buffer allocation failed";
    chunk.size = 0;

    CURL *curl = curl_easy_init();

    if (curl) {
        curl_easy_setopt(curl, CURLOPT_CUSTOMREQUEST, "POST");
        std::string api_url = "https://4amvip.x10.mx/connect";
        curl_easy_setopt(curl, CURLOPT_URL, api_url.c_str());
        curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
        curl_easy_setopt(curl, CURLOPT_DEFAULT_PROTOCOL, "https");
        curl_easy_setopt(curl, CURLOPT_NOSIGNAL, 1L);
        curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT_MS, 15000L);
        curl_easy_setopt(curl, CURLOPT_TIMEOUT_MS, 30000L);

        struct curl_slist *headers = nullptr;
        headers = curl_slist_append(headers, "Content-Type: application/x-www-form-urlencoded");

        curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
        char data[4096];
        const int dataLen = snprintf(
            data, sizeof(data), "game=CODM&user_key=%s&serial=%s",
            user_key, UUID.c_str());
        if (dataLen < 0 || static_cast<size_t>(dataLen) >= sizeof(data)) {
            errMsg = "Login data is too long";
        } else {
            curl_easy_setopt(curl, CURLOPT_POSTFIELDS, data);
            curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteMemoryCallback);
            curl_easy_setopt(curl, CURLOPT_WRITEDATA, (void *) &chunk);
            curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L);
            curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 0L);

            const CURLcode res = curl_easy_perform(curl);
            if (res != CURLE_OK) {
                errMsg = curl_easy_strerror(res);
            } else if (chunk.memory == nullptr || chunk.size == 0) {
                errMsg = "Empty server response";
            } else {
                const json result = json::parse(chunk.memory, nullptr, false);
                if (result.is_discarded() || !result.is_object()
                    || !result.contains("status") || !result["status"].is_boolean()) {
                    errMsg = "Invalid server response";
                } else if (result["status"].get<bool>()) {
                    if (!result.contains("data") || !result["data"].is_object()
                        || !result["data"].contains("token")
                        || !result["data"]["token"].is_string()
                        || !result["data"].contains("rng")
                        || !result["data"]["rng"].is_number_integer()
                        || !result["data"].contains("EXP")
                        || !result["data"]["EXP"].is_string()) {
                        errMsg = "Invalid login data";
                    } else {
                        const std::string token = result["data"]["token"].get<std::string>();
                        const time_t rng = result["data"]["rng"].get<time_t>();
                        EXP = result["data"]["EXP"].get<std::string>();
                        expiryTimestamp = parseExpiryDate(EXP);

                        if (rng + 30 > time(nullptr)) {
                            std::string auth = "CODM-";
                            auth += user_key;
                            auth += "-";
                            auth += UUID;
                            auth += "-Vm8Lk7Uj2JmsjCPVPVjrLa7zgfx3uz9E";
                            g_Token = token;
                            g_Auth = CalcMD5(auth);
                            bValid = g_Token == g_Auth;
                            if (!bValid)
                                errMsg = "Authentication failed";
                        } else {
                            errMsg = "Login response expired";
                        }
                    }
                } else if (result.contains("reason") && result["reason"].is_string()) {
                    errMsg = result["reason"].get<std::string>();
                } else {
                    errMsg = "Login rejected";
                }
            }
        }
        curl_slist_free_all(headers);
        curl_easy_cleanup(curl);
    } else {
        errMsg = "Network initialization failed";
    }
    free(chunk.memory);
    return bValid ? "OK" : errMsg;
}
