#pragma once

#include "Animation.h"
#include "Camera.h"
#include "ParticleSystem.h"
#include "Shader.h"
#include <string>

class Renderer {
public:
    bool init(const std::string& shaderDir);
    void render(
        const Camera& camera,
        const ParticleSystem& particles,
        const AnimationState& anim,
        int width,
        int height,
        float voxelScale
    ) const;
    void shutdown();

private:
    Shader m_voxelShader;
};
