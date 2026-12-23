#version 410 core

in vec3 vWorldPos;
in vec3 vNormal;
in vec3 vColor;
in float vAlpha;

uniform vec3 uCameraPos;
uniform vec3 uLightDir;

out vec4 FragColor;

void main() {
    if (vAlpha < 0.02) discard;
    vec3 N = normalize(vNormal);
    vec3 L = normalize(uLightDir);
    vec3 V = normalize(uCameraPos - vWorldPos);
    vec3 H = normalize(L + V);

    float diff = max(dot(N, L), 0.0);
    float wrap = 0.18 * max(dot(-N, L), 0.0);
    float spec = pow(max(dot(N, H), 0.0), 16.0) * 0.12;
    vec3 lit = vColor * (0.34 + 0.68 * diff + wrap) + vec3(0.7, 0.95, 0.8) * spec;
    FragColor = vec4(clamp(lit, 0.0, 1.0), 1.0);
}
