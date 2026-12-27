#version 410 core

in vec3 vWorldPos;
in vec3 vNormal;
in vec3 vColor;

uniform vec3 uCameraPos;

out vec4 FragColor;

void main() {
    vec3 N = normalize(vNormal);
    if (!gl_FrontFacing) N = -N;
    vec3 L1 = normalize(vec3(0.55, 0.45, 0.88));
    vec3 L2 = normalize(vec3(-0.65, -0.35, 0.35));
    vec3 V = normalize(uCameraPos - vWorldPos);
    vec3 H = normalize(L1 + V);

    float diff1 = max(dot(N, L1), 0.0);
    float diff2 = 0.40 * max(dot(N, L2), 0.0);
    // Subsurface scattering wrap
    float sss = pow(max(0.0, dot(-N, L1) * 0.5 + 0.5), 2.0) * 0.32;
    float spec = pow(max(dot(N, H), 0.0), 48.0) * 0.42;
    float velvet = pow(1.0 - max(dot(N, V), 0.0), 2.2) * 0.55;

    vec3 lit = vColor * (0.28 + 0.72 * diff1 + diff2 + sss)
             + vec3(1.0, 0.62, 0.72) * (spec + velvet);
    FragColor = vec4(clamp(lit, 0.0, 1.0), 1.0);
}
