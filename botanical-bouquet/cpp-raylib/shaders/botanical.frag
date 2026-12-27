#version 410 core

in vec3 vColor;
in float vAlpha;
out vec4 FragColor;

void main() {
    if (vAlpha < 0.02) discard;
    vec2 c = gl_PointCoord - vec2(0.5);
    float d = length(c) * 2.0;
    if (d > 1.0) discard;
    float soft = pow(1.0 - d, 1.2);
    FragColor = vec4(vColor * (0.85 + 0.35 * soft), vAlpha * soft);
}
