#include "Renderer.h"
#include <random>
#include "HexGrid.h"
#include "JniUi.h"
#include "Items.h"
#include "NativeConfig.h"


namespace {
    bool isSpecialCell(int x, int y, int px, int py, int ex, int ey, int lx, int ly, int rx, int ry) {
        return (x == px && y == py) || (x == ex && y == ey)
               || (x == lx && y == ly) || (x == rx && y == ry);
    }
}

void Renderer::saveRoom(RoomNode* room) {
    if (!room) return;
    auto& s = room->state;
    s.valid = true;
    s.gridW = gridW_; s.gridH = gridH_;
    s.tiles.resize(size_t(gridW_ * gridH_));
    s.lootTypes.resize(size_t(gridW_ * gridH_));
    for (size_t i = 0; i < s.tiles.size(); ++i) {
        s.tiles[i] = uint8_t(tiles_[i]);
        s.lootTypes[i] = uint8_t(ItemType::Empty);
    }
    for (const auto& l : loot_) {
        if (!l.alive || !inBounds(l.x, l.y, gridW_, gridH_)) continue;
        s.lootTypes[tileIndex(l.x, l.y)] = uint8_t(l.item);
    }
    s.playerX = playerX_; s.playerY = playerY_;
    s.playerFrozenTurns = playerFrozenTurns_;
    s.enemies.clear();
    for (const auto& e : enemies_) {
        if (e.alive) s.enemies.push_back({e.x, e.y, uint8_t(e.type)});
    }
    s.enemyFrozenTurns.clear();
    s.enemyMoveWait.clear();
    for (size_t i = 0; i < enemies_.size(); ++i) {
        if (!enemies_[i].alive) continue;
        int fr = (i < enemyFrozenTurns_.size()) ? enemyFrozenTurns_[i] : 0;
        s.enemyFrozenTurns.push_back(fr);
        int mw = (i < enemy_move_wait_.size()) ? int(enemy_move_wait_[i]) : 0;
        s.enemyMoveWait.push_back(uint8_t(mw));
    }
    s.entranceX = entranceX_; s.entranceY = entranceY_;
    s.exitLeftX = exitLeftX_; s.exitLeftY = exitLeftY_;
    s.exitRightX = exitRightX_; s.exitRightY = exitRightY_;
}

void Renderer::loadRoom(RoomNode* room) {
    if (!room) return;
    isGameOver_ = false;
    JniUi::hideDeathScreen();

    if (!room->state.valid && RoomTree::isFinalRoom(room)) {
        loadFinalRoom(room);
        return;
    }

    if (room->state.valid) {
        const auto& s = room->state;
        gridW_ = s.gridW; gridH_ = s.gridH;
        tiles_.assign(size_t(gridW_ * gridH_), TileType::Void);
        loot_.clear();
        for (size_t i = 0; i < tiles_.size() && i < s.tiles.size(); ++i) {
            tiles_[i] = TileType(s.tiles[i]);
            if (i < s.lootTypes.size() && s.lootTypes[i] != uint8_t(ItemType::Empty))
                loot_.push_back({int(i % gridW_), int(i / gridW_), ItemType(s.lootTypes[i]), true});
        }
        for (size_t i = 0; i < tiles_.size(); ++i) {
            if (tiles_[i] == TileType::Altar && !room->name.empty())
                altarLettersSpawned_.insert(room->name[0]);
        }
        entranceX_ = s.entranceX; entranceY_ = s.entranceY;
        exitLeftX_ = s.exitLeftX; exitLeftY_ = s.exitLeftY;
        exitRightX_ = s.exitRightX; exitRightY_ = s.exitRightY;

        enemies_.clear();
        for (const auto& ee : s.enemies)
            enemies_.push_back({ee.x, ee.y, true, EnemyType(ee.type)});
        enemyFrozenTurns_ = s.enemyFrozenTurns;
        if (enemyFrozenTurns_.size() < enemies_.size())
            enemyFrozenTurns_.resize(enemies_.size(), 0);
        enemy_move_wait_ = s.enemyMoveWait;
        if (enemy_move_wait_.size() < enemies_.size())
            enemy_move_wait_.resize(enemies_.size(), 0);

        playerX_ = s.playerX; playerY_ = s.playerY;
        playerFrozenTurns_ = s.playerFrozenTurns;
        if (s.hasSpawn) {
            playerX_ = s.spawnX; playerY_ = s.spawnY;
            room->state.hasSpawn = false;
        }
        selectedX_ = selectedY_ = -1;
        selectedEnemyIndex_ = -1;
        JniUi::setRoomName(room->name.c_str());
        if (RoomTree::isFinalRoom(room)) {
            tryInteractDogma();
        }
        return;
    }

    // ---------- Р“РµРЅРµСЂР°С†РёСЏ РЅРѕРІРѕР№ РєРѕРјРЅР°С‚С‹ ----------
    std::mt19937 rng(room->seed);
    std::uniform_real_distribution<float> uf(0.f, 1.f);

    // РЎР»СѓС‡Р°Р№РЅС‹Р№ РЅРµС‡С‘С‚РЅС‹Р№ СЂР°РґРёСѓСЃ
    std::uniform_int_distribution<int> radiusPick(0, 1);
    int R = radiusPick(rng) == 0 ? 3 : 5;
    board_radius_ = R;

    // Р“РµРЅРµСЂР°С†РёСЏ С‚Р°Р№Р»РѕРІ СЃС‚СЂРѕРіРѕ С‡РµСЂРµР· rMin / rMax
    std::vector<Axial> cells;
    cells.reserve(1 + 3 * R * (R + 1));
    for (int q = -R; q <= R; ++q) {
        int rMin = std::max(-R, -q - R);
        int rMax = std::min( R, -q + R);
        for (int r = rMin; r <= rMax; ++r) {
            cells.push_back({q, r});
        }
    }

    // Offset РіСЂР°РЅРёС†С‹
    int min_col = 1e9, min_row = 1e9, max_col = -1e9, max_row = -1e9;
    for (const auto& a : cells) {
        auto [c, row] = axialToOffsetOddR(a.q, a.r);
        min_col = std::min(min_col, c); max_col = std::max(max_col, c);
        min_row = std::min(min_row, row); max_row = std::max(max_row, row);
    }
    const int shift_x = -min_col, shift_y = -min_row;
    gridW_ = (max_col - min_col) + 1;
    gridH_ = (max_row - min_row) + 1;

    tiles_.assign(size_t(gridW_ * gridH_), TileType::Void);
    loot_.clear();
    for (const auto& a : cells) {
        auto [c, row] = axialToOffsetOddR(a.q, a.r);
        tiles_[tileIndex(c + shift_x, row + shift_y)] = TileType::Concrete;
    }

    // РљР»СЋС‡РµРІС‹Рµ С‚РѕС‡РєРё
    auto place = [&](int q, int r) {
        auto [c, row] = axialToOffsetOddR(q, r);
        return std::pair{c + shift_x, row + shift_y};
    };
    std::tie(playerX_, playerY_) = place(0, +R);
    entranceX_ = playerX_; entranceY_ = playerY_;
    std::tie(exitLeftX_, exitLeftY_) = place(-R, 0);
    std::tie(exitRightX_, exitRightY_) = place(+R, -R);

    // Р’С…РѕРґ РІ СЂРѕРґРёС‚РµР»СЊСЃРєСѓСЋ РєРѕРјРЅР°С‚Сѓ (РµСЃР»Рё РµСЃС‚СЊ)
    if (rooms_.canGoParent()) {
        tiles_[tileIndex(entranceX_, entranceY_)] = TileType::Entrance;
    }

    // Р’С‹С…РѕРґС‹
    tiles_[tileIndex(exitLeftX_, exitLeftY_)] = TileType::ExitLeft;
    tiles_[tileIndex(exitRightX_, exitRightY_)] = TileType::ExitRight;

    // Р’СЂР°РіРё
    enemies_.clear();
    int enemy_count = 2 + std::uniform_int_distribution<int>(0, 2)(rng);
    std::vector<std::pair<int,int>> spawn_cells;
    for (const auto& a : cells) {
        auto [c, row] = axialToOffsetOddR(a.q, a.r);
        c += shift_x; row += shift_y;
        if (isSpecialCell(c, row, playerX_, playerY_, entranceX_, entranceY_,
                          exitLeftX_, exitLeftY_, exitRightX_, exitRightY_))
            continue;
        spawn_cells.push_back({c, row});
    }

    std::uniform_int_distribution<int> cellPick(0, std::max(0, int(spawn_cells.size())-1));
    std::uniform_int_distribution<int> etRoll(0, 4);
    for (int n = 0; n < enemy_count; ++n) {
        bool placed = false;
        for (int attempt = 0; attempt < 100; ++attempt) {
            if (spawn_cells.empty()) break;
            auto [ex, ey] = spawn_cells[cellPick(rng)];
            if (tileAt(ex, ey) != TileType::Concrete) continue;
            bool occupied = false;
            for (const auto& e : enemies_) {
                if (e.alive && e.x == ex && e.y == ey) { occupied = true; break; }
            }
            if (occupied) continue;
            EnemyType t = EnemyType(etRoll(rng));
            enemies_.push_back({ex, ey, true, t});
            placed = true;
            break;
        }
        if (!placed) {
            for (auto& candidate : spawn_cells) {
                auto [ex, ey] = candidate;
                bool taken = false;
                for (const auto& e : enemies_) {
                    if (e.alive && e.x == ex && e.y == ey) { taken = true; break; }
                }
                if (!taken) {
                    enemies_.push_back({ex, ey, true, EnemyType::ScoutDrone});
                    break;
                }
            }
        }
    }

    enemyFrozenTurns_.assign(enemies_.size(), 0);
    enemy_move_wait_.assign(enemies_.size(), 0);
    playerFrozenTurns_ = 0;
    selectedX_ = selectedY_ = selectedEnemyIndex_ = -1;
    cachedTexture_.reset();

    // РђР»С‚Р°СЂСЊ
    if (!room->name.empty() && altarLettersSpawned_.count(room->name[0]) == 0) {
        std::uniform_int_distribution<int> axRoll(1, gridW_-2), ayRoll(1, gridH_-2);
        for (int attempt = 0; attempt < 120; ++attempt) {
            int ax = axRoll(rng), ay = ayRoll(rng);
            if (tileAt(ax, ay) != TileType::Concrete) continue;
            if (isSpecialCell(ax, ay, playerX_, playerY_, entranceX_, entranceY_,
                              exitLeftX_, exitLeftY_, exitRightX_, exitRightY_))
                continue;
            tiles_[tileIndex(ax, ay)] = TileType::Altar;
            altarLettersSpawned_.insert(room->name[0]);
            break;
        }
    }

    // РЎС‚РµРЅС‹, Р»Р°РІР°, Р»С‘Рґ
    for (int y = 0; y < gridH_; ++y) {
        for (int x = 0; x < gridW_; ++x) {
            if (tileAt(x, y) != TileType::Concrete) continue;
            if (isSpecialCell(x, y, playerX_, playerY_, entranceX_, entranceY_,
                              exitLeftX_, exitLeftY_, exitRightX_, exitRightY_))
                continue;
            float r0 = uf(rng);
            if (r0 < 0.10f) tiles_[tileIndex(x, y)] = TileType::Wall;
            else if (r0 < 0.18f) tiles_[tileIndex(x, y)] = TileType::Lava;
            else if (r0 < 0.30f) tiles_[tileIndex(x, y)] = TileType::Ice;
        }
    }

    // РЈР±РёСЂР°РµРј СЃРѕСЃРµРґСЃС‚РІРѕ Р»Р°РІС‹ Рё Р»СЊРґР°
    for (int y = 0; y < gridH_; ++y) {
        for (int x = 0; x < gridW_; ++x) {
            TileType t = tileAt(x, y);
            if (t != TileType::Lava && t != TileType::Ice) continue;
            Axial cur = offsetToAxialOddR(x, y);
            static const Axial dirs[6] = {{+1,0},{+1,-1},{0,-1},{-1,0},{-1,+1},{0,+1}};
            for (auto d : dirs) {
                Axial nb{cur.q + d.q, cur.r + d.r};
                auto [nx, ny] = axialToOffsetOddR(nb.q, nb.r);
                if (!inBounds(nx, ny, gridW_, gridH_)) continue;
                TileType nt = tileAt(nx, ny);
                if ((t == TileType::Lava && nt == TileType::Ice) ||
                    (t == TileType::Ice && nt == TileType::Lava)) {
                    tiles_[tileIndex(x, y)] = TileType::Concrete;
                    tiles_[tileIndex(nx, ny)] = TileType::Concrete;
                }
            }
        }
    }

    // Р›СѓС‚
    int lootToSpawn = 3;
    std::uniform_int_distribution<int> xRoll(0, gridW_-1), yRoll(0, gridH_-1);
    const ItemType itemPool[] = {
            ItemType::Grenade, ItemType::CryoGrenade, ItemType::Molotov, ItemType::ShockGrenade,
            ItemType::StasisCore, ItemType::PhaseDecoder
    };
    std::uniform_int_distribution<int> itemPick(0, std::size(itemPool) - 1);
    for (int k = 0; k < lootToSpawn; ++k) {
        for (int attempt = 0; attempt < 50; ++attempt) {
            int x = xRoll(rng), y = yRoll(rng);
            TileType cell = tileAt(x, y);
            if (cell != TileType::Concrete && cell != TileType::Ice) continue;
            bool occupied = false;
            for (auto& l : loot_) if (l.alive && l.x == x && l.y == y) { occupied = true; break; }
            if (occupied) continue;
            loot_.push_back({x, y, itemPool[itemPick(rng)], true});
            break;
        }
    }

    JniUi::setRoomName(room->name.c_str());
    saveRoom(room);
}

void Renderer::loadFinalRoom(RoomNode* room) {
    isGameOver_ = false;
    JniUi::hideDeathScreen();
    prayerOverlayOpen_ = false;
    endingOverlayOpen_ = false;
    inputMode_ = InputMode::Normal;
    activeInventorySlot_ = -1;
    selectedEnemyIndex_ = -1;
    playerFrozenTurns_ = 0;
    cachedTexture_.reset();

    const int R = 1;
    board_radius_ = R;

    std::vector<Axial> cells;
    for (int q = -R; q <= R; ++q) {
        int rMin = std::max(-R, -q - R);
        int rMax = std::min(R, -q + R);
        for (int r = rMin; r <= rMax; ++r) {
            cells.push_back({q, r});
        }
    }

    int min_col = 1000000, min_row = 1000000, max_col = -1000000, max_row = -1000000;
    for (const auto& a : cells) {
        auto [c, row] = axialToOffsetOddR(a.q, a.r);
        min_col = std::min(min_col, c);
        max_col = std::max(max_col, c);
        min_row = std::min(min_row, row);
        max_row = std::max(max_row, row);
    }
    const int shift_x = -min_col, shift_y = -min_row;
    gridW_ = (max_col - min_col) + 1;
    gridH_ = (max_row - min_row) + 1;

    tiles_.assign(size_t(gridW_ * gridH_), TileType::Void);
    loot_.clear();
    enemies_.clear();
    enemyFrozenTurns_.clear();
    enemy_move_wait_.clear();

    auto place = [&](int q, int r) {
        auto [c, row] = axialToOffsetOddR(q, r);
        return std::pair{c + shift_x, row + shift_y};
    };

    int dogmaX = 0, dogmaY = 0;
    std::tie(dogmaX, dogmaY) = place(0, 0);
    tiles_[tileIndex(dogmaX, dogmaY)] = TileType::Dogma;

    playerX_ = dogmaX;
    playerY_ = dogmaY;
    entranceX_ = dogmaX;
    entranceY_ = dogmaY;
    exitLeftX_ = exitLeftY_ = exitRightX_ = exitRightY_ = -1;

    selectedX_ = selectedY_ = -1;
    JniUi::setRoomName(room->name.c_str());
    saveRoom(room);
}

bool Renderer::isTutorialMode() const {
    return NativeConfigStore::get().tutorialMode && !tutorialFinished_;
}

void Renderer::setTutorialPhase(int phase) {
    if (phase < 0) return;
    tutorialPhase_ = phase;
    notifyTutorialPhase();
}

void Renderer::notifyTutorialPhase() {
    if (isTutorialMode()) {
        JniUi::onTutorialPhaseChanged(tutorialPhase_);
    }
}

void Renderer::onTutorialDeathRetry() {
    if (!NativeConfigStore::get().tutorialMode) return;
    tutorialPhase_ = 0;
    isGameOver_ = false;
    playerAlive_ = true;
    JniUi::hideDeathScreen();
    loadTutorialRoom();
    notifyTutorialPhase();
}

void Renderer::loadTutorialRoom() {
    isGameOver_ = false;
    JniUi::hideDeathScreen();
    prayerOverlayOpen_ = false;
    endingOverlayOpen_ = false;
    inputMode_ = InputMode::Normal;
    activeInventorySlot_ = -1;
    selectedEnemyIndex_ = -1;
    playerFrozenTurns_ = 0;
    cachedTexture_.reset();

    const int R = 2;
    board_radius_ = R;

    std::vector<Axial> cells;
    cells.reserve(1 + 3 * R * (R + 1));
    for (int q = -R; q <= R; ++q) {
        int rMin = std::max(-R, -q - R);
        int rMax = std::min(R, -q + R);
        for (int r = rMin; r <= rMax; ++r) {
            cells.push_back({q, r});
        }
    }

    int min_col = 1000000, min_row = 1000000, max_col = -1000000, max_row = -1000000;
    for (const auto& a : cells) {
        auto [c, row] = axialToOffsetOddR(a.q, a.r);
        min_col = std::min(min_col, c);
        max_col = std::max(max_col, c);
        min_row = std::min(min_row, row);
        max_row = std::max(max_row, row);
    }
    const int shift_x = -min_col, shift_y = -min_row;
    gridW_ = (max_col - min_col) + 1;
    gridH_ = (max_row - min_row) + 1;

    tiles_.assign(size_t(gridW_ * gridH_), TileType::Void);
    loot_.clear();
    for (const auto& a : cells) {
        auto [c, row] = axialToOffsetOddR(a.q, a.r);
        tiles_[tileIndex(c + shift_x, row + shift_y)] = TileType::Concrete;
    }

    auto place = [&](int q, int r) {
        auto [c, row] = axialToOffsetOddR(q, r);
        return std::pair{c + shift_x, row + shift_y};
    };

    std::tie(playerX_, playerY_) = place(0, +R);
    tutorialStartX_ = playerX_;
    tutorialStartY_ = playerY_;
    entranceX_ = playerX_;
    entranceY_ = playerY_;
    std::tie(exitLeftX_, exitLeftY_) = place(-R, 0);
    std::tie(exitRightX_, exitRightY_) = place(+R, -R);

    tiles_[tileIndex(exitRightX_, exitRightY_)] = TileType::ExitRight;
    tiles_[tileIndex(exitLeftX_, exitLeftY_)] = TileType::Concrete;

    auto [iceX, iceY] = place(0, 0);
    tiles_[tileIndex(iceX, iceY)] = TileType::Ice;

    auto [scoutX, scoutY] = place(+1, 0);
    enemies_.clear();
    enemies_.push_back({scoutX, scoutY, true, EnemyType::ScoutDrone});
    enemyFrozenTurns_.assign(1, 0);
    enemy_move_wait_.assign(1, 0);

    selectedX_ = selectedY_ = -1;
    selectedEnemyIndex_ = -1;
    JniUi::setRoomName(JniUi::localizedString(NativeStr::RoomTutorial).c_str());
}

void Renderer::onTutorialEnemyInspected() {
    if (!isTutorialMode() || tutorialPhase_ != 1) return;
    setTutorialPhase(2);
}

void Renderer::onTutorialGrenadeUsed() {
    if (!isTutorialMode() || tutorialPhase_ != 3) return;
    setTutorialPhase(4);
}

void Renderer::onTutorialPlayerMoved(int nx, int ny, TileType dest) {
    if (!isTutorialMode()) return;

    switch (tutorialPhase_) {
        case 0:
            if (nx != tutorialStartX_ || ny != tutorialStartY_) {
                setTutorialPhase(1);
            }
            break;
        case 2:
            if (nx != tutorialStartX_ || ny != tutorialStartY_) {
                setTutorialPhase(3);
            }
            break;
        case 4:
            if (dest == TileType::Ice) {
                setTutorialPhase(5);
            }
            break;
        case 5:
            if (dest == TileType::ExitRight || dest == TileType::ExitLeft) {
                tutorialFinished_ = true;
                JniUi::onTutorialFinished();
            }
            break;
        default:
            break;
    }
}
