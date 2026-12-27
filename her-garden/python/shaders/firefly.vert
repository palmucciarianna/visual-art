#version 410 core

layout (location = 0) in vec3 aPos;
layout (location = 1) in float aSize;
layout (location = 2) in float aPhase;

uniform mat4 uView;
uniform mat4 uProj;
uniform float uTime;
uniform float uNight;

out float vAlpha;

void main() {
    vec3 p = aPos + vec3(
        sin(uTime * 0.8 + aPhase) * 0.35,
        cos(uTime * 1.0 + aPhase * 1.3) * 0.35,
        sin(uTime * 1.3 + aPhase * 0.7) * 0.18
    );
    float pulse = 0.55 + 0.45 * sin(uTime * 3.0 + aPhase);
    vAlpha = uNight * pulse;
    gl_PointSize = aSize * (0.7 + 0.5 * pulse);
    gl_Position = uProj * uView * vec4(p, 1.0);
}
