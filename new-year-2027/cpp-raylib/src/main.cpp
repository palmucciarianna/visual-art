#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>

#include <algorithm>
#include <cmath>
#include <fstream>
#include <random>
#include <sstream>
#include <string>
#include <vector>

namespace {

constexpr float kPi = 3.14159265f;
struct NyPoint { glm::vec2 pos; glm::vec3 col; float size; float kind; float phase; };
struct Spark { glm::vec2 pos; glm::vec2 vel; glm::vec3 col; float life; };

unsigned int loadProgram(const std::string& vPath, const std::string& fPath) {
    auto read = [](const std::string& p) { std::ifstream f(p); std::stringstream ss; ss << f.rdbuf(); return ss.str(); };
    auto compile = [](unsigned int type, const std::string& src) {
        unsigned int s = glCreateShader(type); const char* c = src.c_str();
        glShaderSource(s, 1, &c, nullptr); glCompileShader(s); return s;
    };
    unsigned int vs = compile(GL_VERTEX_SHADER, read(vPath)), fs = compile(GL_FRAGMENT_SHADER, read(fPath));
    unsigned int prog = glCreateProgram(); glAttachShader(prog, vs); glAttachShader(prog, fs); glLinkProgram(prog);
    glDeleteShader(vs); glDeleteShader(fs); return prog;
}

struct AppState {
    std::mt19937 rng{2027};
    std::vector<Spark> sparks;
    float time = 0.0f, speed = 1.0f, burstTimer = 0.0f;
    int burstIdx = 0;
    bool paused = false;

    void spawnBurst() {
        static const glm::vec3 pal[4] = {{1.0f,0.82f,0.40f},{1.0f,0.36f,0.45f},{0.61f,0.96f,1.0f},{0.80f,0.71f,0.86f}};
        std::uniform_real_distribution<float> xD(-0.75f, 0.75f), yD(0.15f, 0.75f), aD(0.0f, 2.0f * kPi), sD(0.15f, 0.55f);
        const glm::vec2 c(xD(rng), yD(rng));
        const glm::vec3 col = pal[burstIdx++ % 4];
        for (int i = 0; i < 110; ++i) {
            const float a = aD(rng), sp = sD(rng);
            sparks.push_back({c, {std::cos(a) * sp, std::sin(a) * sp}, col, 1.0f});
        }
    }
};

}  // namespace

int main() {
    if (!glfwInit()) return 1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    GLFWwindow* window = glfwCreateWindow(1200, 760, "New Year 2027 — OpenGL 4.1", nullptr, nullptr);
    if (!window) { glfwTerminate(); return 1; }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);
    if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress))) return 1;

    glEnable(GL_BLEND);
    glEnable(GL_PROGRAM_POINT_SIZE);

    unsigned int prog = loadProgram("shaders/ny.vert", "shaders/ny.frag");

    AppState st;
    std::uniform_real_distribution<float> u01(0.0f, 1.0f), u11(-1.0f, 1.0f), uAng(0.0f, 2.0f * kPi);
    std::normal_distribution<float> n02(0.0f, 0.02f), n11(0.0f, 0.11f), n05(0.0f, 0.05f);

    std::vector<NyPoint> pts;
    pts.reserve(28000);

    // 1. Stars
    for (int i = 0; i < 440; ++i) {
        pts.push_back({{u11(st.rng), -0.18f + 1.16f * u01(st.rng)}, {0.84f, 0.88f, 1.00f}, 1.8f + 2.4f * u01(st.rng), 1.0f, uAng(st.rng)});
    }
    // 2. Full Moon
    for (int i = 0; i < 750; ++i) {
        const float r = 0.14f * std::sqrt(u01(st.rng)), a = uAng(st.rng);
        const float cr = 0.82f + 0.18f * std::sin(r * 40.0f) * std::cos(a * 3.0f);
        pts.push_back({{0.62f + r * std::cos(a) * 0.65f, 0.66f + r * std::sin(a)}, {0.98f * cr, 0.97f * cr, 0.92f * cr}, 3.4f, 1.0f, a});
    }
    // 3. 3-layer snowy mountains + lake reflections
    const float lakeY = -0.22f;
    const struct { float base, amp, ph; glm::vec3 cDark, cSnow; } layers[3] = {
        {0.28f, 0.24f, 0.0f, {0.34f, 0.38f, 0.68f}, {0.86f, 0.90f, 1.00f}},
        {0.16f, 0.19f, 1.7f, {0.24f, 0.30f, 0.56f}, {0.76f, 0.82f, 0.96f}},
        {0.04f, 0.14f, 3.4f, {0.16f, 0.22f, 0.44f}, {0.62f, 0.72f, 0.88f}},
    };
    for (const auto& l : layers) {
        for (int i = 0; i < 4200; ++i) {
            const float x = u11(st.rng);
            const float ridge = std::max(lakeY + 0.02f, lakeY + l.base + l.amp * std::sin(x * 3.1f + l.ph) + 0.08f * std::sin(x * 7.2f + l.ph));
            const float y = lakeY + u01(st.rng) * (ridge - lakeY);
            const float hf = (y - lakeY) / std::max(ridge - lakeY, 1e-4f);
            const glm::vec3 c = (hf > 0.74f) ? l.cSnow : l.cDark;
            pts.push_back({{x, y}, c, 2.2f + 1.6f * u01(st.rng), 0.0f, 0.0f});
            const float ry = lakeY - (y - lakeY) * 0.82f;
            if (ry > -0.98f) pts.push_back({{x, ry}, {c.r * 0.65f, c.g * 0.72f, c.b * 0.85f}, 2.8f, 2.0f, x * 10.0f});
        }
    }
    // 4. Hanok pavilion
    const float hx = 0.28f, hy = lakeY + 0.02f;
    for (int i = 0; i < 900; ++i) {
        const float px = hx - 0.26f + 0.52f * u01(st.rng), py = hy + 0.13f * u01(st.rng);
        const bool inWin = (std::abs(px - hx) < 0.15f) && (py < hy + 0.08f);
        const glm::vec3 col = inWin ? glm::vec3(1.00f, 0.78f, 0.38f) : glm::vec3(0.16f, 0.22f, 0.30f);
        pts.push_back({{px, py}, col, 3.2f, 0.0f, 0.0f});
        pts.push_back({{px, lakeY - (py - lakeY) * 0.85f}, col * 0.6f, 2.8f, 2.0f, px * 8.0f});
    }
    for (int i = 0; i < 700; ++i) {
        const float u = u11(st.rng), px = hx + u * 0.34f;
        const float ry = hy + 0.13f + 0.09f * (1.0f - std::abs(u)) + 0.03f * u * u;
        const float py = hy + 0.12f + u01(st.rng) * (ry - (hy + 0.12f));
        const glm::vec3 col = (py < hy + 0.145f) ? glm::vec3(0.78f, 0.22f, 0.24f) : glm::vec3(0.14f, 0.36f, 0.38f);
        pts.push_back({{px, py}, col, 3.4f, 0.0f, 0.0f});
    }
    // 5. Red pine
    for (int i = 0; i < 850; ++i) {
        const float u = u01(st.rng), tx = -0.68f + 0.14f * std::sin(u * 3.0f) + n02(st.rng), ty = lakeY + u * 0.34f;
        pts.push_back({{tx, ty}, {0.38f, 0.22f, 0.16f}, 3.2f, 3.0f, u * 3.0f});
        if (u > 0.45f) {
            const float cx = tx + n11(st.rng), cy = ty + n05(st.rng);
            pts.push_back({{cx, cy}, {0.12f, 0.44f, 0.26f}, 3.8f, 3.0f, cx * 4.0f});
        }
    }
    // 6. Cranes
    const glm::vec2 cranePos[2] = {{0.18f, 0.56f}, {0.32f, 0.64f}};
    for (int ci = 0; ci < 2; ++ci) {
        for (int k = 0; k < 18; ++k) {
            const float u = (static_cast<float>(k) / 17.0f) - 0.5f;
            pts.push_back({{cranePos[ci].x + u * 0.07f, cranePos[ci].y + std::abs(u) * 0.03f}, {0.94f, 0.96f, 1.00f}, 3.0f, 4.0f, ci * 1.5f});
        }
    }
    // 7. Luminous particle-stippled "2027"
    const char* g2[7] = {"11111","00001","00001","11111","10000","10000","11111"};
    const char* g0[7] = {"11111","10001","10001","10001","10001","10001","11111"};
    const char* g7[7] = {"11111","00001","00010","00100","01000","01000","01000"};
    const char** digits[4] = {g2, g0, g2, g7};
    const float charW = 0.14f, charH = 0.24f, gap = 0.05f;
    const float startX = -(4 * charW + 3 * gap) * 0.5f - 0.08f, baseY = 0.28f;
    std::normal_distribution<float> n008(0.0f, 0.008f);
    for (int di = 0; di < 4; ++di) {
        const float gx0 = startX + di * (charW + gap);
        for (int r = 0; r < 7; ++r) {
            for (int c = 0; c < 5; ++c) {
                if (digits[di][r][c] == '1') {
                    const float cx = gx0 + (c / 4.0f) * charW;
                    const float cy = baseY + ((6 - r) / 6.0f) * charH;
                    for (int k = 0; k < 14; ++k) {
                        const float gm = u01(st.rng);
                        pts.push_back({{cx + n008(st.rng), cy + n008(st.rng)}, {1.0f, 0.92f + 0.08f * gm, 0.65f + 0.35f * gm}, 3.2f + 2.0f * u01(st.rng), 5.0f, uAng(st.rng)});
                    }
                }
            }
        }
    }

    auto setupVao = [](unsigned int& vao, unsigned int& vbo, const void* data, std::size_t bytes, GLenum usage) {
        glGenVertexArrays(1, &vao); glGenBuffers(1, &vbo);
        glBindVertexArray(vao); glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(bytes), data, usage);
        glEnableVertexAttribArray(0); glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(NyPoint), reinterpret_cast<void*>(offsetof(NyPoint, pos)));
        glEnableVertexAttribArray(1); glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(NyPoint), reinterpret_cast<void*>(offsetof(NyPoint, col)));
        glEnableVertexAttribArray(2); glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, sizeof(NyPoint), reinterpret_cast<void*>(offsetof(NyPoint, size)));
        glEnableVertexAttribArray(3); glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, sizeof(NyPoint), reinterpret_cast<void*>(offsetof(NyPoint, kind)));
        glEnableVertexAttribArray(4); glVertexAttribPointer(4, 1, GL_FLOAT, GL_FALSE, sizeof(NyPoint), reinterpret_cast<void*>(offsetof(NyPoint, phase)));
    };
    unsigned int vaoScene, vboScene, vaoFw, vboFw;
    setupVao(vaoScene, vboScene, pts.data(), pts.size() * sizeof(NyPoint), GL_STATIC_DRAW);
    setupVao(vaoFw, vboFw, nullptr, 4096 * sizeof(NyPoint), GL_DYNAMIC_DRAW);
    st.spawnBurst();

    glfwSetWindowUserPointer(window, &st);
    glfwSetKeyCallback(window, [](GLFWwindow* w, int k, int, int act, int) {
        if (act != GLFW_PRESS && act != GLFW_REPEAT) return;
        auto* s = static_cast<AppState*>(glfwGetWindowUserPointer(w));
        if (k == GLFW_KEY_ESCAPE) glfwSetWindowShouldClose(w, GLFW_TRUE);
        else if (k == GLFW_KEY_SPACE && act == GLFW_PRESS) s->paused = !s->paused;
        else if (k == GLFW_KEY_R && act == GLFW_PRESS) { s->time = 0.0f; s->spawnBurst(); }
        else if (k == GLFW_KEY_UP || k == GLFW_KEY_RIGHT) s->speed = std::min(3.0f, s->speed + 0.2f);
        else if (k == GLFW_KEY_DOWN || k == GLFW_KEY_LEFT) s->speed = std::max(0.2f, s->speed - 0.2f);
    });

    std::vector<NyPoint> fwPts;
    double lastT = glfwGetTime();
    while (!glfwWindowShouldClose(window)) {
        const double now = glfwGetTime();
        const float dt = std::min(static_cast<float>(now - lastT), 0.05f) * st.speed;
        lastT = now;
        if (!st.paused) {
            st.time += dt;
            st.burstTimer += dt;
            if (st.burstTimer >= 0.9f) { st.burstTimer = 0.0f; st.spawnBurst(); }
            for (auto& s : st.sparks) { s.pos += s.vel * dt; s.vel.y -= 0.35f * dt; s.life -= 0.65f * dt; }
            st.sparks.erase(std::remove_if(st.sparks.begin(), st.sparks.end(), [](const Spark& s) {
                return s.life <= 0.0f || s.pos.y <= -0.22f;
            }), st.sparks.end());
        }

        int fbW = 0, fbH = 0;
        glfwGetFramebufferSize(window, &fbW, &fbH);
        glViewport(0, 0, fbW, fbH);
        glClearColor(0.067f, 0.047f, 0.165f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glUseProgram(prog);
        glUniform1f(glGetUniformLocation(prog, "uTime"), st.time);
        glBindVertexArray(vaoScene);
        glDrawArrays(GL_POINTS, 0, static_cast<GLsizei>(pts.size()));

        if (!st.sparks.empty()) {
            fwPts.clear();
            for (const auto& s : st.sparks) fwPts.push_back({s.pos, s.col, 8.0f * s.life, 0.0f, 0.0f});
            glBindBuffer(GL_ARRAY_BUFFER, vboFw);
            glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(fwPts.size() * sizeof(NyPoint)), fwPts.data(), GL_DYNAMIC_DRAW);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE);
            glBindVertexArray(vaoFw);
            glDrawArrays(GL_POINTS, 0, static_cast<GLsizei>(fwPts.size()));
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}
