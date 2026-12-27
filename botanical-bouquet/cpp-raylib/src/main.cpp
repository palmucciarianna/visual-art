#include "raylib.h"
#include <algorithm>
#include <cmath>
#include <vector>

namespace {

class Leaf {
public:
    float tPos;
    int side;
    float length;
    float angleOffset;

    void draw(Vector2 attach, float stemProgress) const {
        if (stemProgress < tPos) return;
        const float g = std::min(1.0f, (stemProgress - tPos) / 0.22f);
        const float L = length * g;
        if (L < 2.0f) return;

        const float angle = (-PI / 2.0f) + side * (0.75f + angleOffset);
        const Vector2 tip = {attach.x + std::cos(angle) * L, attach.y + std::sin(angle) * L};
        const Vector2 norm = {-std::sin(angle), std::cos(angle)};
        const Vector2 mid = {(attach.x + tip.x) * 0.5f, (attach.y + tip.y) * 0.5f};
        const float w = L * 0.28f;
        const Vector2 p1 = {mid.x + norm.x * w, mid.y + norm.y * w};
        const Vector2 p2 = {mid.x - norm.x * w, mid.y - norm.y * w};
        DrawTriangle(attach, p1, tip, {42, 138, 76, 255});
        DrawTriangle(attach, tip, p2, {36, 122, 66, 255});
        DrawLineEx(attach, tip, 1.2f, {95, 195, 118, 255});
    }
};

class FlowerBud {
public:
    Color color;
    void draw(Vector2 pos, float progress) const {
        if (progress <= 0.0f) return;
        DrawCircleV(pos, std::max(2.0f, 7.0f * progress), color);
    }
};

class Rose {
public:
    Color color;
    float maxRadius;
    float opening = 0.0f;

    void draw(Vector2 center) const {
        if (opening <= 0.02f) return;
        const int layers = 4;
        for (int layer = 0; layer < layers; ++layer) {
            const float q = static_cast<float>(layer + 1) / static_cast<float>(layers);
            const int petals = 5 + layer * 2;
            const float ringR = maxRadius * q * opening * 0.68f;
            const float petalR = std::max(2.0f, maxRadius * (0.28f + 0.14f * q) * opening);
            const float shade = 0.55f + 0.45f * q;
            const Color col = {
                static_cast<unsigned char>(std::min(255.0f, color.r * shade)),
                static_cast<unsigned char>(std::min(255.0f, color.g * shade)),
                static_cast<unsigned char>(std::min(255.0f, color.b * shade)),
                255
            };
            const Color rim = {
                static_cast<unsigned char>(std::min(255.0f, col.r * 1.15f)),
                static_cast<unsigned char>(std::min(255.0f, col.g * 1.15f)),
                static_cast<unsigned char>(std::min(255.0f, col.b * 1.15f)),
                255
            };
            for (int k = 0; k < petals; ++k) {
                const float a = layer * 0.6f + (2.0f * PI * k / petals);
                const Vector2 p = {center.x + std::cos(a) * ringR, center.y + std::sin(a) * ringR * 0.85f};
                DrawCircleV(p, petalR, col);
                DrawCircleLines(static_cast<int>(p.x), static_cast<int>(p.y), petalR, rim);
            }
        }
        DrawCircleV(center, std::max(2.0f, 5.0f * opening), {238, 196, 98, 255});
    }
};

class Stem {
public:
    float baseX;
    float height;
    float curve;
    float delay;
    float progress = 0.0f;
    std::vector<Leaf> leaves;
    FlowerBud bud;
    Rose rose;

    Vector2 pointAt(float t, int screenH) const {
        return {baseX + curve * std::sin(t * PI * 0.5f), static_cast<float>(screenH) - height * t};
    }

    void update(float dt, float elapsed) {
        if (elapsed < delay) return;
        progress = std::min(1.0f, progress + 0.24f * dt);
        if (progress > 0.82f) {
            rose.opening = std::min(1.0f, rose.opening + 0.45f * dt);
        }
    }

    void draw(int screenH) const {
        if (progress <= 0.01f) return;
        Vector2 prev = pointAt(0.0f, screenH);
        for (int i = 1; i <= 32; ++i) {
            const Vector2 cur = pointAt(progress * (i / 32.0f), screenH);
            DrawLineEx(prev, cur, 3.0f, {42, 155, 88, 255});
            prev = cur;
        }
        for (const auto& leaf : leaves) {
            leaf.draw(pointAt(leaf.tPos, screenH), progress);
        }
        if (progress > 0.65f && rose.opening < 0.35f) {
            bud.draw(prev, std::min(1.0f, (progress - 0.65f) / 0.25f));
        }
        rose.draw(prev);
    }
};

class Bouquet {
public:
    static constexpr int WIDTH = 1000;
    static constexpr int HEIGHT = 750;
    std::vector<Stem> stems;

    void init(int count = 14) {
        stems.clear();
        const Color pal[4] = {{240, 100, 150, 255}, {220, 35, 75, 255}, {248, 224, 232, 255}, {255, 130, 172, 255}};
        for (int i = 0; i < count; ++i) {
            const float spread = (static_cast<float>(i) / std::max(count - 1, 1)) - 0.5f;
            const float bx = WIDTH * 0.5f + spread * 140.0f + GetRandomValue(-25, 25);
            const float h = static_cast<float>(GetRandomValue(280, 520));
            const float curve = spread * 260.0f + GetRandomValue(-65, 65);
            const Color col = pal[i % 4];
            Stem s;
            s.baseX = bx;
            s.height = h;
            s.curve = curve;
            s.delay = i * 0.14f;
            s.leaves = {
                {GetRandomValue(30, 55) / 100.0f, -1, static_cast<float>(GetRandomValue(28, 46)), GetRandomValue(-15, 15) / 100.0f},
                {GetRandomValue(50, 78) / 100.0f,  1, static_cast<float>(GetRandomValue(28, 46)), GetRandomValue(-15, 15) / 100.0f},
            };
            s.bud = {col};
            s.rose = {col, static_cast<float>(GetRandomValue(24, 34)), 0.0f};
            stems.push_back(std::move(s));
        }
    }

    void update(float dt, float elapsed) {
        for (auto& s : stems) s.update(dt, elapsed);
    }

    void draw() const {
        for (const auto& s : stems) s.draw(HEIGHT);
    }
};

}  // namespace

int main() {
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT);
    InitWindow(Bouquet::WIDTH, Bouquet::HEIGHT, "The Digital Bouquet — Raylib C++");
    SetTargetFPS(60);

    Bouquet bouquet;
    bouquet.init(14);
    bool paused = false;
    float speed = 1.0f;
    float elapsed = 0.0f;

    while (!WindowShouldClose()) {
        if (IsKeyPressed(KEY_SPACE)) paused = !paused;
        if (IsKeyPressed(KEY_R)) { bouquet.init(14); elapsed = 0.0f; }
        if (IsKeyDown(KEY_UP) || IsKeyDown(KEY_RIGHT)) speed = std::min(3.0f, speed + 0.02f);
        if (IsKeyDown(KEY_DOWN) || IsKeyDown(KEY_LEFT)) speed = std::max(0.2f, speed - 0.02f);

        if (!paused) {
            const float dt = std::min(GetFrameTime(), 0.05f) * speed;
            elapsed += dt;
            bouquet.update(dt, elapsed);
        }

        BeginDrawing();
        ClearBackground({5, 3, 10, 255});
        bouquet.draw();
        DrawFPS(16, 14);
        EndDrawing();
    }

    CloseWindow();
    return 0;
}
