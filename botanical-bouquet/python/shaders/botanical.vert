#version 410 core

layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aColor;
layout (location = 2) in float aSize;
layout (location = 3) in float aBirth;
layout (location = 4) in float aKind;   // 0 = soil, 1 = stem/leaf, 2 = rose
layout (location = 5) in float aPhase;

uniform mat4 uView;
uniform mat4 uProj;
uniform float uTime;
uniform float uProgress;

out vec3 vColor;
out float vAlpha;

float smooth01(float x) {
    float t = clamp(x, 0.0, 1.0);
    return t * t * (3.0 - 2.0 * t);
}

void main() {
    float vis = aKind < 0.5 ? 1.0 : smooth01((uProgress - aBirth) / 0.14);
    vAlpha = vis;

    vec3 pos = aPos;
    if (aKind > 0.5) {
        float sway = sin(uTime * 1.4 + aPhase) * 0.055 * clamp(pos.z / 2.6, 0.0, 1.0);
        pos.x += sway;
        pos.y += cos(uTime * 1.1 + aPhase) * 0.03 * clamp(pos.z / 2.6, 0.0, 1.0);
        if (aKind > 1.5) {
            // Rose bloom expansion from bud -> full rose
            float open = smooth01((uProgress - 0.48) / 0.45);
            pos.xy *= (0.28 + 0.72 * open);
        }
    }

    vColor = aColor;
    gl_PointSize = aSize * (0.35 + 0.65 * vis);
    gl_Position = uProj * uView * vec4(pos, 1.0);
}
