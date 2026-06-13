#ifndef TITASAENE_HEXGRID_H
#define TITASAENE_HEXGRID_H

#include <utility>
#include <vector>
#include "GameTypes.h"

struct Axial {
    int q = 0;
    int r = 0;
};

struct HexLayout {
    float r = 0.1f;      // радиус описанной окружности
    float left = 0.f;    // мировые координаты bounding box
    float top = 0.f;
};

float clampf(float v, float lo, float hi);
bool inBounds(int x, int y, int w, int h);

Axial offsetToAxialOddR(int col, int row);
std::pair<int,int> axialToOffsetOddR(int q, int r);

int hexDistanceAxial(const Axial& a, const Axial& b);
bool isDirectional(const Axial& from, const Axial& to, int maxSteps);

HexLayout computeLayoutCentered(
        float worldW, float worldH,
        int gridW, int gridH,
        const std::vector<TileType>& tiles,
        float pad, float overlapScale);

std::pair<float,float> hexCellCenter(int gx, int gy, const HexLayout& layout);
float hexTileDrawRadius(const HexLayout& layout, float worldH, int viewportH, float gapPx);
std::pair<int,int> screenPixelToGridCell(
        float xPx, float yPx,
        int viewportW, int viewportH,
        int gridW, int gridH,
        const std::vector<TileType>& tiles,
        float pad);

#endif