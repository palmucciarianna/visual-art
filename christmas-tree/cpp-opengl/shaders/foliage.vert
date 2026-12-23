#version 410 core

layout (location = 0) in vec3 aLocalPos;
layout (location = 1) in vec3 aLocalNormal;

// Per-instance attributes
layout (location = 2) in vec3 aInstPos;
layout (location = 3) in vec3 aInstDir;
layout (location = 4) in vec3 aInstScale;
layout (location = 5) in vec3 aInstColor;
layout (location = 6) in float aInstBirth;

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
    float vis = smooth01((uProgress - aInstBirth) / 0.12);
    vAlpha = vis;

    vec3 up = normalize(aInstDir);
    vec3 ref = abs(up.z) < 0.9 ? vec3(0.0, 0.0, 1.0) : vec3(1.0, 0.0, 0.0);
    vec3 right = normalize(cross(ref, up));
    vec3 forward = cross(up, right);
    mat3 rot = mat3(right, up, forward);

    vec3 scaled = aLocalPos * aInstScale * vis;
    vec3 worldPos = aInstPos + rot * scaled;

    vWorldPos = worldPos;
    vNormal = normalize(rot * aLocalNormal);
    vColor = aInstColor;
    gl_Position = uProj * uView * vec4(worldPos, 1.0);
}
