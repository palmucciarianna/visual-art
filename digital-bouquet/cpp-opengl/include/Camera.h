#pragma once

#include <glm/glm.hpp>

class Camera {
public:
    Camera(float distance = 4.8f, float yawDeg = -55.0f, float pitchDeg = 17.0f);

    void orbit(float deltaYawDeg, float deltaPitchDeg);
    void zoom(float delta);
    void setOrbit(float yawDeg, float pitchDeg);

    glm::mat4 viewMatrix() const;
    glm::mat4 projectionMatrix(float aspect) const;
    glm::vec3 position() const;

private:
    glm::vec3 m_target{0.0f, 0.0f, 0.05f};
    float m_distance;
    float m_yawDeg;
    float m_pitchDeg;
    float m_fovDeg = 42.0f;
};
