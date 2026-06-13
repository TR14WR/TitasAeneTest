#include "Renderer.h"
#include <game-activity/native_app_glue/android_native_app_glue.h>
#include <random>
#include "GameInput.h"
#include "HexGrid.h"
#include "Items.h"
#include "RendererShaders.h"

void Renderer::worldSize(float& worldW, float& worldH) const {
    worldH = kProjectionHalfHeight * 2.f;
    float aspect = float(width_) / float(height_ > 0 ? height_ : 1);
    worldW = worldH * aspect;
}

bool Renderer::uiBlocksGameInput() const {
    return prayerOverlayOpen_ || endingOverlayOpen_ || isGameOver_ || glossaryOverlayOpen_;
}

void Renderer::syncInputGate() const {
    GameInput::set_native_pointer_enabled(!uiBlocksGameInput());
}

HexLayout Renderer::computeBoardLayout(float overlapScale) const {
    float worldW, worldH;
    worldSize(worldW, worldH);
    constexpr float pad = 0.10f;
    float bottom = (overlapScale >= 0.99f) ? (worldH * 0.22f) : 0.f;
    return computeLayoutCentered(worldW, worldH, gridW_, gridH_, tiles_, pad, bottom);
}

Renderer::TileType Renderer::tileAt(int x, int y) const {
    if (tiles_.empty() || !inBounds(x, y, gridW_, gridH_)) return TileType::Void;
    return tiles_[tileIndex(x, y)];
}

size_t Renderer::tileIndex(int x, int y) const {
    return size_t(y * gridW_ + x);
}

void Renderer::applyGrenadeAt(int gx, int gy) {
    if (activeInventorySlot_ < 0 || activeInventorySlot_ >= int(inventory_.size())) return;
    auto& slot = inventory_[size_t(activeInventorySlot_)];
    const ItemType grenadeItem = slot.type;
    const GrenadeBase* grenade = (slot.count > 0) ? grenadeFromItem(grenadeItem) : nullptr;
    if (!grenade) return;

    Axial pA = offsetToAxialOddR(playerX_, playerY_);
    Axial tA = offsetToAxialOddR(gx, gy);
    if (hexDistanceAxial(pA, tA) > grenadeThrowRange_) return;

    slot.count -= 1;
    if (slot.count == 0) slot.type = ItemType::Empty;
    syncInventoryUi();

    const int effectDist = std::max(0, grenade->radius() - 1);

    // РћР±СЂР°Р±РѕС‚РєР° С‚Р°Р№Р»РѕРІ
    for (int y = 0; y < gridH_; ++y) {
        for (int x = 0; x < gridW_; ++x) {
            TileType& tt = tiles_[tileIndex(x, y)];
            if (tt == TileType::Void || tt == TileType::Wall || tt == TileType::Entrance
                || tt == TileType::ExitLeft || tt == TileType::ExitRight)
                continue;
            Axial cA = offsetToAxialOddR(x, y);
            if (hexDistanceAxial(cA, tA) <= effectDist) {
                grenade->applyTile(tt);
            }
        }
    }

    // РћР±СЂР°Р±РѕС‚РєР° РІСЂР°РіРѕРІ
    for (size_t i = 0; i < enemies_.size(); ++i) {
        auto& e = enemies_[i];
        if (!e.alive) continue;
        Axial eA = offsetToAxialOddR(e.x, e.y);
        if (hexDistanceAxial(eA, tA) > effectDist) continue;

        if (enemyHasElementalResist(e.type)) {
            if (grenadeItem == ItemType::CryoGrenade || grenadeItem == ItemType::Molotov) continue;
        }

        int stun = (i < enemyFrozenTurns_.size()) ? enemyFrozenTurns_[i] : 0;
        bool wasAlive = e.alive;
        grenade->applyCharacter(e.alive, stun);
        if (i >= enemyFrozenTurns_.size()) enemyFrozenTurns_.resize(enemies_.size(), 0);
        enemyFrozenTurns_[i] = stun;
        if (wasAlive && !e.alive) onEnemyKilled(i, e.x, e.y);
    }

    // РћР±СЂР°Р±РѕС‚РєР° РёРіСЂРѕРєР°
    if (playerAlive_ && hexDistanceAxial(pA, tA) <= effectDist) {
        grenade->applyCharacter(playerAlive_, playerFrozenTurns_);
        if (!playerAlive_) {
            setKiller(10);
            gameOver();
        }
    }

    onTutorialGrenadeUsed();
}

std::pair<int, int> Renderer::bestNeighborFrom(int fromX, int fromY, int targetX, int targetY) const {
    Axial fromA = offsetToAxialOddR(fromX, fromY);
    Axial targetA = offsetToAxialOddR(targetX, targetY);

    static const Axial dirs[6] = {{+1, 0}, {+1, -1}, {0, -1}, {-1, 0}, {-1, +1}, {0, +1}};
    int bestX = fromX, bestY = fromY;
    int bestDist = hexDistanceAxial(fromA, targetA);

    for (const auto& d : dirs) {
        Axial nA{fromA.q + d.q, fromA.r + d.r};
        auto [nx, ny] = axialToOffsetOddR(nA.q, nA.r);
        if (!inBounds(nx, ny, gridW_, gridH_)) continue;
        if (tileAt(nx, ny) == TileType::Void) continue;
        int dist = hexDistanceAxial(nA, targetA);
        if (dist < bestDist) {
            bestDist = dist;
            bestX = nx;
            bestY = ny;
        }
    }
    return {bestX, bestY};
}

std::pair<int, int> Renderer::bestEnemyStepToward(
        int fromX, int fromY, int targetX, int targetY, EnemyType type) const {
    Axial fromA = offsetToAxialOddR(fromX, fromY);
    Axial targetA = offsetToAxialOddR(targetX, targetY);

    static const Axial dirs[6] = {{+1, 0}, {+1, -1}, {0, -1}, {-1, 0}, {-1, +1}, {0, +1}};
    int bestX = fromX, bestY = fromY;
    int bestDist = hexDistanceAxial(fromA, targetA);

    for (const auto& d : dirs) {
        Axial nA{fromA.q + d.q, fromA.r + d.r};
        auto [nx, ny] = axialToOffsetOddR(nA.q, nA.r);
        if (!inBounds(nx, ny, gridW_, gridH_)) continue;
        TileType t = tileAt(nx, ny);
        if (t == TileType::Void || t == TileType::Wall || t == TileType::Altar
            || t == TileType::Dogma) continue;
        if (!enemyHasElementalResist(type) && (t == TileType::Lava || t == TileType::Ice)) continue;
        int dist = hexDistanceAxial(nA, targetA);
        if (dist < bestDist) {
            bestDist = dist;
            bestX = nx;
            bestY = ny;
        }
    }
    return {bestX, bestY};
}

bool Renderer::enemyHasElementalResist(EnemyType type) const {
    return type == EnemyType::UnknownCreature;
}

bool Renderer::enemyThreatensCell(const Enemy& enemy, int gx, int gy) const {
    if (!enemy.alive) return false;
    Axial eA = offsetToAxialOddR(enemy.x, enemy.y);
    Axial cA = offsetToAxialOddR(gx, gy);
    int d = hexDistanceAxial(eA, cA);
    switch (enemy.type) {
        case EnemyType::ScoutDrone:
        case EnemyType::UnknownCreature:
            return d == 1;
        case EnemyType::LancerBot:
            return isDirectional(eA, cA, 2);
        case EnemyType::Turret:
            return isDirectional(eA, cA, 4);
        case EnemyType::ShockOrb:
            return d <= 1;
    }
    return false;
}

void Renderer::applyLineWeaponAt(int gx, int gy, ItemType weapon) {
    Axial pA = offsetToAxialOddR(playerX_, playerY_);
    Axial tA = offsetToAxialOddR(gx, gy);
    int maxRange = lineWeaponRange(weapon);
    if (hexDistanceAxial(pA, tA) > maxRange) return;
    if (!isDirectional(pA, tA, maxRange) && !(pA.q == tA.q && pA.r == tA.r)) return;

    for (size_t i = 0; i < enemies_.size(); ++i) {
        auto& e = enemies_[i];
        if (!e.alive) continue;
        Axial eA = offsetToAxialOddR(e.x, e.y);
        if (hexDistanceAxial(pA, eA) <= maxRange && isDirectional(pA, eA, maxRange)) {
            int ex = e.x, ey = e.y;
            e.alive = false;
            onEnemyKilled(i, ex, ey);
        }
    }
}

void Renderer::applyStasisCore() {
    Axial pA = offsetToAxialOddR(playerX_, playerY_);
    if (enemyFrozenTurns_.size() < enemies_.size())
        enemyFrozenTurns_.resize(enemies_.size(), 0);
    for (size_t i = 0; i < enemies_.size(); ++i) {
        if (!enemies_[i].alive) continue;
        Axial eA = offsetToAxialOddR(enemies_[i].x, enemies_[i].y);
        if (hexDistanceAxial(pA, eA) <= 2)
            enemyFrozenTurns_[i] = std::max(enemyFrozenTurns_[i], 2);
    }
}

void Renderer::onEnemyKilled(size_t index, int x, int y) {
    if (index >= enemies_.size()) return;
    if (enemies_[index].type != EnemyType::Turret) return;

    std::mt19937 rng(uint32_t(x * 31 + y * 17 + playerX_ * 13));
    std::uniform_int_distribution<int> roll(1, 6);
    if (roll(rng) == 1)
        loot_.push_back({x, y, ItemType::Exterminator, true});
}

bool Renderer::addItemToInventory(ItemType item, int count) {
    if (count <= 0) return false;

    if (itemCanStack(item)) {
        for (auto& slot : inventory_) {
            if (slot.type == item && slot.count > 0) {
                slot.count += count;
                syncInventoryUi();
                return true;
            }
        }
    } else {
        // РќРµСЃС‚Р°РєСѓРµРјС‹Рµ РїСЂРµРґРјРµС‚С‹: РµСЃР»Рё СѓР¶Рµ РµСЃС‚СЊ, РЅРµ РґРѕР±Р°РІР»СЏРµРј
        for (const auto& slot : inventory_)
            if (slot.type == item && slot.count > 0) return false;
    }

    // РС‰РµРј РїСѓСЃС‚РѕР№ СЃР»РѕС‚
    for (auto& slot : inventory_) {
        if (slot.type == ItemType::Empty || slot.count == 0) {
            slot.type = item;
            slot.count = count;
            syncInventoryUi();
            return true;
        }
    }
    return false;
}

void Renderer::runEnemyTurn(bool playerOnIce) {
    if (enemy_move_wait_.size() < enemies_.size())
        enemy_move_wait_.resize(enemies_.size(), 0);
    if (enemyFrozenTurns_.size() < enemies_.size())
        enemyFrozenTurns_.resize(enemies_.size(), 0);

    for (size_t i = 0; i < enemies_.size(); ++i) {
        if (!enemies_[i].alive) continue;

        auto& e = enemies_[i];
        bool enemyOnIce = (tileAt(e.x, e.y) == TileType::Ice);

        // Р—Р°РјРѕСЂРѕР·РєР°
        if (enemyFrozenTurns_[i] > 0) {
            if (playerOnIce && enemyOnIce) {
                enemyFrozenTurns_[i] = 0;
            } else {
                enemyFrozenTurns_[i]--;
                continue;
            }
        }

        // РЈРіСЂРѕР·Р° РёРіСЂРѕРєСѓ (Р°С‚Р°РєР°)
        if (enemyThreatensCell(e, playerX_, playerY_)) {
            playerAlive_ = false;
            setKiller(int(e.type));
            gameOver();
            return;
        }

        if (e.type == EnemyType::Turret) continue;

        // РџСЂРѕРІРµСЂРєР° С…РѕРґР° (С‡РµСЂРµРґРѕРІР°РЅРёРµ РґР»СЏ UnknownCreature)
        bool canMove = true;
        if (e.type == EnemyType::UnknownCreature) {
            if (enemy_move_wait_[i] > 0) {
                enemy_move_wait_[i] = 0;
                canMove = false;
            }
        }

        if (canMove) {
            auto [tx, ty] = bestEnemyStepToward(e.x, e.y, playerX_, playerY_, e.type);
            if (tx != e.x || ty != e.y) {
                e.x = tx;
                e.y = ty;
                if (e.type == EnemyType::UnknownCreature)
                    enemy_move_wait_[i] = 1;
                if (!enemyHasElementalResist(e.type) && tileAt(e.x, e.y) == TileType::Ice)
                    enemyFrozenTurns_[i] = 1;
            } else if (e.type == EnemyType::UnknownCreature) {
                enemy_move_wait_[i] = 1;
            }
        }
    }

    // РџСЂРѕРІРµСЂРєР° СЃС‚РѕР»РєРЅРѕРІРµРЅРёСЏ РїРѕСЃР»Рµ РґРІРёР¶РµРЅРёСЏ
    for (const auto& e : enemies_) {
        if (e.alive && e.x == playerX_ && e.y == playerY_) {
            playerAlive_ = false;
            setKiller(int(e.type));
            gameOver();
            return;
        }
    }
}
