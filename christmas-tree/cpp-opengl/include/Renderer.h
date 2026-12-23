#pragma once

#include "Animation.h"
#include "Camera.h"
#include "Scene.h"
#include "Shader.h"
#include <string>

class Renderer {
public:
    bool init(const std::string& shaderDir);
    void render(const Camera& camera, const Scene& scene, const AnimationController& anim, int width, int height) const;
    void shutdown();

private:
    Shader m_treeShader;
    Shader m_foliageShader;
    Shader m_particleShader;
};
