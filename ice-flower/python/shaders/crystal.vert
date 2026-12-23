#version 410 core

layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec3 aColor;
layout (location = 3) in float aRadial;

uniform mat4 uView;
uniform mat4 uProj;
uniform float uGrow;
uniform float uPulse;
uniform float uIsCore;

out vec3 vWorldPos;
out vec3 vNormal;
out vec3 vColor;
out float vVis;

void main() {
    float vis = uIsCore > 0.5 ? 1.0 : clamp((uGrow - aRadial * 0.85) / 0.15, 0.0, 1.0);
    vVis = vis;
    vec3 pos = aPos * (uIsCore > 0.5 ? (0.9 + 0.15 * uPulse) : (uPulse * (0.15 + 0.85 * vis)));
    vWorldPos = pos;
    vNormal = aNormal;
    vColor = aColor;
    gl_Position = uProj * uView * vec4(pos, 1.0);
}
