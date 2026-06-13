#pragma once

#include <atomic>

// Когда false — pointer-события идут в Android UI, а не в native game loop.
namespace GameInput {
void set_native_pointer_enabled(bool enabled);
bool native_pointer_enabled();
}
