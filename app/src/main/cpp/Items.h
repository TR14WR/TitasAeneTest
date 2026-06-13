#ifndef TITASAENE_ITEMS_H
#define TITASAENE_ITEMS_H

#include "GameTypes.h"

// Базовый класс гранаты
class GrenadeBase {
public:
    explicit GrenadeBase(int radiusCells) : radius_(radiusCells) {}
    virtual ~GrenadeBase() = default;

    int radius() const { return radius_; }

    virtual void applyTile(TileType& tile) const = 0;
    virtual void applyCharacter(bool& alive, int& stunTurns) const = 0;

private:
    int radius_;
};

// Фабрика гранат по ItemType
const GrenadeBase* grenadeFromItem(ItemType item);

// Утилиты для классификации предметов
bool itemIsGrenade(ItemType type);
bool itemIsLineWeapon(ItemType type);
int  lineWeaponRange(ItemType type);
bool itemCanStack(ItemType type);

#endif