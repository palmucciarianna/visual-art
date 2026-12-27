#version 410 core

layout (location = 0) in vec2 aPos;
layout (location = 1) in vec3 aColor;
layout (location = 2) in float aSize;
layout (location = 3) in float aKind;   // 0=static/mtn, 1=star/moon, 2=water, 3=wind(pine), 4=crane, 5=title2027
layout (location = 4) in float aPhase;

uniform float uTime;

out vec3 vColor;
out float vAlpha;
out float vKind;
out float vSeed;

float smooth01(float x) {
    float t = clamp(x, 0.0, 1.0);
    return t * t * (3.0 - 2.0 * t);
}

void main() {
    vec2 p = aPos;
    float alpha = 0.92;
    float sz = max(aSize * 2.1, 6.5);

    if (aKind > 0.5 && aKind < 1.5) {
        alpha = 0.55 + 0.45 * sin(uTime * 2.5 + aPhase);
    } else if (aKind > 1.5 && aKind < 2.5) {
        p.x += sin(uTime * 2.4 + p.y * 42.0 + aPhase) * 0.012;
        alpha = 0.45 + 0.30 * sin(uTime * 1.8 + aPhase);
    } else if (aKind > 2.5 && aKind < 3.5) {
        p.x += sin(uTime * 1.5 + aPhase) * 0.012;
    } else if (aKind > 3.5 && aKind < 4.5) {
        p.x = mod(p.x + uTime * 0.035 + 1.1, 2.2) - 1.1;
        p.y += sin(uTime * 4.5 + aPhase) * 0.008;
    } else if (aKind > 4.5) {
        float appear = smooth01((uTime - 0.6) / 2.2);
        alpha = appear * (0.88 + 0.12 * sin(uTime * 3.0 + aPhase));
        sz = 10.0 * (0.5 + 0.5 * appear);
    }

    vColor = aColor;
    vAlpha = alpha;
    vKind = aKind;
    vSeed = aPhase;
    gl_PointSize = sz;
    gl_Position = vec4(p, 0.0, 1.0);
}
