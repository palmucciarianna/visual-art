#version 410 core

layout (location = 0) in vec3 aPos;
layout (location = 1) in float aPhase;

uniform mat4 uView;
uniform mat4 uProj;
uniform float uTime;

out float vAlpha;

void main() {
    vec3 p = aPos;
    p.x += sin(uTime * 0.9 + aPhase) * 0.14;
    p.y += cos(uTime * 0.8 + aPhase * 1.3) * 0.14;
    p.z += sin(uTime * 0.6 + aPhase * 0.7) * 0.12;
    vAlpha = 0.35 + 0.55 * (0.5 + 0.5 * sin(uTime * 2.5 + aPhase));
    gl_PointSize = 5.5 + 4.0 * sin(uTime * 2.0 + aPhase);
    gl_Position = uProj * uView * vec4(p, 1.0);
}
