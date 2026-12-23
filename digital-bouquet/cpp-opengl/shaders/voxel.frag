#version 410 core

in vec3 vWorldPos;
in vec3 vNormal;
in vec3 vColor;
in float vDispersion;

uniform vec3 uCameraPos;
uniform vec3 uLightDir;

out vec4 FragColor;

void main() {
    vec3 N = normalize(vNormal);
    vec3 L = normalize(uLightDir);
    vec3 V = normalize(uCameraPos - vWorldPos);
    vec3 H = normalize(L + V);

    float ambient = 0.34;
    float diff = max(dot(N, L), 0.0);
    float backWrap = 0.14 * max(dot(-N, L), 0.0);
    float spec = pow(max(dot(N, H), 0.0), 32.0) * 0.28;

    // Subtle fresnel rim glow especially visible when dispersed
    float fresnel = pow(1.0 - max(dot(N, V), 0.0), 3.0) * (0.12 + 0.18 * vDispersion);

    vec3 lit = vColor * (ambient + 0.68 * diff + backWrap) + vec3(1.0, 0.88, 0.92) * (spec + fresnel);
    FragColor = vec4(clamp(lit, 0.0, 1.0), 1.0);
}
