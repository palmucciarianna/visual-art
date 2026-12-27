#version 410 core

in vec3 vWorldPos;
in vec3 vNormal;
in vec3 vColor;

uniform vec3 uCameraPos;

out vec4 FragColor;

void main() {
    vec3 N = normalize(vNormal);
    if (!gl_FrontFacing) N = -N;
    vec3 L1 = normalize(vec3(0.55, 0.40, 0.85));
    vec3 L2 = normalize(vec3(-0.60, -0.35, 0.40));
    vec3 V = normalize(uCameraPos - vWorldPos);
    vec3 H = normalize(L1 + V);

    float diff1 = max(dot(N, L1), 0.0);
    float diff2 = 0.35 * max(dot(N, L2), 0.0);
    float wrap = 0.20 * max(dot(-N, L1), 0.0);
    float spec = pow(max(dot(N, H), 0.0), 36.0) * 0.30;
    float velvet = pow(1.0 - max(dot(N, V), 0.0), 2.4) * 0.42;

    vec3 lit = vColor * (0.32 + 0.68 * diff1 + diff2 + wrap) + vec3(1.0, 0.58, 0.68) * (spec + velvet);
    FragColor = vec4(clamp(lit, 0.0, 1.0), 1.0);
}
