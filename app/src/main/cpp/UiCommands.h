#pragma once

#include <cstdint>
#include <mutex>

namespace UiCommands {
    enum class Type : uint8_t {
        None = 0,
        InventorySlotTapped,
        PrayerSelected,
        GlossaryOverlay,
        EndingChoiceSelected
    };

    struct Command {
        Type type = Type::None;
        int32_t data = 0;
    };

    // Потокобезопасный метод отправки
    void post(Command cmd);
    // Извлечение и сброс
    Command consume();

    // Удобные обёртки
    void postInventorySlotTapped(int32_t slot);
    void postPrayerSelected(int32_t index);
    void postGlossaryOverlay(bool open);
    void postEndingChoiceSelected(int32_t choice);
}