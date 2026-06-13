#include "HexGrid.h"
#include <algorithm>
#include <cmath>

namespace {
    // flat-top: грань сверху
    std::pair<float,float> axialToWorld(float q, float r, float size, float left, float top) {
        float x = left + size * 1.5f * q;
        float y = top - size * std::sqrt(3.f) * (r + q * 0.5f);
        return {x, y};
    }
}

float clampf(float v, float lo, float hi) {
    return std::max(lo, std::min(hi, v));
}

bool inBounds(int x, int y, int w, int h) {
    return x >= 0 && x < w && y >= 0 && y < h;
}

Axial offsetToAxialOddR(int col, int row) {
    return { col - ((row - (row & 1)) / 2), row };
}

std::pair<int,int> axialToOffsetOddR(int q, int r) {
    return { q + ((r - (r & 1)) / 2), r };
}

int hexDistanceAxial(const Axial& a, const Axial& b) {
    int dq = a.q - b.q;
    int dr = a.r - b.r;
    int ds = (-a.q - a.r) - (-b.q - b.r);
    return (std::abs(dq) + std::abs(dr) + std::abs(ds)) / 2;
}

bool isDirectional(const Axial& from, const Axial& to, int maxSteps) {
    static const Axial dirs[6] = {{+1,0},{+1,-1},{0,-1},{-1,0},{-1,+1},{0,+1}};
    for (const auto& d : dirs) {
        for (int step = 1; step <= maxSteps; ++step) {
            Axial p{from.q + d.q * step, from.r + d.r * step};
            if (p.q == to.q && p.r == to.r) return true;
        }
    }
    return false;
}

HexLayout computeLayoutCentered(
        float worldW, float worldH,
        int gridW, int gridH,
        const std::vector<TileType>& tiles,
        float pad, float overlapScale)
{
    float bottomReserve = (overlapScale >= 0.99f) ? worldH * 0.22f : 0.f;
    float availW = std::max(0.1f, worldW - pad * 2.f);
    float availH = std::max(0.1f, worldH - pad * 2.f - bottomReserve);

    // flat‑top: ширина = 1.5 * r * (gridW + 0.5), высота = sqrt(3) * r * (gridH + 0.5)
    float rW = availW / (1.5f * (float(gridW) + 0.5f));
    float rH = availH / (std::sqrt(3.f) * (float(gridH) + 0.5f));
    float r = std::max(0.02f, std::min(rW, rH));

    float left = -worldW / 2.f + pad;
    float top  =  worldH / 2.f - pad;

    auto tileAt = [&](int x, int y) -> TileType {
        if (tiles.empty()) return TileType::Concrete;
        return tiles[size_t(y * gridW + x)];
    };

    // центрирование по занятым клеткам
    float min_x = 1e9f, max_x = -1e9f, min_y = 1e9f, max_y = -1e9f;
    for (int y = 0; y < gridH; ++y) {
        for (int x = 0; x < gridW; ++x) {
            if (!tiles.empty() && tileAt(x,y) == TileType::Void) continue;
            Axial a = offsetToAxialOddR(x, y);
            auto [cx, cy] = axialToWorld(float(a.q), float(a.r), r, left, top);
            min_x = std::min(min_x, cx);
            max_x = std::max(max_x, cx);
            min_y = std::min(min_y, cy);
            max_y = std::max(max_y, cy);
        }
    }
    if (min_x > max_x) return {r, left, top};

    left -= (min_x + max_x) * 0.5f;
    top  -= (min_y + max_y) * 0.5f;
    return {r, left, top};
}

std::pair<float,float> hexCellCenter(int gx, int gy, const HexLayout& layout) {
    Axial a = offsetToAxialOddR(gx, gy);
    return axialToWorld(float(a.q), float(a.r), layout.r, layout.left, layout.top);
}

float hexTileDrawRadius(const HexLayout& layout, float worldH, int viewportH, float gapPx) {
    if (viewportH <= 0) return layout.r * 0.92f;
    float gapWorld = gapPx * (worldH / float(viewportH));
    return std::max(layout.r * 0.5f, layout.r - gapWorld * 0.55f);
}

std::pair<int,int> screenPixelToGridCell(
        float xPx, float yPx,
        int viewportW, int viewportH,
        int gridW, int gridH,
        const std::vector<TileType>& tiles,
        float pad)
{
    if (viewportW <= 0 || viewportH <= 0) return {-1, -1};
    float aspect = float(viewportW) / float(viewportH);
    float worldH = 4.f;
    float worldW = worldH * aspect;
    HexLayout layout = computeLayoutCentered(worldW, worldH, gridW, gridH, tiles, pad, worldH * 0.20f);
    float nx = (xPx / float(viewportW)) * worldW - worldW / 2.f;
    float ny = (1.f - (yPx / float(viewportH))) * worldH - worldH / 2.f;
    int bestX = 0, bestY = 0;
    float bestDist2 = 1e9f;
    for (int y = 0; y < gridH; ++y) {
        for (int x = 0; x < gridW; ++x) {
            if (!tiles.empty() && tiles[size_t(y * gridW + x)] == TileType::Void) continue;
            auto [cx, cy] = hexCellCenter(x, y, layout);
            float dx = nx - cx, dy = ny - cy;
            float d2 = dx*dx + dy*dy;
            if (d2 < bestDist2) { bestDist2 = d2; bestX = x; bestY = y; }
        }
    }
    return {bestX, bestY};
}