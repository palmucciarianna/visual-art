#include "raylib.h"
#include <algorithm>
#include <cmath>
#include <vector>

namespace {

struct Star { Vector2 pos; float radius; float phase; float speed; };
struct Tree { int x; int baseY; int height; };
struct Ripple { float x; float y; float len; float phase; };
struct Spark { Vector2 pos; Vector2 vel; Color col; float life; };

class LandscapeScene {
public:
    static constexpr int WIDTH = 1200;
    static constexpr int HEIGHT = 700;
    static constexpr int LAKE_Y = 460;

    void init() {
        stars.clear();
        for (int i = 0; i < 320; ++i) {
            stars.push_back({
                {static_cast<float>(GetRandomValue(0, WIDTH)), static_cast<float>(GetRandomValue(0, LAKE_Y - 20))},
                GetRandomValue(8, 25) / 10.0f,
                GetRandomValue(0, 628) / 100.0f,
                GetRandomValue(15, 40) / 10.0f
            });
        }
        trees.clear();
        for (int i = 0; i < 38; ++i) {
            trees.push_back({GetRandomValue(15, WIDTH - 15), LAKE_Y + GetRandomValue(-4, 6), GetRandomValue(24, 54)});
        }
        ripples.clear();
        for (int i = 0; i < 110; ++i) {
            ripples.push_back({
                static_cast<float>(GetRandomValue(0, WIDTH)),
                static_cast<float>(GetRandomValue(LAKE_Y + 8, HEIGHT - 6)),
                static_cast<float>(GetRandomValue(12, 46)),
                GetRandomValue(0, 628) / 100.0f
            });
        }
        sparks.clear();
        spawnBurst();
    }

    void spawnBurst() {
        static const Color pal[5] = {
            {255, 209, 102, 255}, {255, 93, 115, 255}, {155, 246, 255, 255},
            {205, 180, 219, 255}, {184, 242, 139, 255}
        };
        const Vector2 c = {static_cast<float>(GetRandomValue(140, WIDTH - 140)), static_cast<float>(GetRandomValue(80, LAKE_Y - 140))};
        const Color col = pal[burstIdx++ % 5];
        const int n = GetRandomValue(75, 120);
        for (int i = 0; i < n; ++i) {
            const float a = GetRandomValue(0, 628) / 100.0f;
            const float sp = static_cast<float>(GetRandomValue(60, 230));
            sparks.push_back({c, {std::cos(a) * sp, std::sin(a) * sp}, col, 1.0f});
        }
    }

    void update(float dt) {
        simTime += dt;
        burstTimer += dt;
        if (burstTimer >= 0.85f) {
            burstTimer = 0.0f;
            spawnBurst();
        }
        for (auto& s : sparks) {
            s.pos.x += s.vel.x * dt;
            s.pos.y += s.vel.y * dt;
            s.vel.y += 120.0f * dt;
            s.vel.x *= (1.0f - 0.6f * dt);
            s.life -= 0.72f * dt;
        }
        sparks.erase(std::remove_if(sparks.begin(), sparks.end(), [](const Spark& s) {
            return s.life <= 0.0f || s.pos.y >= LAKE_Y;
        }), sparks.end());
    }

    void draw() const {
        DrawRectangleGradientV(0, 0, WIDTH, LAKE_Y, {10, 8, 36, 255}, {28, 22, 74, 255});

        for (const auto& s : stars) {
            const unsigned char b = static_cast<unsigned char>(145 + 110 * (0.5f + 0.5f * std::sin(simTime * s.speed + s.phase)));
            DrawCircleV(s.pos, s.radius, {b, b, 255, 255});
        }

        for (const auto& s : sparks) {
            Color c = s.col;
            c.a = static_cast<unsigned char>(std::clamp(s.life, 0.0f, 1.0f) * 255);
            DrawCircleV(s.pos, std::max(1.0f, 3.2f * s.life), c);
        }

        // Far snow-capped mountains
        DrawTriangle({0, 440}, {340, 390}, {160, 240}, {42, 52, 108, 255});
        DrawTriangle({340, 390}, {760, 385}, {540, 195}, {52, 62, 122, 255});
        DrawTriangle({760, 385}, {1200, 430}, {980, 235}, {42, 52, 108, 255});
        DrawRectangle(0, 385, WIDTH, LAKE_Y - 385, {42, 52, 108, 255});

        // Snow caps
        DrawTriangle({160, 240}, {124, 288}, {196, 288}, {215, 226, 252, 255});
        DrawTriangle({540, 195}, {500, 245}, {580, 245}, {225, 234, 255, 255});
        DrawTriangle({980, 235}, {944, 283}, {1016, 283}, {215, 226, 252, 255});

        // Mid mountains
        DrawTriangle({0, 460}, {490, 445}, {240, 315}, {26, 40, 86, 255});
        DrawTriangle({490, 445}, {990, 450}, {740, 290}, {30, 45, 96, 255});
        DrawTriangle({990, 450}, {1200, 460}, {1200, 340}, {26, 40, 86, 255});

        // Shoreline pines
        for (const auto& t : trees) {
            for (int tier = 0; tier < 3; ++tier) {
                const float ty = static_cast<float>(t.baseY) - tier * (t.height * 0.25f);
                const float tw = (t.height * 0.42f) * (1.0f - tier * 0.24f);
                const float th = t.height * 0.42f;
                DrawTriangle({static_cast<float>(t.x), ty - th}, {t.x - tw, ty}, {t.x + tw, ty}, {12, 34, 48, 255});
            }
        }

        // Reflective lake + ripples
        DrawRectangleGradientV(0, LAKE_Y, WIDTH, HEIGHT - LAKE_Y, {14, 34, 84, 255}, {7, 18, 48, 255});
        // Inverted mountain reflections
        DrawTriangle({160, 680}, {0, 480}, {340, 530}, {42, 52, 108, 70});
        DrawTriangle({540, 700}, {340, 530}, {760, 535}, {52, 62, 122, 70});
        DrawTriangle({980, 685}, {760, 535}, {1200, 490}, {42, 52, 108, 70});

        for (const auto& r : ripples) {
            const float dx = std::sin(simTime * 2.2f + r.phase) * 8.0f;
            DrawLineEx({r.x + dx, r.y}, {r.x + dx + r.len, r.y}, 1.5f, {75, 125, 195, 130});
        }

        // Luminous 2027 title
        const float alpha = std::clamp((simTime - 0.5f) / 2.5f, 0.0f, 1.0f);
        if (alpha > 0.01f) {
            const unsigned char a = static_cast<unsigned char>(alpha * 255);
            const unsigned char ga = static_cast<unsigned char>(alpha * 90);
            DrawText("2027", WIDTH / 2 - 122, 182, 104, {255, 224, 140, ga});
            DrawText("2027", WIDTH / 2 - 125, 180, 104, {245, 248, 255, a});
        }
    }

    float simTime = 0.0f;
private:
    std::vector<Star> stars;
    std::vector<Tree> trees;
    std::vector<Ripple> ripples;
    std::vector<Spark> sparks;
    float burstTimer = 0.0f;
    int burstIdx = 0;
};

}  // namespace

int main() {
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT);
    InitWindow(LandscapeScene::WIDTH, LandscapeScene::HEIGHT, "New Year 2027 — Raylib C++");
    SetTargetFPS(60);

    LandscapeScene scene;
    scene.init();
    bool paused = false;
    float speed = 1.0f;

    while (!WindowShouldClose()) {
        if (IsKeyPressed(KEY_SPACE)) paused = !paused;
        if (IsKeyPressed(KEY_R)) { scene.init(); scene.simTime = 0.0f; }
        if (IsKeyDown(KEY_UP) || IsKeyDown(KEY_RIGHT)) speed = std::min(3.0f, speed + 0.02f);
        if (IsKeyDown(KEY_DOWN) || IsKeyDown(KEY_LEFT)) speed = std::max(0.2f, speed - 0.02f);

        if (!paused) scene.update(std::min(GetFrameTime(), 0.05f) * speed);

        BeginDrawing();
        ClearBackground({10, 8, 36, 255});
        scene.draw();
        DrawFPS(16, 14);
        EndDrawing();
    }

    CloseWindow();
    return 0;
}
