#include "Scene.h"

#include <glad/glad.h>
#include <cmath>

namespace {

struct PrimVertex {
    glm::vec3 pos;
    glm::vec3 normal;
};

void buildSphereUnit(int stacks, int slices, std::vector<PrimVertex>& verts, std::vector<unsigned int>& idx) {
    constexpr float kPi = 3.14159265f;
    for (int i = 0; i <= stacks; ++i) {
        const float phi = kPi * static_cast<float>(i) / static_cast<float>(stacks);
        const float sp = std::sin(phi);
        const float cp = std::cos(phi);
        for (int j = 0; j <= slices; ++j) {
            const float theta = 2.0f * kPi * static_cast<float>(j) / static_cast<float>(slices);
            const glm::vec3 p(sp * std::cos(theta), sp * std::sin(theta), cp);
            verts.push_back({p, p});
        }
    }
    const int stride = slices + 1;
    for (int i = 0; i < stacks; ++i) {
        for (int j = 0; j < slices; ++j) {
            const unsigned int a = static_cast<unsigned int>(i * stride + j);
            const unsigned int b = a + static_cast<unsigned int>(stride);
            idx.push_back(a); idx.push_back(b); idx.push_back(a + 1);
            idx.push_back(b); idx.push_back(b + 1); idx.push_back(a + 1);
        }
    }
}

constexpr PrimVertex kNeedleVerts[6] = {
    {{ 0.00f, 0.00f,  0.00f}, { 0.0f, -1.0f,  0.0f}},
    {{ 0.14f, 0.28f,  0.00f}, { 0.6f,  0.2f,  0.8f}},
    {{ 0.00f, 0.28f,  0.14f}, { 0.0f,  0.2f,  1.0f}},
    {{-0.14f, 0.28f,  0.00f}, {-0.6f,  0.2f,  0.8f}},
    {{ 0.00f, 0.28f, -0.14f}, { 0.0f,  0.2f, -1.0f}},
    {{ 0.00f, 1.00f,  0.00f}, { 0.0f,  1.0f,  0.0f}},
};

constexpr unsigned int kNeedleIndices[24] = {
    0, 1, 2,  0, 2, 3,  0, 3, 4,  0, 4, 1,
    5, 2, 1,  5, 3, 2,  5, 4, 3,  5, 1, 4,
};

}  // namespace

InstancedSpheres::~InstancedSpheres() { destroy(); }

void InstancedSpheres::upload(const std::vector<SphereInstance>& instances) {
    destroy();
    if (instances.empty()) return;

    std::vector<PrimVertex> verts;
    std::vector<unsigned int> idx;
    buildSphereUnit(10, 14, verts, idx);

    glGenVertexArrays(1, &m_vao);
    glGenBuffers(1, &m_vbo);
    glGenBuffers(1, &m_ebo);
    glGenBuffers(1, &m_instVbo);

    glBindVertexArray(m_vao);
    glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(verts.size() * sizeof(PrimVertex)), verts.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, static_cast<GLsizeiptr>(idx.size() * sizeof(unsigned int)), idx.data(), GL_STATIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(PrimVertex), reinterpret_cast<void*>(offsetof(PrimVertex, pos)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(PrimVertex), reinterpret_cast<void*>(offsetof(PrimVertex, normal)));

    glBindBuffer(GL_ARRAY_BUFFER, m_instVbo);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(instances.size() * sizeof(SphereInstance)), instances.data(), GL_STATIC_DRAW);

    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(SphereInstance), reinterpret_cast<void*>(offsetof(SphereInstance, pos)));
    glVertexAttribDivisor(2, 1);

    glEnableVertexAttribArray(3);
    glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, sizeof(SphereInstance), reinterpret_cast<void*>(offsetof(SphereInstance, radius)));
    glVertexAttribDivisor(3, 1);

    glEnableVertexAttribArray(4);
    glVertexAttribPointer(4, 3, GL_FLOAT, GL_FALSE, sizeof(SphereInstance), reinterpret_cast<void*>(offsetof(SphereInstance, color)));
    glVertexAttribDivisor(4, 1);

    glEnableVertexAttribArray(5);
    glVertexAttribPointer(5, 1, GL_FLOAT, GL_FALSE, sizeof(SphereInstance), reinterpret_cast<void*>(offsetof(SphereInstance, birth)));
    glVertexAttribDivisor(5, 1);

    glBindVertexArray(0);
    m_indexCount = idx.size();
    m_instCount = instances.size();
}

void InstancedSpheres::draw() const {
    if (!m_vao || !m_instCount) return;
    glBindVertexArray(m_vao);
    glDrawElementsInstanced(GL_TRIANGLES, static_cast<GLsizei>(m_indexCount), GL_UNSIGNED_INT, nullptr, static_cast<GLsizei>(m_instCount));
    glBindVertexArray(0);
}

void InstancedSpheres::destroy() {
    if (m_instVbo) { glDeleteBuffers(1, &m_instVbo); m_instVbo = 0; }
    if (m_ebo) { glDeleteBuffers(1, &m_ebo); m_ebo = 0; }
    if (m_vbo) { glDeleteBuffers(1, &m_vbo); m_vbo = 0; }
    if (m_vao) { glDeleteVertexArrays(1, &m_vao); m_vao = 0; }
    m_indexCount = 0;
    m_instCount = 0;
}

InstancedFoliage::~InstancedFoliage() { destroy(); }

void InstancedFoliage::upload(const std::vector<FoliageInstance>& instances) {
    destroy();
    if (instances.empty()) return;

    glGenVertexArrays(1, &m_vao);
    glGenBuffers(1, &m_vbo);
    glGenBuffers(1, &m_ebo);
    glGenBuffers(1, &m_instVbo);

    glBindVertexArray(m_vao);
    glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(kNeedleVerts), kNeedleVerts, GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(kNeedleIndices), kNeedleIndices, GL_STATIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(PrimVertex), reinterpret_cast<void*>(offsetof(PrimVertex, pos)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(PrimVertex), reinterpret_cast<void*>(offsetof(PrimVertex, normal)));

    glBindBuffer(GL_ARRAY_BUFFER, m_instVbo);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(instances.size() * sizeof(FoliageInstance)), instances.data(), GL_STATIC_DRAW);

    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(FoliageInstance), reinterpret_cast<void*>(offsetof(FoliageInstance, pos)));
    glVertexAttribDivisor(2, 1);

    glEnableVertexAttribArray(3);
    glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, sizeof(FoliageInstance), reinterpret_cast<void*>(offsetof(FoliageInstance, dir)));
    glVertexAttribDivisor(3, 1);

    glEnableVertexAttribArray(4);
    glVertexAttribPointer(4, 3, GL_FLOAT, GL_FALSE, sizeof(FoliageInstance), reinterpret_cast<void*>(offsetof(FoliageInstance, scale)));
    glVertexAttribDivisor(4, 1);

    glEnableVertexAttribArray(5);
    glVertexAttribPointer(5, 3, GL_FLOAT, GL_FALSE, sizeof(FoliageInstance), reinterpret_cast<void*>(offsetof(FoliageInstance, color)));
    glVertexAttribDivisor(5, 1);

    glEnableVertexAttribArray(6);
    glVertexAttribPointer(6, 1, GL_FLOAT, GL_FALSE, sizeof(FoliageInstance), reinterpret_cast<void*>(offsetof(FoliageInstance, birth)));
    glVertexAttribDivisor(6, 1);

    glBindVertexArray(0);
    m_indexCount = 24;
    m_instCount = instances.size();
}

void InstancedFoliage::draw() const {
    if (!m_vao || !m_instCount) return;
    glBindVertexArray(m_vao);
    glDrawElementsInstanced(GL_TRIANGLES, static_cast<GLsizei>(m_indexCount), GL_UNSIGNED_INT, nullptr, static_cast<GLsizei>(m_instCount));
    glBindVertexArray(0);
}

void InstancedFoliage::destroy() {
    if (m_instVbo) { glDeleteBuffers(1, &m_instVbo); m_instVbo = 0; }
    if (m_ebo) { glDeleteBuffers(1, &m_ebo); m_ebo = 0; }
    if (m_vbo) { glDeleteBuffers(1, &m_vbo); m_vbo = 0; }
    if (m_vao) { glDeleteVertexArrays(1, &m_vao); m_vao = 0; }
    m_indexCount = 0;
    m_instCount = 0;
}

void Scene::build(const TreeSettings& settings, unsigned int seed) {
    std::vector<TreeVertex> verts;
    std::vector<unsigned int> idx;

    TreeGen::buildSnowGround(verts, idx);
    ground.upload(verts, idx);

    TreeGen::buildTrunk(settings, verts, idx);
    trunk.upload(verts, idx);

    TreeGen::buildStar(settings, verts, idx);
    star.upload(verts, idx);

    foliage.upload(TreeGen::buildFoliage(settings, seed));
    ornaments.upload(TreeGen::buildOrnaments(settings, seed));
    garland.upload(TreeGen::buildGarland(settings));
    lights.upload(TreeGen::buildFairyLights(settings));
    skyStars.upload(TreeGen::buildSkyStars(settings, seed));
    snow.upload(TreeGen::buildSnowParticles(settings, seed));
}

void Scene::destroy() {
    ground.destroy();
    trunk.destroy();
    star.destroy();
    foliage.destroy();
    ornaments.destroy();
    garland.destroy();
    lights.destroy();
    skyStars.destroy();
    snow.destroy();
}
