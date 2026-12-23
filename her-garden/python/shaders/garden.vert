#version 410 core

layout (location = 0) in vec2 aPos;
layout (location = 1) in vec3 aColor;
layout (location = 2) in float aSway;

uniform float uTime;

out vec3 vColor;

void main() {
    float dx = sin(uTime * 1.4 + aPos.x * 20.0) * 0.012 * aSway;
    vColor = aColor;
    gl_Position = vec4((aPos.x + dx) * 2.0 - 1.0, aPos.y * 2.0 - 1.0, 0.0, 1.0);
}
