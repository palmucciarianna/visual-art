#version 410 core

layout (location = 0) in vec3 aRingPos;
layout (location = 1) in vec3 aButterflyPos;
layout (location = 2) in vec3 aColor;
layout (location = 3) in float aSize;
layout (location = 4) in float aPhase;

uniform mat4 uView;
uniform mat4 uProj;
uniform float uBlend;
uniform float uTime;

out vec3 vColor;
out float vAlpha;

void main() {
    // Wing flap on butterfly state (proportional to |x|)
    vec3 bPos = aButterflyPos;
    float flap = sin(uTime * 4.5) * 0.42 * abs(bPos.x);
    bPos.z += flap;

    // Swirling mid-flight vortex arc
    float arc = sin(3.14159265 * uBlend);
    float swirlAngle = arc * 2.2 + uTime * 0.35;
    float cs = cos(swirlAngle), sn = sin(swirlAngle);
    vec3 pos = mix(aRingPos, bPos, uBlend);
    pos.xy = mat2(cs, -sn, sn, cs) * pos.xy;
    pos.z += sin(uTime * 1.8 + aPhase) * 0.04 * (0.4 + arc);

    vColor = mix(aColor, vec3(0.45, 0.95, 1.0), 0.25 * arc);
    vAlpha = 0.68 + 0.32 * sin(uTime * 2.6 + aPhase);
    gl_PointSize = aSize * (0.75 + 0.45 * sin(uTime * 2.4 + aPhase));
    gl_Position = uProj * uView * vec4(pos, 1.0);
}
