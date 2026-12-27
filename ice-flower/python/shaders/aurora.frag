#version 410 core

in vec3 vColor;
in vec2 vUV;

uniform float uTime;
out vec4 FragColor;

void main() {
    float curtain = sin(vUV.x * 14.0 + uTime * 0.8) * 0.5 + 0.5;
    float verticalFade = sin(vUV.y * 3.14159265);
    float edgeFade = sin(vUV.x * 3.14159265);
    float alpha = (0.14 + 0.26 * curtain) * verticalFade * edgeFade;
    FragColor = vec4(vColor * (0.8 + 0.5 * curtain), alpha);
}
