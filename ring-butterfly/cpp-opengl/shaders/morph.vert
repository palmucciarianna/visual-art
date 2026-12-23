#version 410 core

layout (location = 0) in vec2 aRingPos;
layout (location = 1) in vec2 aButterflyPos;
layout (location = 2) in vec3 aColor;
layout (location = 3) in float aSize;
layout (location = 4) in float aPhase;

uniform float uBlend;
uniform float uTime;

out vec3 vColor;
out float vAlpha;

void main() {
    vec2 jitter = vec2(sin(uTime * 1.6 + aPhase), cos(uTime * 1.3 + aPhase * 1.7)) * 0.014;
    vec2 pos = mix(aRingPos, aButterflyPos, uBlend) + jitter;
    vColor = aColor;
    vAlpha = 0.72 + 0.28 * sin(uTime * 2.2 + aPhase);
    gl_PointSize = aSize * (0.75 + 0.45 * sin(uTime * 2.4 + aPhase));
    gl_Position = vec4(pos * 0.58, 0.0, 1.0);
}
