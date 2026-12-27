#version 410 core

in vec3 vColor;
in float vAlpha;
in float vKind;
in float vSeed;
out vec4 FragColor;

// 5x7 bitmap glyphs packed as 5-bit rows (top->bottom)
int glyphRow(int id, int r) {
    // 0: '.'
    if (id == 0) { const int g[7] = int[7](0,0,0,0,0,12,12); return g[r]; }
    // 1: ':'
    if (id == 1) { const int g[7] = int[7](0,12,12,0,12,12,0); return g[r]; }
    // 2: '+'
    if (id == 2) { const int g[7] = int[7](0,4,4,31,4,4,0); return g[r]; }
    // 3: '*'
    if (id == 3) { const int g[7] = int[7](0,21,14,31,14,21,0); return g[r]; }
    // 4: '#'
    if (id == 4) { const int g[7] = int[7](10,31,10,10,31,10,0); return g[r]; }
    // 5: '@'
    if (id == 5) { const int g[7] = int[7](14,17,29,21,29,16,14); return g[r]; }
    // 6: '~'
    if (id == 6) { const int g[7] = int[7](0,0,10,21,0,0,0); return g[r]; }
    // 7: '2'
    if (id == 7) { const int g[7] = int[7](14,17,1,6,8,16,31); return g[r]; }
    // 8: '0'
    if (id == 8) { const int g[7] = int[7](14,17,19,21,25,17,14); return g[r]; }
    // 9: '7'
    const int g[7] = int[7](31,1,2,4,8,8,8);
    return g[r];
}

void main() {
    int col = int(floor(gl_PointCoord.x * 5.0));
    int row = int(floor(gl_PointCoord.y * 7.0));
    if (col < 0 || col > 4 || row < 0 || row > 6) discard;

    int gid = 3;
    float h = fract(sin(vSeed * 12.9898) * 43758.5453);
    if (vKind > 4.5) {
        gid = 7 + int(mod(floor(h * 3.0), 3.0)); // '2','0','7'
    } else if (vKind > 1.5 && vKind < 2.5) {
        gid = (h < 0.6) ? 6 : 1; // '~', ':'
    } else if (vKind > 0.5 && vKind < 1.5) {
        gid = (h < 0.5) ? 3 : 2; // '*', '+'
    } else {
        gid = (h < 0.35) ? 4 : ((h < 0.7) ? 5 : 2); // '#', '@', '+'
    }

    int bits = glyphRow(gid, row);
    int mask = 1 << (4 - col);
    if ((bits & mask) == 0) discard;

    FragColor = vec4(vColor * 1.15, vAlpha);
}
