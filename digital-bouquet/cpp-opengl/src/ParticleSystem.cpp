#include "ParticleSystem.h"

#include <glad/glad.h>

#include <algorithm>
#include <numeric>
#include <random>

namespace {

struct CubeVertex {
    glm::vec3 pos;
    glm::vec3 normal;
};

constexpr CubeVertex kCubeVertices[24] = {
    // +X
    {{ 1, -1, -1}, { 1,  0,  0}}, {{ 1,  1, -1}, { 1,  0,  0}}, {{ 1,  1,  1}, { 1,  0,  0}}, {{ 1, -1,  1}, { 1,  0,  0}},
    // -X
    {{-1, -1,  1}, {-1,  0,  0}}, {{-1,  1,  1}, {-1,  0,  0}}, {{-1,  1, -1}, {-1,  0,  0}}, {{-1, -1, -1}, {-1,  0,  0}},
    // +Y
    {{-1,  1, -1}, { 0,  1,  0}}, {{-1,  1,  1}, { 0,  1,  0}}, {{ 1,  1,  1}, { 0,  1,  0}}, {{ 1,  1, -1}, { 0,  1,  0}},
    // -Y
    {{-1, -1,  1}, { 0, -1,  0}}, {{-1, -1, -1}, { 0, -1,  0}}, {{ 1, -1, -1}, { 0, -1,  0}}, {{ 1, -1,  1}, { 0, -1,  0}},
    // +Z
    {{-1, -1,  1}, { 0,  0,  1}}, {{ 1, -1,  1}, { 0,  0,  1}}, {{ 1,  1,  1}, { 0,  0,  1}}, {{-1,  1,  1}, { 0,  0,  1}},
    // -Z
    {{ 1, -1, -1}, { 0,  0, -1}}, {{-1, -1, -1}, { 0,  0, -1}}, {{-1,  1, -1}, { 0,  0, -1}}, {{ 1,  1, -1}, { 0,  0, -1}},
};

constexpr unsigned int kCubeIndices[36] = {
     0,  1,  2,  2,  3,  0,
     4,  5,  6,  6,  7,  4,
     8,  9, 10, 10, 11,  8,
    12, 13, 14, 14, 15, 12,
    16, 17, 18, 18, 19, 16,
    20, 21, 22, 22, 23, 20,
};

}  // namespace

ParticleSystem::~ParticleSystem() {
    destroy();
}

void ParticleSystem::buildFromSamples(const std::vector<VoxelSample>& samples, std::size_t maxParticles, unsigned int seed) {
    destroy();

    std::mt19937 rng(seed);
    std::vector<std::size_t> indices(samples.size());
    std::iota(indices.begin(), indices.end(), 0);
    if (samples.size() > maxParticles) {
        std::shuffle(indices.begin(), indices.end(), rng);
        indices.resize(maxParticles);
    }

    std::normal_distribution<float> normDist(0.0f, 1.0f);
    std::uniform_real_distribution<float> distRange(1.1f, 4.0f);
    std::uniform_real_distribution<float> phaseRange(0.0f, 6.2831853f);
    std::uniform_real_distribution<float> staggerRange(0.0f, 0.35f);
    const glm::vec3 drift(0.9f, 0.25f, 0.15f);

    std::vector<ParticleInstance> instances;
    instances.reserve(indices.size());
    for (std::size_t idx : indices) {
        const VoxelSample& s = samples[idx];
        glm::vec3 dir(normDist(rng), normDist(rng), normDist(rng));
        const float len = glm::length(dir);
        dir = (len > 1e-6f) ? (dir / len) : glm::vec3(0.0f, 0.0f, 1.0f);

        ParticleInstance inst;
        inst.origin = s.position;
        inst.target = s.position + dir * distRange(rng) + drift;
        inst.color = glm::clamp(s.color, 0.0f, 1.0f);
        inst.normal = s.normal;
        inst.params = glm::vec4(s.size, staggerRange(rng), phaseRange(rng), 0.85f);
        instances.push_back(inst);
    }

    m_instanceCount = instances.size();

    glGenVertexArrays(1, &m_vao);
    glGenBuffers(1, &m_cubeVbo);
    glGenBuffers(1, &m_cubeEbo);
    glGenBuffers(1, &m_instanceVbo);

    glBindVertexArray(m_vao);

    // Unit cube geometry
    glBindBuffer(GL_ARRAY_BUFFER, m_cubeVbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(kCubeVertices), kCubeVertices, GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_cubeEbo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(kCubeIndices), kCubeIndices, GL_STATIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(CubeVertex), reinterpret_cast<void*>(offsetof(CubeVertex, pos)));

    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(CubeVertex), reinterpret_cast<void*>(offsetof(CubeVertex, normal)));

    // Per-instance particle attributes
    glBindBuffer(GL_ARRAY_BUFFER, m_instanceVbo);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(instances.size() * sizeof(ParticleInstance)), instances.data(), GL_STATIC_DRAW);

    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(ParticleInstance), reinterpret_cast<void*>(offsetof(ParticleInstance, origin)));
    glVertexAttribDivisor(2, 1);

    glEnableVertexAttribArray(3);
    glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, sizeof(ParticleInstance), reinterpret_cast<void*>(offsetof(ParticleInstance, target)));
    glVertexAttribDivisor(3, 1);

    glEnableVertexAttribArray(4);
    glVertexAttribPointer(4, 3, GL_FLOAT, GL_FALSE, sizeof(ParticleInstance), reinterpret_cast<void*>(offsetof(ParticleInstance, color)));
    glVertexAttribDivisor(4, 1);

    glEnableVertexAttribArray(5);
    glVertexAttribPointer(5, 3, GL_FLOAT, GL_FALSE, sizeof(ParticleInstance), reinterpret_cast<void*>(offsetof(ParticleInstance, normal)));
    glVertexAttribDivisor(5, 1);

    glEnableVertexAttribArray(6);
    glVertexAttribPointer(6, 4, GL_FLOAT, GL_FALSE, sizeof(ParticleInstance), reinterpret_cast<void*>(offsetof(ParticleInstance, params)));
    glVertexAttribDivisor(6, 1);

    glBindVertexArray(0);
}

void ParticleSystem::drawInstanced() const {
    if (m_vao == 0 || m_instanceCount == 0) return;
    glBindVertexArray(m_vao);
    glDrawElementsInstanced(GL_TRIANGLES, 36, GL_UNSIGNED_INT, nullptr, static_cast<GLsizei>(m_instanceCount));
    glBindVertexArray(0);
}

void ParticleSystem::destroy() {
    if (m_instanceVbo != 0) {
        glDeleteBuffers(1, &m_instanceVbo);
        m_instanceVbo = 0;
    }
    if (m_cubeEbo != 0) {
        glDeleteBuffers(1, &m_cubeEbo);
        m_cubeEbo = 0;
    }
    if (m_cubeVbo != 0) {
        glDeleteBuffers(1, &m_cubeVbo);
        m_cubeVbo = 0;
    }
    if (m_vao != 0) {
        glDeleteVertexArrays(1, &m_vao);
        m_vao = 0;
    }
    m_instanceCount = 0;
}
