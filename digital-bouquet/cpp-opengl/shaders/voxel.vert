#version 410 core

layout (location = 0) in vec3 aCubePos;
layout (location = 1) in vec3 aCubeNormal;

// Per-instance attributes (divisor = 1)
layout (location = 2) in vec3 aOrigin;
layout (location = 3) in vec3 aTarget;
layout (location = 4) in vec3 aColor;
layout (location = 5) in vec3 aParticleNormal;
layout (location = 6) in vec4 aParams; // x = size, y = stagger, z = seedPhase, w = swirlStrength

uniform mat4 uView;
uniform mat4 uProj;
uniform float uTime;
uniform float uDispersion;
uniform float uVoxelScale;

out vec3 vWorldPos;
out vec3 vNormal;
out vec3 vColor;
out float vDispersion;

float smooth01(float x) {
    float t = clamp(x, 0.0, 1.0);
    return t * t * (3.0 - 2.0 * t);
}

float easeInOutCubic(float x) {
    float t = clamp(x, 0.0, 1.0);
    return t < 0.5 ? 4.0 * t * t * t : 1.0 - pow(-2.0 * t + 2.0, 3.0) * 0.5;
}

vec3 proceduralTurbulence(vec3 p, float t, float phase) {
    float dx = sin(p.y * 2.1 + t * 1.9 + phase) * cos(p.z * 1.7 - t * 1.1);
    float dy = cos(p.z * 2.3 + t * 1.6 + phase * 1.3) * sin(p.x * 1.9 + t * 0.9);
    float dz = sin(p.x * 1.8 - t * 1.4 + phase * 0.7) * cos(p.y * 2.2 + t * 1.3);
    return vec3(dx, dy, dz);
}

void main() {
    float size = aParams.x;
    float stagger = aParams.y;
    float seedPhase = aParams.z;
    float swirlStrength = aParams.w;

    float denom = max(1.0 - 0.35, 0.001);
    float localT = clamp((uDispersion - stagger * (1.0 - uDispersion)) / denom, 0.0, 1.0);
    float eased = easeInOutCubic(smooth01(localT));

    vec2 radial = vec2(-aOrigin.y, aOrigin.x);
    float rLen = length(radial);
    vec3 swirlDir = rLen > 1e-5 ? vec3(radial / rLen, 0.0) : vec3(0.0);

    float arc = sin(3.14159265 * localT);
    vec3 turb = proceduralTurbulence(aOrigin, uTime, seedPhase);

    vec3 center = mix(aOrigin, aTarget, eased)
                + (swirlDir * swirlStrength + turb * 0.30) * arc;

    if (uDispersion >= 0.99) {
        center += turb * 0.05;
    }

    float voxelHalfExtent = 0.0155 * uVoxelScale * size * (1.0 - 0.15 * eased);
    vec3 worldPos = center + aCubePos * voxelHalfExtent;

    vWorldPos = worldPos;
    vNormal = normalize(mix(aCubeNormal, aParticleNormal, 0.45 * (1.0 - eased)));
    vColor = aColor;
    vDispersion = eased;

    gl_Position = uProj * uView * vec4(worldPos, 1.0);
}
