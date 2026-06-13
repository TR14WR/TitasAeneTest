#include "Renderer.h"
#include <game-activity/native_app_glue/android_native_app_glue.h>
#include <cmath>
#include <chrono>
#include "HexGrid.h"
#include "NativeConfig.h"
#include "RendererShaders.h"
#include "TextureAsset.h"

void Renderer::ensureTextureLoaded() {
    if (!cachedTexture_) {
        auto assetManager = app_->activity->assetManager;
        cachedTexture_ = TextureAsset::loadAsset(assetManager, "android_robot.png");
    }
}


namespace {
    void appendTriangle(std::vector<Index>& idx, Index a, Index b, Index c) {
        idx.push_back(a); idx.push_back(b); idx.push_back(c);
    }

    std::array<float,4> tintForTile(TileType t, float glow, bool light, bool animOn, float tSec, int x, int y) {
        auto mul = [glow](float r, float g, float b, float a) {
            return std::array<float,4>{r * glow, g * glow, b * glow, a};
        };
        using TT = TileType;
        switch (t) {
            case TT::Ice:
                return light ? mul(0.55f, 0.78f, 1.00f, 0.96f) : mul(0.10f, 0.45f, 1.00f, 0.95f);
            case TT::Obsidian:
                return light ? mul(0.45f, 0.28f, 0.58f, 0.98f) : mul(0.22f, 0.10f, 0.35f, 0.98f);
            case TT::Altar:
                return light ? mul(0.96f, 0.94f, 1.00f, 0.98f) : mul(0.85f, 0.80f, 1.00f, 0.98f);
            case TT::Dogma:
                if (animOn) {
                    float p = 0.5f + 0.5f * std::sin(tSec * 1.8f + float(x + y));
                    return light
                        ? mul(0.92f + 0.08f * p, 0.78f + 0.12f * p, 0.22f, 0.98f)
                        : mul(0.85f + 0.15f * p, 0.55f + 0.25f * p, 0.08f, 0.98f);
                }
                return light ? mul(0.95f, 0.82f, 0.28f, 0.98f) : mul(0.90f, 0.65f, 0.12f, 0.98f);
            case TT::Concrete:
                return light ? mul(0.78f, 0.81f, 0.86f, 0.96f) : mul(0.55f, 0.58f, 0.62f, 0.95f);
            case TT::Wall:
                return light ? mul(0.35f, 0.38f, 0.42f, 0.98f) : mul(0.05f, 0.05f, 0.06f, 0.98f);
            case TT::Lava:
                if (animOn) {
                    float p = 0.5f + 0.5f * std::sin(tSec * 2.2f + float(x + y));
                    return light
                        ? mul(0.95f + 0.05f * p, 0.35f + 0.20f * p, 0.12f, 0.98f)
                        : mul(0.85f + 0.15f * p, 0.12f + 0.18f * p, 0.05f, 0.98f);
                }
                return light ? mul(0.92f, 0.28f, 0.08f, 0.98f) : mul(1.00f, 0.20f, 0.05f, 0.98f);
            case TT::ExitLeft:
            case TT::ExitRight:
                if (animOn) {
                    float phase = (t == TT::ExitRight) ? 0.8f : 0.f;
                    float p = 0.5f + 0.5f * std::sin(tSec * 3.0f + phase);
                    return light
                        ? mul(0.95f, 0.82f + 0.12f * p, 0.18f, 0.98f)
                        : mul(0.75f + 0.25f * p, 0.65f + 0.25f * p, 0.10f, 0.98f);
                }
                return light ? mul(1.00f, 0.86f, 0.22f, 0.98f) : mul(1.00f, 0.90f, 0.10f, 0.98f);
            case TT::Entrance:
                if (animOn) {
                    float p = 0.5f + 0.5f * std::sin(tSec * 3.0f + 1.5f);
                    return light
                        ? mul(0.35f, 0.88f + 0.10f * p, 0.45f, 0.98f)
                        : mul(0.20f, 0.70f + 0.30f * p, 0.30f, 0.98f);
                }
                return light ? mul(0.30f, 0.92f, 0.42f, 0.98f) : mul(0.20f, 1.00f, 0.30f, 0.98f);
            default: return {0,0,0,0};
        }
    }
}

Renderer::ModelTint Renderer::makeQuad(float cx, float cy, float halfSize) {
    return makeRect(cx, cy, halfSize, halfSize);
}

Renderer::ModelTint Renderer::makeRect(float cx, float cy, float halfW, float halfH) {
    std::vector<Vertex> vertices = {
            Vertex(Vector3{cx + halfW, cy + halfH, 0}, Vector2{0,0}),
            Vertex(Vector3{cx - halfW, cy + halfH, 0}, Vector2{1,0}),
            Vertex(Vector3{cx - halfW, cy - halfH, 0}, Vector2{1,1}),
            Vertex(Vector3{cx + halfW, cy - halfH, 0}, Vector2{0,1})
    };
    std::vector<Index> indices = {0,1,2, 0,2,3};
    ensureTextureLoaded();
    return {Model(std::move(vertices), std::move(indices), cachedTexture_), {1,1,1,1}};
}

Renderer::ModelTint Renderer::makeHex(float cx, float cy, float radius) {
    std::vector<Vertex> vertices;
    vertices.reserve(7);
    vertices.emplace_back(Vector3{cx, cy, 0}, Vector2{0.5f, 0.5f});
    for (int i = 0; i < 6; ++i) {
        float angle = float(M_PI) / 180.f * (60.f * i);
        vertices.emplace_back(
                Vector3{cx + std::cos(angle) * radius, cy + std::sin(angle) * radius, 0},
                Vector2{0.5f, 0.5f});
    }
    std::vector<Index> indices;
    indices.reserve(18);
    for (Index i = 1; i <= 6; ++i) {
        Index j = (i == 6) ? 1 : (i + 1);
        appendTriangle(indices, 0, i, j);
    }
    ensureTextureLoaded();
    return {Model(std::move(vertices), std::move(indices), cachedTexture_), {1,1,1,1}};
}

void Renderer::appendTileDecorations(
        TileType t, float cx, float cy, float tileRadius,
        float glow, bool animOn, float tSec, int x, int y) {
    (void)animOn;
    (void)tSec;
    (void)x;
    (void)y;

    auto pushRect = [&](float rx, float ry, float hw, float hh, std::array<float,4> tint) {
        auto item = makeRect(rx, ry, hw, hh);
        item.tint = tint;
        models_.push_back(std::move(item));
    };

    const float r = tileRadius;
    // РЎРјРµС‰РµРЅРёРµ В«РІРЅРёР· РїРѕ СЌРєСЂР°РЅСѓВ» РІ РјРёСЂРѕРІС‹С… РєРѕРѕСЂРґРёРЅР°С‚Р°С… (Y РІРІРµСЂС…).
    const auto yDown = [&](float d) { return cy - d; };

    if (t == TileType::Entrance || t == TileType::ExitLeft || t == TileType::ExitRight) {
        const bool yellow = (t != TileType::Entrance);
        for (int i = 0; i < 4; ++i) {
            float step = (i + 1.f) / 5.f;
            float yy = cy + (r * 0.50f - step * r * 1.05f);
            float hw = r * (0.22f + 0.10f * float(i));
            float hh = r * 0.045f;
            std::array<float,4> stripe = yellow
                ? std::array<float,4>{0.55f * glow, 0.42f * glow, 0.04f * glow, 0.88f}
                : std::array<float,4>{0.06f * glow, 0.38f * glow, 0.10f * glow, 0.88f};
            pushRect(cx, yy, hw, hh, stripe);
        }
        return;
    }

    if (t == TileType::Altar) {
        auto obelisk = makeRect(cx, cy, r * 0.10f, r * 0.38f);
        obelisk.tint = {0.55f * glow, 0.35f * glow, 0.90f * glow, 0.95f};
        models_.push_back(std::move(obelisk));
        auto cap = makeHex(cx, cy + r * 0.42f, r * 0.14f);
        cap.tint = {0.70f * glow, 0.50f * glow, 1.00f * glow, 0.92f};
        models_.push_back(std::move(cap));
        auto base = makeRect(cx, yDown(r * 0.22f), r * 0.22f, r * 0.05f);
        base.tint = {0.45f * glow, 0.30f * glow, 0.75f * glow, 0.90f};
        models_.push_back(std::move(base));
        return;
    }

    if (t == TileType::Dogma) {
        auto slab = makeRect(cx, cy, r * 0.34f, r * 0.24f);
        slab.tint = {0.75f * glow, 0.58f * glow, 0.12f * glow, 0.95f};
        models_.push_back(std::move(slab));
        auto mark = makeRect(cx, cy + r * 0.06f, r * 0.18f, r * 0.04f);
        mark.tint = {0.95f * glow, 0.82f * glow, 0.25f * glow, 0.90f};
        models_.push_back(std::move(mark));
        auto gem = makeHex(cx, cy - r * 0.10f, r * 0.10f);
        gem.tint = {1.00f * glow, 0.88f * glow, 0.35f * glow, 0.92f};
        models_.push_back(std::move(gem));
        return;
    }

    if (t == TileType::Ice) {
        for (int w = 0; w < 3; ++w) {
            float baseY = cy + r * 0.28f - float(w) * r * 0.28f;
            for (int seg = -2; seg <= 2; ++seg) {
                float sx = cx + float(seg) * r * 0.18f;
                float sy = baseY - 0.06f * r * std::sin(float(seg) * 1.4f + float(w) * 0.8f);
                pushRect(sx, sy, r * 0.16f, r * 0.025f,
                         {0.55f * glow, 0.82f * glow, 1.00f * glow, 0.75f});
            }
        }
        return;
    }

    if (t == TileType::Lava) {
        const int bubbles = 5;
        for (int b = 0; b < bubbles; ++b) {
            float phase = float(b) * 1.7f + float(x * 3 + y);
            float bx = cx + std::cos(phase) * r * 0.35f;
            float by = cy - std::sin(phase * 1.3f) * r * 0.30f;
            float size = r * (0.06f + 0.025f * float(b % 3));
            auto bubble = makeHex(bx, by, size);
            bubble.tint = {1.00f * glow, 0.55f * glow, 0.18f * glow, 0.82f};
            models_.push_back(std::move(bubble));
        }
        for (int s = 0; s < 3; ++s) {
            float sy = cy + r * 0.20f - float(s) * r * 0.22f;
            pushRect(cx, sy, r * 0.38f, r * 0.022f,
                     {1.00f * glow, 0.42f * glow, 0.12f * glow, 0.55f});
        }
    }
}

void Renderer::createModels() {
    models_.clear();
    auto cfg = NativeConfigStore::get();
    float neon = cfg.neonIntensity;
    float neonMul = cfg.neonGrid ? 1.0f : 0.45f;
    bool animOn = cfg.fieldAnimations;
    float tSec = float(std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now().time_since_epoch()).count()) / 1000.0f;

    HexLayout layout = computeBoardLayout(1.f);
    float worldH = kProjectionHalfHeight * 2.f;
    float tileRadius = hexTileDrawRadius(layout, worldH, height_, 2.f);

    for (int y = 0; y < gridH_; ++y) {
        for (int x = 0; x < gridW_; ++x) {
            TileType t = tileAt(x, y);
            if (t == TileType::Void) continue;
            auto [cx, cy] = hexCellCenter(x, y, layout);
            auto item = makeHex(cx, cy, tileRadius);
            item.tint = tintForTile(t, neon * neonMul, cfg.lightTheme, animOn, tSec, x, y);

            if (x == selectedX_ && y == selectedY_) {
                item.tint[0] = clampf(item.tint[0] + 0.25f, 0,1);
                item.tint[1] = clampf(item.tint[1] + 0.25f, 0,1);
                item.tint[2] = clampf(item.tint[2] + 0.25f, 0,1);
                item.tint[3] = 1.0f;
            }
            if (inputMode_ == InputMode::GrenadeTargeting) {
                Axial pA = offsetToAxialOddR(playerX_, playerY_);
                Axial cA = offsetToAxialOddR(x, y);
                if (hexDistanceAxial(pA, cA) <= grenadeThrowRange_) {
                    item.tint[0] = clampf(item.tint[0] + 0.15f, 0,1);
                    item.tint[1] = clampf(item.tint[1] + 0.05f, 0,1);
                    item.tint[2] = clampf(item.tint[2] + 0.20f, 0,1);
                    item.tint[3] = 1.0f;
                }
            }
            if (selectedEnemyIndex_ >= 0 && selectedEnemyIndex_ < int(enemies_.size())) {
                const auto& e = enemies_[size_t(selectedEnemyIndex_)];
                if (enemyThreatensCell(e, x, y)) {
                    item.tint[0] = clampf(item.tint[0] + 0.35f, 0,1);
                    item.tint[1] = clampf(item.tint[1] + 0.35f, 0,1);
                    item.tint[2] = clampf(item.tint[2] + 0.05f, 0,1);
                    item.tint[3] = 1.0f;
                }
            }
            models_.push_back(std::move(item));
            appendTileDecorations(t, cx, cy, tileRadius, neon * neonMul, animOn, tSec, x, y);
        }
    }

    for (const auto& e : enemies_) {
        if (!e.alive) continue;
        auto [cx, cy] = hexCellCenter(e.x, e.y, layout);
        float bob = animOn ? (0.03f * std::sin(tSec * 2.3f + float(e.x*3 + e.y))) : 0.f;
        auto item = makeHex(cx, cy + bob, tileRadius * 0.65f);
        float g = neon * neonMul;
        switch (e.type) {
            case EnemyType::ScoutDrone:       item.tint = {1.00f*g, 0.15f*g, 0.25f*g, 0.98f}; break;
            case EnemyType::LancerBot:        item.tint = {1.00f*g, 0.55f*g, 0.15f*g, 0.98f}; break;
            case EnemyType::ShockOrb:         item.tint = {0.95f*g, 0.95f*g, 1.00f*g, 0.98f}; break;
            case EnemyType::UnknownCreature:  item.tint = {0.35f*g, 0.90f*g, 0.40f*g, 0.98f}; break;
            case EnemyType::Turret:           item.tint = {0.75f*g, 0.20f*g, 0.85f*g, 0.98f}; break;
        }
        models_.push_back(std::move(item));
    }

    for (const auto& l : loot_) {
        if (!l.alive) continue;
        auto [cx, cy] = hexCellCenter(l.x, l.y, layout);
        auto item = makeHex(cx, cy, tileRadius * 0.35f);
        switch (l.item) {
            case ItemType::Grenade:       item.tint = {0.02f,0.02f,0.02f,0.98f}; break;
            case ItemType::CryoGrenade:   item.tint = {0.10f,0.45f,1.00f,0.98f}; break;
            case ItemType::Molotov:       item.tint = {1.00f,0.20f,0.05f,0.98f}; break;
            case ItemType::ShockGrenade:  item.tint = {0.95f,0.95f,0.95f,0.98f}; break;
            case ItemType::Exterminator:  item.tint = {1.00f,0.85f,0.20f,0.98f}; break;
            case ItemType::StasisCore:    item.tint = {0.55f,0.25f,1.00f,0.98f}; break;
            case ItemType::PhaseDecoder:  item.tint = {0.20f,1.00f,0.90f,0.98f}; break;
            default: item.tint = {0,0,0,0}; break;
        }
        models_.push_back(std::move(item));
    }

    auto [px, py] = hexCellCenter(playerX_, playerY_, layout);
    float bob = animOn ? (0.03f * std::sin(tSec * 2.6f + 1.2f)) : 0.0f;
    auto pItem = makeHex(px, py + bob, tileRadius * 0.70f);
    float alpha = (playerFrozenTurns_ > 0) ? 0.55f : 0.98f;
    pItem.tint = {0.00f, neon, neon, alpha};
    models_.push_back(std::move(pItem));
}
