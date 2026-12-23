#pragma once

#include <glm/glm.hpp>
#include <vector>

struct VoxelSample {
    glm::vec3 position;
    glm::vec3 normal;
    glm::vec3 color;
    float size;
};

namespace FlowerGen {

void buildLily(
    std::vector<VoxelSample>& out,
    const glm::vec3& center,
    float scale,
    float rotation,
    float density
);

void buildRose(
    std::vector<VoxelSample>& out,
    const glm::vec3& center,
    float scale,
    float rotation,
    float density
);

void buildLeaf(
    std::vector<VoxelSample>& out,
    const glm::vec3& center,
    float angle,
    float scale,
    float tilt,
    float density
);

void buildStem(
    std::vector<VoxelSample>& out,
    float x,
    float y,
    float height,
    int count,
    float phase
);

glm::vec3 computeGridNormal(
    const glm::vec3& p,
    const glm::vec3& pu,
    const glm::vec3& pv
);

}  // namespace FlowerGen
