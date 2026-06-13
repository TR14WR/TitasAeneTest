    #include "NativeConfig.h"

    namespace {
        std::mutex gMutex;
        NativeConfig gConfig;
    }

    void NativeConfigStore::set(const NativeConfig& cfg) {
        std::lock_guard<std::mutex> lock(gMutex);
        gConfig = cfg;
    }

    NativeConfig NativeConfigStore::get() {
        std::lock_guard<std::mutex> lock(gMutex);
        return gConfig;
    }

