#include "Animation.h"
#include <algorithm>
#include <cmath>

AnimationController::AnimationController(float duration)
    : m_duration(std::max(duration, 1.0f)) {}

void AnimationController::update(float dt) {
    if (m_paused) return;
    m_time = std::fmod(m_time + dt * m_speed, m_duration);
    if (m_time < 0.0f) m_time += m_duration;
}

void AnimationController::togglePause() { m_paused = !m_paused; }
void AnimationController::restart() { m_time = 0.0f; }
void AnimationController::adjustSpeed(float d) { m_speed = std::clamp(m_speed + d, 0.1f, 4.0f); }
void AnimationController::setTime(float t) { m_time = std::clamp(t, 0.0f, m_duration); }

float AnimationController::smoothstep(float t) {
    const float x = std::clamp(t, 0.0f, 1.0f);
    return x * x * (3.0f - 2.0f * x);
}

float AnimationController::progress() const {
    return smoothstep(m_time / std::max(m_duration * 0.90f, 0.01f));
}
