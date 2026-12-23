#include "Renderer.h"

#include <glad/glad.h>

bool Renderer::init(const std::string& shaderDir) {
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    return m_voxelShader.loadFromFiles(shaderDir + "/voxel.vert", shaderDir + "/voxel.frag");
}

void Renderer::render(
    const Camera& camera,
    const ParticleSystem& particles,
    const AnimationState& anim,
    int width,
    int height,
    float voxelScale
) const {
    glViewport(0, 0, width, height);
    glClearColor(0.031f, 0.035f, 0.051f, 1.0f);  // #08090d
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    const float aspect = static_cast<float>(width) / static_cast<float>(height > 0 ? height : 1);

    m_voxelShader.use();
    m_voxelShader.setMat4("uView", camera.viewMatrix());
    m_voxelShader.setMat4("uProj", camera.projectionMatrix(aspect));
    m_voxelShader.setFloat("uTime", anim.time);
    m_voxelShader.setFloat("uDispersion", anim.dispersion);
    m_voxelShader.setFloat("uVoxelScale", voxelScale);
    m_voxelShader.setVec3("uCameraPos", camera.position());
    m_voxelShader.setVec3("uLightDir", glm::vec3(0.45f, 0.35f, 0.82f));

    particles.drawInstanced();
}

void Renderer::shutdown() {
    m_voxelShader = Shader{};
}
