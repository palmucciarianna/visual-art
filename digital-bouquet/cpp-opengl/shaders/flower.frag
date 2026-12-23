#version 410 core

in vec3 vWorldPos;
in vec3 vNormal;
in vec3 vColor;

uniform vec3 uCameraPos;
uniform vec3 uLightDir;

out vec4 FragColor;

void main() {
    vec3 N = normalize(vNormal);
    vec3 L = normalize(uLightDir);
    vec3 V = normalize(uCameraPos - vWorldPos);
    vec3 H = normalize(L + V);

    float ambient = 0.35;
    float diff = max(dot(N, L), 0.0);
    float spec = pow(max(dot(N, H), 0.0), 24.0) * 0.22;

    vec3 lit = vColor * (ambient + 0.65 * diff) + vec3(1.0, 0.9, 0.94) * spec;
    FragColor = vec4(clamp(lit, 0.0, 1.0), 1.0);
}
