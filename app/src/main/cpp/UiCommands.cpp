#include "UiCommands.h"

namespace {
    std::mutex gMutex;
    UiCommands::Command gPending;
}

namespace UiCommands {

    void post(Command cmd) {
        std::lock_guard<std::mutex> lock(gMutex);
        gPending = cmd;
    }

    Command consume() {
        std::lock_guard<std::mutex> lock(gMutex);
        Command cmd = gPending;
        gPending = Command{Type::None, 0};
        return cmd;
    }

    void postInventorySlotTapped(int32_t slot) {
        post(Command{Type::InventorySlotTapped, slot});
    }

    void postPrayerSelected(int32_t index) {
        post(Command{Type::PrayerSelected, index});
    }

    void postGlossaryOverlay(bool open) {
        post(Command{Type::GlossaryOverlay, open ? 1 : 0});
    }

    void postEndingChoiceSelected(int32_t choice) {
        post(Command{Type::EndingChoiceSelected, choice});
    }

} // namespace UiCommands