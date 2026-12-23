#version 410 core

layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec3 aColor;
layout (location = 3) in float aBirth;

uniform mat4 uView;
uniform mat4 uProj;
uniform float uProgress;

out vec3 vWorldPos;
out vec3 vNormal;
out vec3 vColor;
out float vAlpha;

float smooth01(float x) {
    float t = clamp(x, 0.0, 1.0);
    return t * t * (3.0 - 2.0 * t);
}

void main() {
    float vis = smooth01((uProgress - aBirth) / 0.14);
    vAlpha = vis;
    vec3 pos = aPos;
    if (aBirth > 0.01) {
        pos *= (0.2 + 0.8 * vis);
    }
    vWorldPos = pos;
    vNormal = aNormal;
    vColor = aColor;
    gl_Position = uProj * uView * vec4(pos, 1.0);
}
