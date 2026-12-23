#version 410 core

in vec3 vWorldPos;
in vec3 vNormal;
in vec3 vColor;
in float vVis;

uniform vec3 uCameraPos;
uniform float uIsCore;

out vec4 FragColor;

void main() {
    if (vVis < 0.02) discard;
    vec3 N = normalize(vNormal);
    vec3 L = normalize(vec3(0.4, 0.5, 0.9));
    vec3 V = normalize(uCameraPos - vWorldPos);
    vec3 H = normalize(L + V);

    float diff = max(dot(N, L), 0.0);
    float spec = pow(max(dot(N, H), 0.0), 48.0) * 0.65;
    float fresnel = pow(1.0 - max(dot(N, V), 0.0), 2.8) * 0.45;
    vec3 base = vColor * (0.38 + 0.62 * diff) + vec3(0.75, 0.95, 1.0) * (spec + fresnel);
    if (uIsCore > 0.5) base = vColor * 1.15 + vec3(1.0, 0.95, 0.82) * 0.25;
    FragColor = vec4(clamp(base, 0.0, 1.0), vVis * 0.92);
}
