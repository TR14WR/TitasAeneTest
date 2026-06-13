#include "JniUi.h"
#include "NativeStrings.h"

#include <jni.h>
#include <mutex>
#include <string>

namespace {
std::mutex g_mu;
JavaVM* g_vm = nullptr;
jobject g_activity = nullptr; // global ref
jmethodID g_setRoomName = nullptr; // void setRoomName(String)
jmethodID g_getString = nullptr; // String getString(int)
jmethodID g_showDeath = nullptr; // void showDeathScreen(int,int)
jmethodID g_hideDeath = nullptr; // void hideDeathScreen()
jmethodID g_setInvSlot = nullptr; // void setInventorySlot(int,String)
jmethodID g_showPrayer = nullptr; // void showPrayerOverlay()
jmethodID g_hidePrayer = nullptr; // void hidePrayerOverlay()
jmethodID g_showEnding = nullptr; // void showEndingOverlay()
jmethodID g_hideEnding = nullptr; // void hideEndingOverlay()
jmethodID g_showEndingResult = nullptr; // void showEndingResult(int)
jmethodID g_tutorialPhase = nullptr; // void onTutorialPhaseChanged(int)
jmethodID g_tutorialFinished = nullptr; // void onTutorialFinished()
int g_stringIds[NativeStr::Count] = {};
} // namespace

namespace JniUi {

static JNIEnv* getEnv(bool* didAttach) {
    *didAttach = false;
    JavaVM* vm = nullptr;
    {
        std::lock_guard<std::mutex> lock(g_mu);
        vm = g_vm;
    }
    if (!vm) return nullptr;
    JNIEnv* env = nullptr;
    if (vm->GetEnv(reinterpret_cast<void**>(&env), JNI_VERSION_1_6) != JNI_OK || !env) {
        if (vm->AttachCurrentThread(&env, nullptr) != JNI_OK || !env) return nullptr;
        *didAttach = true;
    }
    return env;
}

void init(JNIEnv* env, jobject activity) {
    if (!env || !activity) return;

    std::lock_guard<std::mutex> lock(g_mu);

    if (!g_vm) {
        env->GetJavaVM(&g_vm);
    }

    if (g_activity) {
        env->DeleteGlobalRef(g_activity);
        g_activity = nullptr;
    }

    g_activity = env->NewGlobalRef(activity);
    jclass cls = env->GetObjectClass(activity);
    g_setRoomName = cls ? env->GetMethodID(cls, "setRoomName", "(Ljava/lang/String;)V") : nullptr;
    g_getString = cls ? env->GetMethodID(cls, "getString", "(I)Ljava/lang/String;") : nullptr;
    g_showDeath = cls ? env->GetMethodID(cls, "showDeathScreen", "(II)V") : nullptr;
    g_hideDeath = cls ? env->GetMethodID(cls, "hideDeathScreen", "()V") : nullptr;
    g_setInvSlot = cls ? env->GetMethodID(cls, "setInventorySlot", "(ILjava/lang/String;)V") : nullptr;
    g_showPrayer = cls ? env->GetMethodID(cls, "showPrayerOverlay", "()V") : nullptr;
    g_hidePrayer = cls ? env->GetMethodID(cls, "hidePrayerOverlay", "()V") : nullptr;
    g_showEnding = cls ? env->GetMethodID(cls, "showEndingOverlay", "()V") : nullptr;
    g_hideEnding = cls ? env->GetMethodID(cls, "hideEndingOverlay", "()V") : nullptr;
    g_showEndingResult = cls ? env->GetMethodID(cls, "showEndingResult", "(I)V") : nullptr;
    g_tutorialPhase = cls ? env->GetMethodID(cls, "onTutorialPhaseChanged", "(I)V") : nullptr;
    g_tutorialFinished = cls ? env->GetMethodID(cls, "onTutorialFinished", "()V") : nullptr;
    if (cls) env->DeleteLocalRef(cls);
}

void setStringIds(JNIEnv* env, jintArray ids) {
    if (!env || !ids) return;
    const jsize n = env->GetArrayLength(ids);
    if (n < NativeStr::Count) return;
    jint buf[NativeStr::Count];
    env->GetIntArrayRegion(ids, 0, NativeStr::Count, buf);
    std::lock_guard<std::mutex> lock(g_mu);
    for (int i = 0; i < NativeStr::Count; ++i) {
        g_stringIds[i] = int(buf[i]);
    }
}

std::string localizedString(NativeStr::Id id) {
    int resId = 0;
    jobject activity = nullptr;
    jmethodID mid = nullptr;
    JavaVM* vm = nullptr;
    {
        std::lock_guard<std::mutex> lock(g_mu);
        vm = g_vm;
        activity = g_activity;
        mid = g_getString;
        const int idx = int(id);
        if (idx >= 0 && idx < NativeStr::Count) {
            resId = g_stringIds[idx];
        }
    }
    if (!vm || !activity || !mid || resId == 0) return {};

    bool didAttach = false;
    JNIEnv* env = getEnv(&didAttach);
    if (!env) return {};

    jstring js = static_cast<jstring>(env->CallObjectMethod(activity, mid, jint(resId)));
    if (!js) {
        if (didAttach) vm->DetachCurrentThread();
        return {};
    }
    const char* utf = env->GetStringUTFChars(js, nullptr);
    std::string out = utf ? utf : "";
    if (utf) env->ReleaseStringUTFChars(js, utf);
    env->DeleteLocalRef(js);
    if (didAttach) vm->DetachCurrentThread();
    return out;
}

void setRoomName(const char* utf8Name) {
    JavaVM* vm = nullptr;
    jobject activity = nullptr;
    jmethodID mid = nullptr;
    {
        std::lock_guard<std::mutex> lock(g_mu);
        vm = g_vm;
        activity = g_activity;
        mid = g_setRoomName;
    }

    if (!vm || !activity || !mid) return;

    JNIEnv* env = nullptr;
    bool didAttach = false;
    if (vm->GetEnv(reinterpret_cast<void**>(&env), JNI_VERSION_1_6) != JNI_OK || !env) {
        if (vm->AttachCurrentThread(&env, nullptr) != JNI_OK || !env) return;
        didAttach = true;
    }

    jstring jName = env->NewStringUTF(utf8Name ? utf8Name : "");
    env->CallVoidMethod(activity, mid, jName);
    env->DeleteLocalRef(jName);

    if (didAttach) {
        vm->DetachCurrentThread();
    }
}

void showDeathScreen(int roomsCleared, int killerType) {
    jobject activity = nullptr;
    jmethodID mid = nullptr;
    {
        std::lock_guard<std::mutex> lock(g_mu);
        activity = g_activity;
        mid = g_showDeath;
    }
    if (!activity || !mid) return;

    bool didAttach = false;
    JNIEnv* env = getEnv(&didAttach);
    if (!env) return;
    env->CallVoidMethod(activity, mid, jint(roomsCleared), jint(killerType));
    if (didAttach) g_vm->DetachCurrentThread();
}

void hideDeathScreen() {
    jobject activity = nullptr;
    jmethodID mid = nullptr;
    {
        std::lock_guard<std::mutex> lock(g_mu);
        activity = g_activity;
        mid = g_hideDeath;
    }
    if (!activity || !mid) return;

    bool didAttach = false;
    JNIEnv* env = getEnv(&didAttach);
    if (!env) return;
    env->CallVoidMethod(activity, mid);
    if (didAttach) g_vm->DetachCurrentThread();
}

void setInventorySlot(int index, const char* utf8Text) {
    jobject activity = nullptr;
    jmethodID mid = nullptr;
    {
        std::lock_guard<std::mutex> lock(g_mu);
        activity = g_activity;
        mid = g_setInvSlot;
    }
    if (!activity || !mid) return;

    bool didAttach = false;
    JNIEnv* env = getEnv(&didAttach);
    if (!env) return;
    jstring jText = env->NewStringUTF(utf8Text ? utf8Text : "");
    env->CallVoidMethod(activity, mid, jint(index), jText);
    env->DeleteLocalRef(jText);
    if (didAttach) g_vm->DetachCurrentThread();
}

void showPrayerOverlay() {
    jobject activity = nullptr;
    jmethodID mid = nullptr;
    {
        std::lock_guard<std::mutex> lock(g_mu);
        activity = g_activity;
        mid = g_showPrayer;
    }
    if (!activity || !mid) return;
    bool didAttach = false;
    JNIEnv* env = getEnv(&didAttach);
    if (!env) return;
    env->CallVoidMethod(activity, mid);
    if (didAttach) g_vm->DetachCurrentThread();
}

void hidePrayerOverlay() {
    jobject activity = nullptr;
    jmethodID mid = nullptr;
    {
        std::lock_guard<std::mutex> lock(g_mu);
        activity = g_activity;
        mid = g_hidePrayer;
    }
    if (!activity || !mid) return;
    bool didAttach = false;
    JNIEnv* env = getEnv(&didAttach);
    if (!env) return;
    env->CallVoidMethod(activity, mid);
    if (didAttach) g_vm->DetachCurrentThread();
}

void showEndingOverlay() {
    jobject activity = nullptr;
    jmethodID mid = nullptr;
    {
        std::lock_guard<std::mutex> lock(g_mu);
        activity = g_activity;
        mid = g_showEnding;
    }
    if (!activity || !mid) return;
    bool didAttach = false;
    JNIEnv* env = getEnv(&didAttach);
    if (!env) return;
    env->CallVoidMethod(activity, mid);
    if (didAttach) g_vm->DetachCurrentThread();
}

void hideEndingOverlay() {
    jobject activity = nullptr;
    jmethodID mid = nullptr;
    {
        std::lock_guard<std::mutex> lock(g_mu);
        activity = g_activity;
        mid = g_hideEnding;
    }
    if (!activity || !mid) return;
    bool didAttach = false;
    JNIEnv* env = getEnv(&didAttach);
    if (!env) return;
    env->CallVoidMethod(activity, mid);
    if (didAttach) g_vm->DetachCurrentThread();
}

void showEndingResult(int choice) {
    jobject activity = nullptr;
    jmethodID mid = nullptr;
    {
        std::lock_guard<std::mutex> lock(g_mu);
        activity = g_activity;
        mid = g_showEndingResult;
    }
    if (!activity || !mid) return;
    bool didAttach = false;
    JNIEnv* env = getEnv(&didAttach);
    if (!env) return;
    env->CallVoidMethod(activity, mid, jint(choice));
    if (didAttach) g_vm->DetachCurrentThread();
}

void onTutorialPhaseChanged(int phase) {
    jobject activity = nullptr;
    jmethodID mid = nullptr;
    {
        std::lock_guard<std::mutex> lock(g_mu);
        activity = g_activity;
        mid = g_tutorialPhase;
    }
    if (!activity || !mid) return;
    bool didAttach = false;
    JNIEnv* env = getEnv(&didAttach);
    if (!env) return;
    env->CallVoidMethod(activity, mid, jint(phase));
    if (didAttach) g_vm->DetachCurrentThread();
}

void onTutorialFinished() {
    jobject activity = nullptr;
    jmethodID mid = nullptr;
    {
        std::lock_guard<std::mutex> lock(g_mu);
        activity = g_activity;
        mid = g_tutorialFinished;
    }
    if (!activity || !mid) return;
    bool didAttach = false;
    JNIEnv* env = getEnv(&didAttach);
    if (!env) return;
    env->CallVoidMethod(activity, mid);
    if (didAttach) g_vm->DetachCurrentThread();
}

} // namespace JniUi

