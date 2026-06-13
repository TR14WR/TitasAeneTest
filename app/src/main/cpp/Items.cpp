#include "Items.h"
#include <algorithm>

namespace {

    class NormalGrenade final : public GrenadeBase {
    public:
        NormalGrenade() : GrenadeBase(2) {}
        void applyTile(TileType&) const override {}
        void applyCharacter(bool& alive, int&) const override { alive = false; }
    };

    class CryoGrenade final : public GrenadeBase {
    public:
        CryoGrenade() : GrenadeBase(2) {}
        void applyTile(TileType& tile) const override {
            if (tile == TileType::Lava) tile = TileType::Obsidian;
            else if (tile == TileType::Concrete || tile == TileType::Ice) tile = TileType::Ice;
        }
        void applyCharacter(bool& alive, int& stunTurns) const override {
            if (alive) stunTurns = std::max(stunTurns, 1);
        }
    };

    class MolotovGrenade final : public GrenadeBase {
    public:
        MolotovGrenade() : GrenadeBase(2) {}
        void applyTile(TileType& tile) const override {
            if (tile == TileType::Ice) tile = TileType::Concrete;
        }
        void applyCharacter(bool& alive, int&) const override { alive = false; }
    };

    class ShockGrenade final : public GrenadeBase {
    public:
        ShockGrenade() : GrenadeBase(2) {}
        void applyTile(TileType&) const override {}
        void applyCharacter(bool& alive, int& stunTurns) const override {
            if (alive) stunTurns = std::max(stunTurns, 3);
        }
    };

} // anonymous namespace

const GrenadeBase* grenadeFromItem(ItemType item) {
    static const NormalGrenade kNormal;
    static const CryoGrenade   kCryo;
    static const MolotovGrenade kMolotov;
    static const ShockGrenade  kShock;

    switch (item) {
        case ItemType::Grenade:       return &kNormal;
        case ItemType::CryoGrenade:   return &kCryo;
        case ItemType::Molotov:       return &kMolotov;
        case ItemType::ShockGrenade:  return &kShock;
        default: return nullptr;
    }
}

bool itemIsGrenade(ItemType type) {
    switch (type) {
        case ItemType::Grenade:
        case ItemType::CryoGrenade:
        case ItemType::Molotov:
        case ItemType::ShockGrenade:
            return true;
        default: return false;
    }
}

bool itemIsLineWeapon(ItemType type) {
    return type == ItemType::Exterminator || type == ItemType::PhaseDecoder;
}

int lineWeaponRange(ItemType type) {
    switch (type) {
        case ItemType::Exterminator: return 4;
        case ItemType::PhaseDecoder: return 3;
        default: return 0;
    }
}

bool itemCanStack(ItemType type) {
    return type != ItemType::Exterminator;
}