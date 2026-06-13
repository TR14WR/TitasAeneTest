#ifndef TITASAENE_GAMETYPES_H
#define TITASAENE_GAMETYPES_H

#include <cstdint>

enum class TileType : uint8_t {
    Concrete = 0,
    Wall,
    Ice,
    Lava,
    Obsidian,
    Altar,
    ExitLeft,
    ExitRight,
    Entrance,
    Void,
    Dogma,
};

enum class ItemType : uint8_t {
    Empty = 0,
    Grenade,
    CryoGrenade,
    Molotov,
    ShockGrenade,
    Exterminator,   // Истребитель — линейный выстрел, раз в 2 хода, не стакается
    StasisCore,     // Статис-ядро — стан врагов в радиусе 2
    PhaseDecoder,   // Фазовый импульс — линейный урон, 3 клетки
};

#endif
