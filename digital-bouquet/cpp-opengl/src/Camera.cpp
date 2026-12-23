#include "Camera.h"

#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>

Camera::Camera(float distance, float yawDeg, float pitchDeg)
    : m_distance(distance), m_yawDeg(yawDeg), m_pitchDeg(pitchDeg) {}

void Camera::orbit(float deltaYawDeg, float deltaPitchDeg) {
    m_yawDeg += deltaYawDeg;
    m_pitchDeg = std::clamp(m_pitchDeg + deltaPitchDeg, -80.0f, 80.0f);
}

void Camera::zoom(float delta) {
    m_distance = std::clamp(m_distance - delta * 0.35f, 1.8f, 14.0f);
}

void Camera::setOrbit(float yawDeg, float pitchDeg) {
    m_yawDeg = yawDeg;
    m_pitchDeg = std::clamp(pitchDeg, -80.0f, 80.0f);
}

glm::vec3 Camera::position() const {
    const float yaw = glm::radians(m_yawDeg);
    const float pitch = glm::radians(m_pitchDeg);
    const float cosPitch = std::cos(pitch);
    return m_target + glm::vec3(
        m_distance * cosPitch * std::cos(yaw),
        m_distance * cosPitch * std::sin(yaw),
        m_distance * std::sin(pitch)
    );
}

glm::mat4 Camera::viewMatrix() const {
    return glm::lookAt(position(), m_target, glm::vec3(0.0f, 0.0f, 1.0f));
}

glm::mat4 Camera::projectionMatrix(float aspect) const {
    return glm::perspective(glm::radians(m_fovDeg), std::max(aspect, 0.01f), 0.1f, 50.0f);
}
