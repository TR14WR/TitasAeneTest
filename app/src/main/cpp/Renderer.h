#ifndef ANDROIDGLINVESTIGATIONS_RENDERER_H
#define ANDROIDGLINVESTIGATIONS_RENDERER_H

#include <EGL/egl.h>
#include <array>
#include <cstdint>
#include <memory>
#include <unordered_set>
#include <vector>

#include "GameTypes.h"
#include "HexGrid.h"
#include "Model.h"
#include "Shader.h"
#include "TextureAsset.h"
#include "NativeConfig.h"
#include "RoomTree.h"
#include "Items.h"

struct android_app;

class Renderer {
public:
    using TileType = ::TileType;
    using ItemType = ::ItemType;

    explicit Renderer(android_app *pApp);
    ~Renderer();

    void render();

private:
    enum class EnemyType : uint8_t {
        ScoutDrone = 0,
        LancerBot,
        ShockOrb,
        UnknownCreature,
        Turret,
    };

    struct Enemy {
        int x = 0, y = 0;
        bool alive = true;
        EnemyType type = EnemyType::ScoutDrone;
    };

    struct ModelTint {
        Model model;
        std::array<float,4> tint;
    };

    // ---------- Инициализация / EGL ----------
    void initRenderer();
    void updateRenderArea();

    // ---------- Игровая логика ----------
    void resetGame();
    void loadRoom(RoomNode* room);
    void loadFinalRoom(RoomNode* room);
    void loadTutorialRoom();
    void saveRoom(RoomNode* room);
    void gameOver();
    void setKiller(int killerCode);

    bool isTutorialMode() const;
    void setTutorialPhase(int phase);
    void notifyTutorialPhase();
    void onTutorialPlayerMoved(int nx, int ny, TileType dest);
    void onTutorialEnemyInspected();
    void onTutorialGrenadeUsed();
    void onTutorialDeathRetry();

    void handleInput();
    void onTap(float xPx, float yPx);
    void applyMoveTo(int nx, int ny);

    void runEnemyTurn(bool playerOnIce);
    void onEnemyKilled(size_t index, int x, int y);

    bool enemyHasElementalResist(EnemyType type) const;
    bool enemyThreatensCell(const Enemy& enemy, int gx, int gy) const;
    std::pair<int,int> bestEnemyStepToward(int fromX, int fromY, int targetX, int targetY, EnemyType type) const;
    std::pair<int,int> bestNeighborFrom(int fromX, int fromY, int targetX, int targetY) const;

    // ---------- Инвентарь / предметы ----------
    void syncInventoryUi();
    void applyGrenadeAt(int gx, int gy);
    void applyLineWeaponAt(int gx, int gy, ItemType weapon);
    void applyStasisCore();
    bool addItemToInventory(ItemType item, int count);

    // ---------- Молитвы / концовка ----------
    void applyPrayer(int index);
    void applyEndingChoice(int choice);
    void tryInteractDogma();

    // ---------- Визуализация ----------
    void createModels();
    ModelTint makeQuad(float cx, float cy, float halfSize);
    ModelTint makeRect(float cx, float cy, float halfW, float halfH);
    ModelTint makeHex(float cx, float cy, float radius);
    void appendTileDecorations(TileType t, float cx, float cy, float tileRadius,
                               float glow, bool animOn, float tSec, int x, int y);
    void ensureTextureLoaded();

    // ---------- Утилиты ----------
    void worldSize(float& w, float& h) const;
    HexLayout computeBoardLayout(float overlapScale) const;
    TileType tileAt(int x, int y) const;
    size_t tileIndex(int x, int y) const;
    bool uiBlocksGameInput() const;
    void syncInputGate() const;

    android_app* app_;
    EGLDisplay display_;
    EGLSurface surface_;
    EGLContext context_;
    EGLint width_, height_;
    bool shaderNeedsNewProjectionMatrix_ = true;

    std::unique_ptr<Shader> shader_;
    std::vector<ModelTint> models_;
    std::shared_ptr<TextureAsset> cachedTexture_;

    int gridW_ = 7, gridH_ = 9;
    int board_radius_ = 3;
    int playerX_ = 0, playerY_ = 0;
    int entranceX_ = 0, entranceY_ = 0;
    int exitLeftX_ = 0, exitLeftY_ = 0;
    int exitRightX_ = 0, exitRightY_ = 0;
    int playerFrozenTurns_ = 0;
    bool playerAlive_ = true;
    std::vector<Enemy> enemies_;
    std::vector<int> enemyFrozenTurns_;
    std::vector<uint8_t> enemy_move_wait_;
    std::vector<TileType> tiles_;
    int selectedX_ = -1, selectedY_ = -1;
    int selectedEnemyIndex_ = -1;
    RoomTree rooms_;
    bool isGameOver_ = false;
    bool prayerOverlayOpen_ = false;
    bool endingOverlayOpen_ = false;
    bool glossaryOverlayOpen_ = false;
    bool lavaResist_ = false;
    bool iceResist_ = false;
    std::unordered_set<char> altarLettersSpawned_;

    enum class InputMode : uint8_t {
        Normal = 0,
        GrenadeTargeting,
        LineWeaponTargeting,
    };
    InputMode inputMode_ = InputMode::Normal;

    struct InventorySlot {
        ItemType type = ItemType::Empty;
        int count = 0;
    };
    int inventoryCapacity_ = 5;
    std::vector<InventorySlot> inventory_;
    int activeInventorySlot_ = -1;
    int grenadeThrowRange_ = 4;
    int grenadeExplosionRadius_ = 2;
    int exterminator_cooldown_ = 0;

    struct LootDrop {
        int x = 0, y = 0;
        ItemType item = ItemType::Empty;
        bool alive = true;
    };
    std::vector<LootDrop> loot_;

    int tutorialPhase_ = 0;
    int tutorialStartX_ = 0;
    int tutorialStartY_ = 0;
    bool tutorialFinished_ = false;

    int lastKillerType_ = -1;
};

#endif