#version 410 core

layout (location = 0) in vec2 aPos;
layout (location = 1) in float aSize;
layout (location = 2) in float aPhase;

uniform float uTime;
uniform float uNight;

out float vAlpha;

void main() {
    vec2 p = aPos + vec2(sin(uTime * 0.8 + aPhase) * 0.04, cos(uTime * 1.1 + aPhase * 1.3) * 0.03);
    float pulse = 0.55 + 0.45 * sin(uTime * 3.0 + aPhase);
    vAlpha = uNight * pulse;
    gl_PointSize = aSize * (0.7 + 0.5 * pulse);
    gl_Position = vec4(p.x * 2.0 - 1.0, p.y * 2.0 - 1.0, 0.0, 1.0);
}
