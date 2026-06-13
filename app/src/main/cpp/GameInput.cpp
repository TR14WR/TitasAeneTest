#include "GameInput.h"

namespace {
std::atomic<bool> g_native_pointer{true};
}

namespace GameInput {
void set_native_pointer_enabled(bool enabled) {
    g_native_pointer.store(enabled, std::memory_order_release);
}
bool native_pointer_enabled() {
    return g_native_pointer.load(std::memory_order_acquire);
}
}
