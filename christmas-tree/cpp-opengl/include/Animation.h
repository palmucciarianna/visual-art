#pragma once

class AnimationController {
public:
    explicit AnimationController(float duration = 10.0f);

    void update(float dt);
    void togglePause();
    void restart();
    void adjustSpeed(float delta);
    void setTime(float t);

    float time() const { return m_time; }
    float progress() const;
    float duration() const { return m_duration; }

private:
    float m_duration;
    float m_time = 0.0f;
    float m_speed = 1.0f;
    bool m_paused = false;

    static float smoothstep(float t);
};
