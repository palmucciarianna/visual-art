#version 410 core

layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec3 aColor;
layout (location = 3) in float aBloomDelay;

uniform mat4 uView;
uniform mat4 uProj;
uniform float uBloom;
uniform float uTime;

out vec3 vWorldPos;
out vec3 vNormal;
out vec3 vColor;

float smooth01(float x) {
    float t = clamp(x, 0.0, 1.0);
    return t * t * (3.0 - 2.0 * t);
}

void main() {
    vec3 pos = aPos;
    if (aBloomDelay >= 0.0) {
        float open = smooth01((uBloom - aBloomDelay) / max(1.0 - aBloomDelay, 0.2));
        float radialScale = 0.28 + 0.72 * open;
        pos.xy *= radialScale;
        pos.z += (1.0 - open) * 0.14;
    }
    pos.x += sin(uTime * 1.1 + pos.z * 1.8) * 0.015 * clamp((pos.z + 1.1) / 2.0, 0.0, 1.0);
    vWorldPos = pos;
    vNormal = aNormal;
    vColor = aColor;
    gl_Position = uProj * uView * vec4(pos, 1.0);
}
