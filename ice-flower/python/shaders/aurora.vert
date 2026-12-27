#version 410 core

layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aColor;
layout (location = 2) in vec2 aUV;

uniform mat4 uView;
uniform mat4 uProj;
uniform float uTime;

out vec3 vColor;
out vec2 vUV;

void main() {
    vec3 pos = aPos;
    pos.y += sin(uTime * 0.7 + aUV.x * 5.0) * 0.35;
    pos.z += cos(uTime * 0.5 + aUV.x * 3.5) * 0.22;
    vColor = aColor;
    vUV = aUV;
    gl_Position = uProj * uView * vec4(pos, 1.0);
}
