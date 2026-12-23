#version 410 core

in vec3 vWorldPos;
in vec3 vNormal;
in vec3 vColor;
in float vAlpha;

uniform vec3 uCameraPos;
uniform vec3 uLightDir;
uniform float uEmissive;

out vec4 FragColor;

void main() {
    if (vAlpha < 0.02) discard;
    vec3 N = normalize(vNormal);
    vec3 L = normalize(uLightDir);
    vec3 V = normalize(uCameraPos - vWorldPos);
    vec3 H = normalize(L + V);

    float diff = max(dot(N, L), 0.0);
    float spec = pow(max(dot(N, H), 0.0), 48.0) * 0.55;
    vec3 lit = vColor * (0.38 + 0.62 * diff + uEmissive) + vec3(1.0, 0.96, 0.88) * spec;
    FragColor = vec4(clamp(lit, 0.0, 1.0), vAlpha);
}
