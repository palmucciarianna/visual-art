#version 410 core

in vec3 vWorldPos;
in vec3 vNormal;
in vec3 vColor;
in vec2 vUV;
in float vVis;

uniform vec3 uCameraPos;
uniform float uReflect;
uniform float uTime;

out vec4 FragColor;

void main() {
    if (vVis < 0.02) discard;
    vec3 N = normalize(vNormal);
    if (!gl_FrontFacing) N = -N;
    vec3 L = normalize(vec3(0.35, 0.45, 0.85));
    vec3 V = normalize(uCameraPos - vWorldPos);
    vec3 H = normalize(L + V);

    float diff = max(dot(N, L), 0.0);
    float spec = pow(max(dot(N, H), 0.0), 42.0) * 0.55;
    float fresnel = pow(1.0 - max(dot(N, V), 0.0), 2.2) * 0.68;

    // Crystalline internal veins + warm golden throat glow
    float vein = 0.5 + 0.5 * sin(vUV.y * 18.0 + vUV.x * 6.0);
    float throat = exp(-vUV.x * 4.2);
    vec3 warmCore = vec3(1.0, 0.82, 0.56) * throat * (0.85 + 0.15 * sin(uTime * 2.5));

    vec3 col = vColor * (0.42 + 0.55 * diff + 0.15 * vein)
             + vec3(0.68, 0.94, 1.0) * (spec + fresnel)
             + warmCore;

    float alpha = (0.48 + 0.42 * fresnel + 0.25 * throat) * vVis;
    if (uReflect > 0.5) {
        alpha *= 0.36 * exp(-abs(vWorldPos.z) * 0.7);
    }
    FragColor = vec4(clamp(col, 0.0, 1.2), clamp(alpha, 0.0, 0.95));
}
