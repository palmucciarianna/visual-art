#pragma once

#include <glm/glm.hpp>

class Camera {
public:
    Camera(float distance = 8.4f, float yawDeg = -55.0f, float pitchDeg = 15.0f);

    void orbit(float deltaYawDeg, float deltaPitchDeg);
    void zoom(float delta);
    void setOrbit(float yawDeg, float pitchDeg);

    glm::mat4 viewMatrix() const;
    glm::mat4 projectionMatrix(float aspect) const;
    glm::vec3 position() const;

private:
    glm::vec3 m_target{0.0f, 0.0f, 2.7f};
    float m_distance;
    float m_yawDeg;
    float m_pitchDeg;
};
