#version 410 core

in vec3 vWorldPos;
in vec3 vNormal;
in vec3 vColor;

uniform vec3 uCameraPos;

out vec4 FragColor;

void main() {
    vec3 N = normalize(vNormal);
    if (!gl_FrontFacing) N = -N;
    vec3 L = normalize(vec3(0.55, 0.40, 0.85));
    vec3 V = normalize(uCameraPos - vWorldPos);
    vec3 H = normalize(L + V);

    float diff = max(dot(N, L), 0.0);
    float wrap = 0.22 * max(dot(-N, L), 0.0);
    float spec = pow(max(dot(N, H), 0.0), 28.0) * 0.25;
    float velvet = pow(1.0 - max(dot(N, V), 0.0), 2.5) * 0.30;

    vec3 lit = vColor * (0.36 + 0.66 * diff + wrap) + vec3(1.0, 0.65, 0.72) * (spec + velvet);
    FragColor = vec4(clamp(lit, 0.0, 1.0), 1.0);
}
