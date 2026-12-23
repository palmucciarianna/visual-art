#pragma once

#include "Flower.h"
#include <vector>

struct BouquetSettings {
    int numRoses = 4;
    int numLilies = 4;
    int numLeaves = 16;
    float scale = 1.0f;
    float flowerScale = 0.68f;
    float density = 1.0f;
};

class Bouquet {
public:
    std::vector<VoxelSample> generate(const BouquetSettings& settings) const;

private:
    static void buildPaper(std::vector<VoxelSample>& out, float scale, float density);
    static void buildBow(std::vector<VoxelSample>& out, float scale, float density);
};
