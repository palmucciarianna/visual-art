#version 410 core

layout (location = 0) in vec2 aPos;
layout (location = 1) in vec3 aColor;
layout (location = 2) in float aSize;
layout (location = 3) in float aKind;   // 0=static/mtn, 1=star/moon, 2=water, 3=wind(pine), 4=crane
layout (location = 4) in float aPhase;

uniform float uTime;

out vec3 vColor;
out float vAlpha;

void main() {
    vec2 p = aPos;
    float alpha = 0.92;
    float sz = aSize;

    if (aKind > 0.5 && aKind < 1.5) {
        // Twinkling stars & moon
        alpha = 0.55 + 0.45 * sin(uTime * 2.5 + aPhase);
    } else if (aKind > 1.5 && aKind < 2.5) {
        // Rippling lake reflection
        p.x += sin(uTime * 2.4 + p.y * 42.0 + aPhase) * 0.012;
        alpha = 0.45 + 0.30 * sin(uTime * 1.8 + aPhase);
    } else if (aKind > 2.5 && aKind < 3.5) {
        // Wind-swaying red pine
        p.x += sin(uTime * 1.5 + aPhase) * 0.012;
    } else if (aKind > 3.5) {
        // Flying cranes
        p.x = mod(p.x + uTime * 0.035 + 1.1, 2.2) - 1.1;
        p.y += sin(uTime * 4.5 + aPhase) * 0.008;
    }

    vColor = aColor;
    vAlpha = alpha;
    gl_PointSize = sz;
    gl_Position = vec4(p, 0.0, 1.0);
}
