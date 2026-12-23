#version 410 core

in float vAlpha;
in vec3 vColor;

out vec4 FragColor;

void main() {
    if (vAlpha < 0.01) discard;
    FragColor = vec4(vColor * 1.15, vAlpha * 0.65);
}
