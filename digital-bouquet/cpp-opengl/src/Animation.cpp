#include "Animation.h"

#include <algorithm>
#include <cmath>

AnimationController::AnimationController(float duration)
    : m_duration(std::max(duration, 1.0f)) {}

void AnimationController::update(float dt) {
    if (m_paused) return;
    m_time += dt * m_speed;
    if (m_time >= m_duration) {
        m_time = std::fmod(m_time, m_duration);
    } else if (m_time < 0.0f) {
        m_time = m_duration + std::fmod(m_time, m_duration);
    }
}

void AnimationController::togglePause() {
    m_paused = !m_paused;
}

void AnimationController::restart() {
    m_time = 0.0f;
}

void AnimationController::adjustSpeed(float delta) {
    m_speed = std::clamp(m_speed + delta, 0.1f, 4.0f);
}

void AnimationController::setTime(float t) {
    m_time = std::clamp(t, 0.0f, m_duration);
}

float AnimationController::smoothstep(float t) {
    const float x = std::clamp(t, 0.0f, 1.0f);
    return x * x * (3.0f - 2.0f * x);
}

AnimationState AnimationController::state() const {
    const float holdStart = 0.20f * m_duration;
    const float dissolveEnd = 0.50f * m_duration;
    const float cloudEnd = 0.70f * m_duration;

    AnimationState s;
    s.time = m_time;

    if (m_time < holdStart) {
        s.phase = AnimationPhase::Bouquet;
        s.dispersion = 0.0f;
    } else if (m_time < dissolveEnd) {
        s.phase = AnimationPhase::Dissolve;
        s.dispersion = smoothstep((m_time - holdStart) / (dissolveEnd - holdStart));
    } else if (m_time < cloudEnd) {
        s.phase = AnimationPhase::Cloud;
        s.dispersion = 1.0f;
    } else {
        s.phase = AnimationPhase::Reconstruct;
        s.dispersion = 1.0f - smoothstep((m_time - cloudEnd) / (m_duration - cloudEnd));
    }
    return s;
}

const char* AnimationController::phaseName(AnimationPhase phase) {
    switch (phase) {
        case AnimationPhase::Bouquet: return "Bouquet";
        case AnimationPhase::Dissolve: return "Dissolve";
        case AnimationPhase::Cloud: return "Cloud";
        case AnimationPhase::Reconstruct: return "Reconstruct";
    }
    return "Unknown";
}
