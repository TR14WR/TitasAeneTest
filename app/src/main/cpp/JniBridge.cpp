#include <jni.h>

#include "GameInput.h"
#include "NativeConfig.h"
#include "JniUi.h"
#include "UiCommands.h"

static void nativeSetStringIds(JNIEnv* env, jobject /*thiz*/, jintArray ids) {
    JniUi::setStringIds(env, ids);
}

static void nativeSetConfig(
        JNIEnv* env,
        jobject thiz,
        jboolean neonGrid,
        jboolean haptics,
        jboolean fieldAnimations,
        jfloat neonIntensity,
        jboolean tutorialMode,
        jboolean lightTheme) {
    NativeConfig cfg;
    cfg.neonGrid = neonGrid == JNI_TRUE;
    cfg.haptics = haptics == JNI_TRUE;
    cfg.fieldAnimations = fieldAnimations == JNI_TRUE;
    cfg.neonIntensity = neonIntensity;
    cfg.tutorialMode = tutorialMode == JNI_TRUE;
    cfg.lightTheme = lightTheme == JNI_TRUE;
    NativeConfigStore::set(cfg);

    // Also init UI bridge with the activity instance (for room name label).
    // We call this once at activity creation time.
    // NOTE: this is safe to call multiple times (it replaces the global ref).
    JniUi::init(env, thiz);
}

static void nativeOnInventorySlotTapped(
        JNIEnv* /*env*/,
        jobject /*thiz*/,
        jint slotIndex) {
    UiCommands::postInventorySlotTapped(int32_t(slotIndex));
}

static void nativeOnPrayerSelected(
        JNIEnv* /*env*/,
        jobject /*thiz*/,
        jint prayerIndex) {
    UiCommands::postPrayerSelected(int32_t(prayerIndex));
}

static void nativeOnEndingChoiceSelected(
        JNIEnv* /*env*/,
        jobject /*thiz*/,
        jint choiceIndex) {
    UiCommands::postEndingChoiceSelected(int32_t(choiceIndex));
}

static void nativeSetGameInputBlocked(
        JNIEnv* /*env*/,
        jobject /*thiz*/,
        jboolean blocked) {
    GameInput::set_native_pointer_enabled(blocked != JNI_TRUE);
}

static void nativeGlossaryOverlay(
        JNIEnv* /*env*/,
        jobject /*thiz*/,
        jboolean open) {
    UiCommands::postGlossaryOverlay(open == JNI_TRUE);
}

extern "C" JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM* vm, void* /*reserved*/) {
    JNIEnv* env = nullptr;
    if (vm->GetEnv(reinterpret_cast<void**>(&env), JNI_VERSION_1_6) != JNI_OK || !env) {
        return JNI_ERR;
    }

    jclass cls = env->FindClass("com/example/titasaene/ui/game/GameNativeActivity");
    if (!cls) return JNI_ERR;

    const JNINativeMethod methods[] = {
            {"nativeSetConfig", "(ZZZFZZ)V", reinterpret_cast<void*>(nativeSetConfig)},
            {"nativeSetStringIds", "([I)V", reinterpret_cast<void*>(nativeSetStringIds)},
            {"nativeOnInventorySlotTapped", "(I)V", reinterpret_cast<void*>(nativeOnInventorySlotTapped)},
            {"nativeOnPrayerSelected", "(I)V", reinterpret_cast<void*>(nativeOnPrayerSelected)},
            {"nativeOnEndingChoiceSelected", "(I)V", reinterpret_cast<void*>(nativeOnEndingChoiceSelected)},
            {"nativeSetGameInputBlocked", "(Z)V", reinterpret_cast<void*>(nativeSetGameInputBlocked)},
            {"nativeGlossaryOverlay", "(Z)V", reinterpret_cast<void*>(nativeGlossaryOverlay)},
    };

    if (env->RegisterNatives(cls, methods, sizeof(methods) / sizeof(methods[0])) != 0) {
        return JNI_ERR;
    }

    return JNI_VERSION_1_6;
}

