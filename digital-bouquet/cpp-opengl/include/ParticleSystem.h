#pragma once

#include "Flower.h"
#include <glm/glm.hpp>
#include <vector>

struct ParticleInstance {
    glm::vec3 origin;
    glm::vec3 target;
    glm::vec3 color;
    glm::vec3 normal;
    glm::vec4 params;  // x = size, y = stagger, z = seedPhase, w = swirlStrength
};

class ParticleSystem {
public:
    ParticleSystem() = default;
    ~ParticleSystem();

    ParticleSystem(const ParticleSystem&) = delete;
    ParticleSystem& operator=(const ParticleSystem&) = delete;

    void buildFromSamples(const std::vector<VoxelSample>& samples, std::size_t maxParticles, unsigned int seed);
    void drawInstanced() const;
    void destroy();

    std::size_t count() const { return m_instanceCount; }

private:
    unsigned int m_vao = 0;
    unsigned int m_cubeVbo = 0;
    unsigned int m_cubeEbo = 0;
    unsigned int m_instanceVbo = 0;
    std::size_t m_instanceCount = 0;
};
