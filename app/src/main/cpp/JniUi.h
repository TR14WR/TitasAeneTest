#pragma once

#include "NativeStrings.h"

#include <jni.h>
#include <string>

namespace JniUi {
void init(JNIEnv* env, jobject activity);
void setStringIds(JNIEnv* env, jintArray ids);
std::string localizedString(NativeStr::Id id);

void setRoomName(const char* utf8Name);

// Can be called from any native thread.
void showDeathScreen(int roomsCleared, int killerType);
void hideDeathScreen();
void showPrayerOverlay();
void hidePrayerOverlay();
void showEndingOverlay();
void hideEndingOverlay();
void showEndingResult(int choice);

// Inventory UI helpers.
void setInventorySlot(int index, const char* utf8Text);

// Tutorial mode (phase index 0..6, -1 = finished).
void onTutorialPhaseChanged(int phase);
void onTutorialFinished();
}

