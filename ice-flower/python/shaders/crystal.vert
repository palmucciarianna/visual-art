#version 410 core

layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec3 aColor;
layout (location = 3) in vec2 aUV;      // x = radial u [0..1], y = cross v [-1..1]
layout (location = 4) in float aDelay;  // bloom delay

uniform mat4 uView;
uniform mat4 uProj;
uniform float uTime;
uniform float uBloom;
uniform float uReflect;

out vec3 vWorldPos;
out vec3 vNormal;
out vec3 vColor;
out vec2 vUV;
out float vVis;

float smooth01(float x) {
    float t = clamp(x, 0.0, 1.0);
    return t * t * (3.0 - 2.0 * t);
}

void main() {
    float localBloom = smooth01((uBloom - aDelay) / max(1.0 - aDelay, 0.15));
    vVis = localBloom;

    // Unfurl upward from tight bud -> open lotus
    vec3 pos = aPos;
    float openScale = 0.12 + 0.88 * localBloom;
    pos.xy *= openScale;
    pos.z *= (0.35 + 0.65 * localBloom);
    // Slight inward curl when closed, relaxing outward as it blooms
    pos.z += (1.0 - localBloom) * 0.45 * aUV.x;
    pos *= (1.0 + 0.025 * sin(uTime * 2.2));

    vec3 nrm = aNormal;
    if (uReflect > 0.5) {
        pos.z = -pos.z - 0.02;
        pos.x += sin(uTime * 2.8 + pos.y * 6.0) * 0.015 * abs(pos.z);
        nrm.z = -nrm.z;
    }

    vWorldPos = pos;
    vNormal = nrm;
    vColor = aColor;
    vUV = aUV;
    gl_Position = uProj * uView * vec4(pos, 1.0);
}
