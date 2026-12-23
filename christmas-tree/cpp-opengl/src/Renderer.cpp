#include "Renderer.h"

#include <glad/glad.h>

bool Renderer::init(const std::string& shaderDir) {
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    if (!m_treeShader.loadFromFiles(shaderDir + "/tree.vert", shaderDir + "/tree.frag")) return false;
    if (!m_foliageShader.loadFromFiles(shaderDir + "/foliage.vert", shaderDir + "/foliage.frag")) return false;
    if (!m_particleShader.loadFromFiles(shaderDir + "/particle.vert", shaderDir + "/particle.frag")) return false;
    return true;
}

void Renderer::render(const Camera& camera, const Scene& scene, const AnimationController& anim, int width, int height) const {
    glViewport(0, 0, width, height);
    glClearColor(0.024f, 0.102f, 0.125f, 1.0f);  // #061a20
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    const float aspect = static_cast<float>(width) / static_cast<float>(height > 0 ? height : 1);
    const glm::mat4 view = camera.viewMatrix();
    const glm::mat4 proj = camera.projectionMatrix(aspect);
    const glm::vec3 camPos = camera.position();
    const glm::vec3 lightDir(0.45f, -0.35f, 0.85f);
    const float progress = anim.progress();
    const float time = anim.time();

    m_treeShader.use();
    m_treeShader.setMat4("uView", view);
    m_treeShader.setMat4("uProj", proj);
    m_treeShader.setVec3("uCameraPos", camPos);
    m_treeShader.setVec3("uLightDir", lightDir);
    m_treeShader.setFloat("uProgress", progress);
    m_treeShader.setFloat("uEmissive", 0.0f);
    scene.ground.draw();
    scene.trunk.draw();
    m_treeShader.setFloat("uEmissive", 0.55f);
    scene.star.draw();

    m_foliageShader.use();
    m_foliageShader.setMat4("uView", view);
    m_foliageShader.setMat4("uProj", proj);
    m_foliageShader.setVec3("uCameraPos", camPos);
    m_foliageShader.setVec3("uLightDir", lightDir);
    m_foliageShader.setFloat("uProgress", progress);
    scene.foliage.draw();

    m_particleShader.use();
    m_particleShader.setMat4("uView", view);
    m_particleShader.setMat4("uProj", proj);
    m_particleShader.setVec3("uCameraPos", camPos);
    m_particleShader.setVec3("uLightDir", lightDir);
    m_particleShader.setFloat("uProgress", progress);
    m_particleShader.setFloat("uTime", time);
    m_particleShader.setFloat("uIsSnow", 0.0f);

    m_particleShader.setFloat("uEmissive", 0.08f);
    scene.ornaments.draw();
    m_particleShader.setFloat("uEmissive", 0.45f);
    scene.garland.draw();
    m_particleShader.setFloat("uEmissive", 0.85f);
    scene.lights.draw();

    m_particleShader.setFloat("uProgress", 1.0f);
    m_particleShader.setFloat("uEmissive", 0.90f);
    scene.skyStars.draw();

    m_particleShader.setFloat("uIsSnow", 1.0f);
    m_particleShader.setFloat("uEmissive", 0.50f);
    scene.snow.draw();
}

void Renderer::shutdown() {
    m_treeShader = Shader{};
    m_foliageShader = Shader{};
    m_particleShader = Shader{};
}
