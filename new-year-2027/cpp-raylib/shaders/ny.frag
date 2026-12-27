#version 410 core

in vec3 vColor;
in float vAlpha;
in float vSeed;
out vec4 FragColor;

void main() {
    vec2 c = gl_PointCoord - vec2(0.5);
    // Crisp ASCII-like diamond/cross glyph feel
    float manhattan = abs(c.x) + abs(c.y);
    float d = length(c) * 2.0;
    if (d > 1.0) discard;
    float glyph = mix(1.0 - d, 1.0 - manhattan * 1.4, 0.45);
    float soft = clamp(glyph, 0.0, 1.0);
    FragColor = vec4(vColor * (0.90 + 0.35 * soft), vAlpha * soft);
}
