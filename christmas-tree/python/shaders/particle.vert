#version 410 core

layout (location = 0) in vec3 aSpherePos;
layout (location = 1) in vec3 aSphereNormal;

layout (location = 2) in vec3 aInstPos;
layout (location = 3) in float aInstRadius;
layout (location = 4) in vec3 aInstColor;
layout (location = 5) in float aInstBirth;

uniform mat4 uView;
uniform mat4 uProj;
uniform float uProgress;
uniform float uTime;
uniform float uIsSnow;

out vec3 vWorldPos;
out vec3 vNormal;
out vec3 vColor;
out float vAlpha;

float smooth01(float x) {
    float t = clamp(x, 0.0, 1.0);
    return t * t * (3.0 - 2.0 * t);
}

void main() {
    float vis = uIsSnow > 0.5 ? 1.0 : smooth01((uProgress - aInstBirth) / 0.10);
    vAlpha = vis;

    vec3 center = aInstPos;
    if (uIsSnow > 0.5) {
        center.z = mod(center.z - uTime * 0.45, 7.8) + 0.05;
        center.x += sin(uTime * 0.9 + aInstPos.y * 2.0) * 0.12;
    }

    vec3 worldPos = center + aSpherePos * (aInstRadius * vis);
    vWorldPos = worldPos;
    vNormal = aSphereNormal;
    vColor = aInstColor;
    gl_Position = uProj * uView * vec4(worldPos, 1.0);
}
