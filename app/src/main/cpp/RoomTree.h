#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

struct RoomNode {
    RoomNode* parent = nullptr;
    std::unique_ptr<RoomNode> left = nullptr;
    std::unique_ptr<RoomNode> right = nullptr;

    std::string name;
    uint32_t seed = 0;

    struct EnemyState {
        int x = 0;
        int y = 0;
        uint8_t type = 0;
    };

    struct State {
        bool valid = false;

        int gridW = 0;
        int gridH = 0;
        std::vector<uint8_t> tiles; // Renderer::TileType values
        std::vector<uint8_t> lootTypes; // Renderer::ItemType values (0 means none)

        int playerX = 0;
        int playerY = 0;
        int playerFrozenTurns = 0;

        std::vector<EnemyState> enemies;
        std::vector<int> enemyFrozenTurns;
        std::vector<uint8_t> enemyMoveWait;

        int entranceX = 0;
        int entranceY = 0;
        int exitLeftX = 0;
        int exitLeftY = 0;
        int exitRightX = 0;
        int exitRightY = 0;

        // where to place player when entering this room next time
        int spawnX = 0;
        int spawnY = 0;
        bool hasSpawn = false;
    } state;
};

class RoomTree {
public:
    RoomTree();

    RoomNode* root() const { return root_.get(); }
    RoomNode* current() const { return current_; }
    const std::string& currentName() const;

    RoomNode* ensureLeft(RoomNode* node);
    RoomNode* ensureRight(RoomNode* node);

    bool canGoParent() const;
    void goParent();
    void goLeft();
    void goRight();

    int discoveredCount() const { return discoveredCount_; }

    static int depth(RoomNode* node);
    static bool isFinalRoom(RoomNode* node);

private:
    static uint32_t makeSeed();
    std::string makeName();

    std::unique_ptr<RoomNode> root_;
    RoomNode* current_ = nullptr;

    // name generator: A-1 .. A-9, then B-1 .. etc.
    char letter_ = 'A';
    int number_ = 1;

    int discoveredCount_ = 1; // root counts as discovered
};

