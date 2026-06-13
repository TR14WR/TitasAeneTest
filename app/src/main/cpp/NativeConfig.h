#ifndef TITASAENE_NATIVECONFIG_H
#define TITASAENE_NATIVECONFIG_H

#include <mutex>

constexpr int kFinalRoomDepth = 14; // 15-я комната (корень = 0)

struct NativeConfig {
    bool neonGrid = true;
    bool haptics = true;
    bool fieldAnimations = true;
    float neonIntensity = 1.0f; // 0.3..2.0
    bool tutorialMode = false;
    bool lightTheme = false;
};

namespace NativeConfigStore {
    void set(const NativeConfig& cfg);
    NativeConfig get();
}

#endif // TITASAENE_NATIVECONFIG_H

