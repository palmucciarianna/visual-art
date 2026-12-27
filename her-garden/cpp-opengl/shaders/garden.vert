#version 410 core

layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aColor;
layout (location = 2) in float aSway;

uniform mat4 uView;
uniform mat4 uProj;
uniform float uTime;

out vec3 vColor;

void main() {
    vec3 p = aPos;
    float w = sin(uTime * 1.5 + p.x * 1.4 + p.y * 0.9) * 0.08 * aSway;
    p.x += w;
    p.y += cos(uTime * 1.2 + p.y * 1.3) * 0.05 * aSway;
    vColor = aColor;
    gl_Position = uProj * uView * vec4(p, 1.0);
}
