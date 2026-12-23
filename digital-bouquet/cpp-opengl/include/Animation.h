#pragma once

#include <string>

enum class AnimationPhase {
    Bouquet,
    Dissolve,
    Cloud,
    Reconstruct
};

struct AnimationState {
    float time = 0.0f;
    float dispersion = 0.0f;
    AnimationPhase phase = AnimationPhase::Bouquet;
};

class AnimationController {
public:
    explicit AnimationController(float duration = 10.0f);

    void update(float dt);
    void togglePause();
    void restart();
    void adjustSpeed(float delta);
    void setTime(float t);

    AnimationState state() const;
    bool isPaused() const { return m_paused; }
    float speed() const { return m_speed; }
    float duration() const { return m_duration; }

    static const char* phaseName(AnimationPhase phase);

private:
    float m_duration;
    float m_time = 0.0f;
    float m_speed = 1.0f;
    bool m_paused = false;

    static float smoothstep(float t);
};
