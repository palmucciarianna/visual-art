#pragma once

#include "Mesh.h"
#include <glm/glm.hpp>
#include <vector>

struct FoliageInstance {
    glm::vec3 pos;
    glm::vec3 dir;
    glm::vec3 scale;
    glm::vec3 color;
    float birth;
};

struct SphereInstance {
    glm::vec3 pos;
    float radius;
    glm::vec3 color;
    float birth;
};

struct TreeSettings {
    float height = 5.8f;
    float baseRadius = 1.60f;
    int branchLevels = 24;
    int branchesPerLevel = 12;
    int needlesPerTwig = 10;
    int ornamentCount = 40;
    float garlandTurns = 6.5f;
    int garlandSamples = 900;
    int fairyLightCount = 260;
    int snowCount = 350;
    int starCount = 240;
    float detail = 1.0f;
};

namespace TreeGen {

float treeRadiusAt(float z, float height, float baseRadius);
glm::vec3 garlandPoint(float p, const TreeSettings& cfg);

void buildSnowGround(std::vector<TreeVertex>& verts, std::vector<unsigned int>& indices);
void buildTrunk(const TreeSettings& cfg, std::vector<TreeVertex>& verts, std::vector<unsigned int>& indices);
void buildStar(const TreeSettings& cfg, std::vector<TreeVertex>& verts, std::vector<unsigned int>& indices);

std::vector<FoliageInstance> buildFoliage(const TreeSettings& cfg, unsigned int seed);
std::vector<SphereInstance> buildOrnaments(const TreeSettings& cfg, unsigned int seed);
std::vector<SphereInstance> buildGarland(const TreeSettings& cfg);
std::vector<SphereInstance> buildFairyLights(const TreeSettings& cfg);
std::vector<SphereInstance> buildSkyStars(const TreeSettings& cfg, unsigned int seed);
std::vector<SphereInstance> buildSnowParticles(const TreeSettings& cfg, unsigned int seed);

}  // namespace TreeGen
