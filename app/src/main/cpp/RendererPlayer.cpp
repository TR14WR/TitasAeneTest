#include "Renderer.h"
#include <game-activity/native_app_glue/android_native_app_glue.h>
#include <string>
#include "HexGrid.h"
#include "JniUi.h"
#include "Items.h"
#include "NativeConfig.h"
#include "NativeStrings.h"
#include "UiCommands.h"


void Renderer::resetGame() {
    isGameOver_ = false;
    JniUi::hideDeathScreen();
    playerAlive_ = true;
    lastKillerType_ = -1;
    inputMode_ = InputMode::Normal;
    activeInventorySlot_ = -1;
    selectedEnemyIndex_ = -1;
    prayerOverlayOpen_ = false;
    endingOverlayOpen_ = false;
    lavaResist_ = false;
    iceResist_ = false;
    exterminator_cooldown_ = 0;
    altarLettersSpawned_.clear();

    if (NativeConfigStore::get().tutorialMode) {
        tutorialPhase_ = 0;
        tutorialFinished_ = false;
        inventory_.assign(size_t(inventoryCapacity_), InventorySlot{ItemType::Empty, 0});
        inventory_[0] = {ItemType::Grenade, 1};
        syncInventoryUi();
        loadTutorialRoom();
        notifyTutorialPhase();
        return;
    }

    inventory_.assign(size_t(inventoryCapacity_), InventorySlot{ItemType::Empty, 0});
    inventory_[0] = {ItemType::Exterminator, 1};
    inventory_[1] = {ItemType::StasisCore, 2};
    inventory_[2] = {ItemType::PhaseDecoder, 2};
    inventory_[3] = {ItemType::Grenade, 3};
    syncInventoryUi();
    loadRoom(rooms_.current());
}

void Renderer::setKiller(int killerCode) {
    lastKillerType_ = killerCode;
}

void Renderer::gameOver() {
    if (isGameOver_) return;
    if (NativeConfigStore::get().tutorialMode && !tutorialFinished_) {
        onTutorialDeathRetry();
        return;
    }
    isGameOver_ = true;
    syncInputGate();
    JniUi::showDeathScreen(rooms_.discoveredCount(), lastKillerType_);
}

void Renderer::syncInventoryUi() {
    auto itemName = [](ItemType type) -> std::string {
        switch (type) {
            case ItemType::Grenade:       return JniUi::localizedString(NativeStr::InvGrenade);
            case ItemType::CryoGrenade:   return JniUi::localizedString(NativeStr::InvCryo);
            case ItemType::Molotov:       return JniUi::localizedString(NativeStr::InvMolotov);
            case ItemType::ShockGrenade:  return JniUi::localizedString(NativeStr::InvShock);
            case ItemType::Exterminator:  return JniUi::localizedString(NativeStr::InvExterminator);
            case ItemType::StasisCore:    return JniUi::localizedString(NativeStr::InvStasis);
            case ItemType::PhaseDecoder:  return JniUi::localizedString(NativeStr::InvPhase);
            default: return {};
        }
    };

    for (int i = 0; i < int(inventory_.size()); ++i) {
        const auto& s = inventory_[size_t(i)];
        if (s.count <= 0 || s.type == ItemType::Empty) {
            JniUi::setInventorySlot(i, "");
            continue;
        }
        std::string txt = itemName(s.type);
        if (txt.empty()) continue;
        if (s.type != ItemType::Exterminator) {
            txt += " x" + std::to_string(s.count);
        } else if (exterminator_cooldown_ > 0) {
            txt += " cd" + std::to_string(exterminator_cooldown_);
        }
        JniUi::setInventorySlot(i, txt.c_str());
    }
}

void Renderer::applyPrayer(int prayerIndex) {
    switch (prayerIndex) {
        case 0: grenadeThrowRange_ += 1; break;
        case 1:
            inventoryCapacity_ += 2;
            inventory_.push_back({ItemType::Grenade, 1});
            inventory_.push_back({ItemType::Grenade, 1});
            break;
        case 2: lavaResist_ = iceResist_ = true; break;
    }
    syncInventoryUi();
}

void Renderer::tryInteractDogma() {
    if (endingOverlayOpen_ || isTutorialMode()) return;
    if (!RoomTree::isFinalRoom(rooms_.current())) return;
    if (tileAt(playerX_, playerY_) != TileType::Dogma) return;
    endingOverlayOpen_ = true;
    syncInputGate();
    JniUi::showEndingOverlay();
}

void Renderer::applyEndingChoice(int choice) {
    endingOverlayOpen_ = false;
    JniUi::hideEndingOverlay();
    if (inBounds(playerX_, playerY_, gridW_, gridH_)) {
        auto& tile = tiles_[tileIndex(playerX_, playerY_)];
        if (tile == TileType::Dogma) tile = TileType::Concrete;
    }
    saveRoom(rooms_.current());
    isGameOver_ = true;
    syncInputGate();
    JniUi::showEndingResult(choice);
}

void Renderer::onTap(float xPx, float yPx) {
    if (uiBlocksGameInput()) return;

    auto [gx, gy] = screenPixelToGridCell(
            xPx, yPx, width_, height_, gridW_, gridH_, tiles_, 0.06f);
    if (gx < 0 || tileAt(gx, gy) == TileType::Void) return;

    selectedX_ = gx;
    selectedY_ = gy;

    if (inputMode_ == InputMode::GrenadeTargeting) {
        applyGrenadeAt(gx, gy);
        inputMode_ = InputMode::Normal;
        activeInventorySlot_ = -1;
        return;
    }

    if (inputMode_ == InputMode::LineWeaponTargeting && activeInventorySlot_ >= 0) {
        ItemType weapon = inventory_[size_t(activeInventorySlot_)].type;
        applyLineWeaponAt(gx, gy, weapon);
        if (weapon == ItemType::Exterminator) {
            exterminator_cooldown_ = 2;
        } else if (weapon == ItemType::PhaseDecoder) {
            auto& slot = inventory_[size_t(activeInventorySlot_)];
            slot.count -= 1;
            if (slot.count <= 0) slot.type = ItemType::Empty;
        }
        syncInventoryUi();
        inputMode_ = InputMode::Normal;
        activeInventorySlot_ = -1;
        return;
    }

    // Р’С‹Р±РѕСЂ РІСЂР°РіР°
    for (size_t i = 0; i < enemies_.size(); ++i) {
        const auto& e = enemies_[i];
        if (e.alive && e.x == gx && e.y == gy) {
            selectedEnemyIndex_ = (selectedEnemyIndex_ == int(i)) ? -1 : int(i);
            if (selectedEnemyIndex_ >= 0) {
                onTutorialEnemyInspected();
            }
            return;
        }
    }
    selectedEnemyIndex_ = -1;

    if (gx == playerX_ && gy == playerY_) return;

    auto [nx, ny] = bestNeighborFrom(playerX_, playerY_, gx, gy);
    if (nx == playerX_ && ny == playerY_) return;
    applyMoveTo(nx, ny);
}

void Renderer::applyMoveTo(int nx, int ny) {
    if (isGameOver_ || prayerOverlayOpen_ || endingOverlayOpen_) return;

    if (playerFrozenTurns_ > 0) {
        playerFrozenTurns_--;
        return;
    }

    TileType dest = tileAt(nx, ny);
    if (dest == TileType::Wall || dest == TileType::Void) return;
    if (dest == TileType::Lava && !lavaResist_) return;

    playerX_ = nx;
    playerY_ = ny;

    if (exterminator_cooldown_ > 0) exterminator_cooldown_--;

    // РџРѕРґР±РёСЂР°РµРј Р»СѓС‚
    for (auto& l : loot_) {
        if (!l.alive || l.x != playerX_ || l.y != playerY_) continue;
        if (addItemToInventory(l.item, 1)) {
            l.alive = false;
        }
    }

    bool playerOnIce = (dest == TileType::Ice && !iceResist_);
    if (playerOnIce) playerFrozenTurns_ = 1;

    if (dest == TileType::Altar) {
        if (isTutorialMode()) return;
        prayerOverlayOpen_ = true;
        syncInputGate();
        JniUi::showPrayerOverlay();
        return;
    }

    if (dest == TileType::Dogma) {
        tryInteractDogma();
        return;
    }

    if (isTutorialMode()) {
        onTutorialPlayerMoved(nx, ny, dest);
        if (dest == TileType::ExitRight) {
            runEnemyTurn(playerOnIce);
            return;
        }
        if (dest == TileType::Entrance || dest == TileType::ExitLeft) {
            return;
        }
    }

    if (dest == TileType::Entrance) {
        RoomNode* cur = rooms_.current();
        saveRoom(cur);
        RoomNode* parent = cur ? cur->parent : nullptr;
        if (parent) {
            if (parent->left.get() == cur) {
                parent->state.spawnX = parent->state.exitLeftX;
                parent->state.spawnY = parent->state.exitLeftY;
            } else if (parent->right.get() == cur) {
                parent->state.spawnX = parent->state.exitRightX;
                parent->state.spawnY = parent->state.exitRightY;
            }
            parent->state.hasSpawn = true;
        }
        rooms_.goParent();
        loadRoom(rooms_.current());
        return;
    }
    if (dest == TileType::ExitLeft) {
        RoomNode* cur = rooms_.current();
        saveRoom(cur);
        RoomNode* child = rooms_.ensureLeft(cur);
        if (child && !child->state.valid) loadRoom(child);
        if (child) {
            child->state.spawnX = child->state.entranceX;
            child->state.spawnY = child->state.entranceY;
            child->state.hasSpawn = true;
        }
        rooms_.goLeft();
        loadRoom(rooms_.current());
        return;
    }
    if (dest == TileType::ExitRight) {
        RoomNode* cur = rooms_.current();
        saveRoom(cur);
        RoomNode* child = rooms_.ensureRight(cur);
        if (child && !child->state.valid) loadRoom(child);
        if (child) {
            child->state.spawnX = child->state.entranceX;
            child->state.spawnY = child->state.entranceY;
            child->state.hasSpawn = true;
        }
        rooms_.goRight();
        loadRoom(rooms_.current());
        return;
    }

    runEnemyTurn(playerOnIce);
}
void Renderer::handleInput() {
    // РћР±СЂР°Р±РѕС‚РєР° РєРѕРјР°РЅРґ РѕС‚ UI
    auto cmd = UiCommands::consume();
    if (cmd.type == UiCommands::Type::InventorySlotTapped) {
        int slot = cmd.data;
        if (slot >= 0 && slot < int(inventory_.size())) {
            const auto& s = inventory_[size_t(slot)];
            if (inputMode_ != InputMode::Normal && activeInventorySlot_ == slot) {
                inputMode_ = InputMode::Normal;
                activeInventorySlot_ = -1;
            } else if (itemIsGrenade(s.type) && s.count > 0) {
                inputMode_ = InputMode::GrenadeTargeting;
                activeInventorySlot_ = slot;
            } else if (s.type == ItemType::StasisCore && s.count > 0) {
                applyStasisCore();
                inventory_[size_t(slot)].count -= 1;
                if (inventory_[size_t(slot)].count <= 0) {
                    inventory_[size_t(slot)].type = ItemType::Empty;
                }
                syncInventoryUi();
            } else if (itemIsLineWeapon(s.type) && s.count > 0) {
                if (s.type == ItemType::Exterminator && exterminator_cooldown_ > 0) {
                    // РїРµСЂРµР·Р°СЂСЏРґРєР°, РЅРёС‡РµРіРѕ РЅРµ РґРµР»Р°РµРј
                } else {
                    inputMode_ = InputMode::LineWeaponTargeting;
                    activeInventorySlot_ = slot;
                }
            }
        }
    }
    if (cmd.type == UiCommands::Type::GlossaryOverlay) {
        glossaryOverlayOpen_ = (cmd.data != 0);
    }
    if (cmd.type == UiCommands::Type::PrayerSelected) {
        if (prayerOverlayOpen_) {
            applyPrayer(cmd.data);
            prayerOverlayOpen_ = false;
            JniUi::hidePrayerOverlay();
            if (inBounds(playerX_, playerY_, gridW_, gridH_)) {
                auto& tile = tiles_[tileIndex(playerX_, playerY_)];
                if (tile == TileType::Altar) tile = TileType::Concrete;
            }
            saveRoom(rooms_.current());
        }
    }
    if (cmd.type == UiCommands::Type::EndingChoiceSelected) {
        if (endingOverlayOpen_) {
            applyEndingChoice(cmd.data);
        }
    }

    syncInputGate();

    if (uiBlocksGameInput()) {
        auto* inputBuffer = android_app_swap_input_buffers(app_);
        if (inputBuffer) {
            android_app_clear_motion_events(inputBuffer);
            android_app_clear_key_events(inputBuffer);
        }
        return;
    }

    auto* inputBuffer = android_app_swap_input_buffers(app_);
    if (!inputBuffer) return;

    for (int i = 0; i < inputBuffer->motionEventsCount; ++i) {
        if (uiBlocksGameInput()) break;

        auto& motionEvent = inputBuffer->motionEvents[i];
        auto action = motionEvent.action;
        auto pointerIndex = (action & AMOTION_EVENT_ACTION_POINTER_INDEX_MASK)
                >> AMOTION_EVENT_ACTION_POINTER_INDEX_SHIFT;
        auto& pointer = motionEvent.pointers[pointerIndex];
        auto x = GameActivityPointerAxes_getX(&pointer);
        auto y = GameActivityPointerAxes_getY(&pointer);

        switch (action & AMOTION_EVENT_ACTION_MASK) {
            case AMOTION_EVENT_ACTION_DOWN:
            case AMOTION_EVENT_ACTION_POINTER_DOWN:
                onTap(x, y);
                break;
            default:
                break;
        }
    }
    android_app_clear_motion_events(inputBuffer);
    android_app_clear_key_events(inputBuffer);
}
