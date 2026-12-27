#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <algorithm>
#include <cmath>
#include <fstream>
#include <random>
#include <sstream>
#include <string>
#include <vector>

namespace {

constexpr float kPi = 3.14159265f;
struct CrystalVertex { glm::vec3 pos; glm::vec3 normal; glm::vec3 color; glm::vec2 uv; float delay; };
struct AuroraVertex { glm::vec3 pos; glm::vec3 color; glm::vec2 uv; };
struct SimpleVertex { glm::vec3 pos; glm::vec3 color; };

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
    float yaw = -90.0f, pitch = 16.0f, dist = 4.6f, speed = 1.0f, timeAcc = 0.0f;
    bool paused = false, dragging = false, userOrbited = false;
    double lx = 0.0, ly = 0.0;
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
    glfwWindowHint(GLFW_SAMPLES, 4);

    GLFWwindow* window = glfwCreateWindow(960, 960, "Ice Flower — OpenGL 4.1", nullptr, nullptr);
    if (!window) { glfwTerminate(); return 1; }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);
    if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress))) return 1;

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glEnable(GL_PROGRAM_POINT_SIZE);

    unsigned int progCrys = loadProgram("shaders/crystal.vert", "shaders/crystal.frag");
    unsigned int progAur = loadProgram("shaders/aurora.vert", "shaders/aurora.frag");
    unsigned int progSimp = loadProgram("shaders/simple.vert", "shaders/simple.frag");

    // 1. 3-whorl Ice Lotus
    std::vector<CrystalVertex> lv;
    std::vector<unsigned int> li;
    const struct { int count; float reach, width, lift, droop, delay; glm::vec3 c0, c1; } whorls[3] = {
        {9, 1.48f, 0.34f, 0.38f, 0.14f, 0.00f, {0.52f, 0.84f, 0.98f}, {0.86f, 0.97f, 1.00f}},
        {9, 1.15f, 0.29f, 0.62f, 0.08f, 0.14f, {0.62f, 0.89f, 1.00f}, {0.92f, 0.98f, 1.00f}},
        {7, 0.82f, 0.24f, 0.80f, 0.02f, 0.28f, {0.78f, 0.93f, 1.00f}, {1.00f, 0.94f, 0.86f}},
    };
    const int nu = 22, nv = 11;
    for (int wi = 0; wi < 3; ++wi) {
        const auto& wh = whorls[wi];
        for (int k = 0; k < wh.count; ++k) {
            const float ang = static_cast<float>(k) * (2.0f * kPi / static_cast<float>(wh.count)) + wi * 0.34f;
            const float ca = std::cos(ang), sa = std::sin(ang), nx = -sa, ny = ca;
            std::vector<glm::vec3> grid(static_cast<std::size_t>(nu * nv));
            for (int iu = 0; iu < nu; ++iu) {
                const float u = 0.03f + 0.97f * static_cast<float>(iu) / static_cast<float>(nu - 1);
                const float r = 0.06f + wh.reach * u;
                const float w = wh.width * std::pow(std::sin(kPi * u), 0.72f);
                const float za = wh.lift * std::sin(kPi * 0.62f * u) - wh.droop * std::pow(u, 2.2f);
                for (int iv = 0; iv < nv; ++iv) {
                    const float v = -1.0f + 2.0f * static_cast<float>(iv) / static_cast<float>(nv - 1);
                    const float cup = 0.10f * v * v * (1.0f - 0.4f * u);
                    grid[static_cast<std::size_t>(iu * nv + iv)] = {r * ca + (w * v) * nx, r * sa + (w * v) * ny, 0.06f + za + cup};
                }
            }
            const unsigned int base = static_cast<unsigned int>(lv.size());
            for (int iu = 0; iu < nu; ++iu) {
                const float u = 0.03f + 0.97f * static_cast<float>(iu) / static_cast<float>(nu - 1);
                const glm::vec3 col = glm::mix(wh.c0, wh.c1, u);
                for (int iv = 0; iv < nv; ++iv) {
                    const float v = -1.0f + 2.0f * static_cast<float>(iv) / static_cast<float>(nv - 1);
                    const int i0 = std::max(0, iu - 1), i1 = std::min(nu - 1, iu + 1);
                    const int j0 = std::max(0, iv - 1), j1 = std::min(nv - 1, iv + 1);
                    const glm::vec3 du = grid[static_cast<std::size_t>(i1 * nv + iv)] - grid[static_cast<std::size_t>(i0 * nv + iv)];
                    const glm::vec3 dv = grid[static_cast<std::size_t>(iu * nv + j1)] - grid[static_cast<std::size_t>(iu * nv + j0)];
                    glm::vec3 n = glm::cross(du, dv);
                    const float len = glm::length(n);
                    n = (len > 1e-6f) ? (n / len) : glm::vec3(0, 0, 1);
                    lv.push_back({grid[static_cast<std::size_t>(iu * nv + iv)], n, col, {u, v}, wh.delay});
                }
            }
            for (int iu = 0; iu < nu - 1; ++iu) {
                for (int iv = 0; iv < nv - 1; ++iv) {
                    const unsigned int a = base + static_cast<unsigned int>(iu * nv + iv), b = a + static_cast<unsigned int>(nv);
                    li.insert(li.end(), {a, a + 1, b, b, a + 1, b + 1});
                }
            }
        }
    }

    // 2. Aurora ribbons
    std::vector<AuroraVertex> av;
    std::vector<unsigned int> ai;
    const struct { float dy, z0, z1; glm::vec3 c0, c1; } ribbons[2] = {
        {11.0f, 2.2f, 4.8f, {0.16f, 0.88f, 0.72f}, {0.22f, 0.65f, 0.96f}},
        {13.5f, 3.0f, 5.8f, {0.24f, 0.92f, 0.62f}, {0.45f, 0.55f, 0.98f}},
    };
    for (int ri = 0; ri < 2; ++ri) {
        const auto& rb = ribbons[ri];
        const unsigned int base = static_cast<unsigned int>(av.size());
        for (int ix = 0; ix < 60; ++ix) {
            const float u = static_cast<float>(ix) / 59.0f;
            const float x = -12.0f + 24.0f * u, y = rb.dy + 1.8f * std::sin(u * 5.0f + ri);
            for (int iy = 0; iy < 8; ++iy) {
                const float v = static_cast<float>(iy) / 7.0f;
                av.push_back({{x, y, rb.z0 + (rb.z1 - rb.z0) * v}, glm::mix(rb.c0, rb.c1, v), {u, v}});
            }
        }
        for (int ix = 0; ix < 59; ++ix) {
            for (int iy = 0; iy < 7; ++iy) {
                const unsigned int a = base + static_cast<unsigned int>(ix * 8 + iy), b = a + 8;
                ai.insert(ai.end(), {a, a + 1, b, b, a + 1, b + 1});
            }
        }
    }

    // 3. Mountains + cabin
    std::vector<SimpleVertex> mv;
    std::vector<unsigned int> mi;
    const struct { float x, y, z, h, w; } peaks[5] = {
        {-9.5f, 10.5f, 0.0f, 3.8f, 4.2f}, {-4.5f, 11.2f, 0.0f, 5.0f, 4.8f},
        {0.8f, 12.0f, 0.0f, 4.2f, 4.0f}, {5.5f, 11.0f, 0.0f, 5.2f, 4.5f}, {10.0f, 10.6f, 0.0f, 3.6f, 4.0f}
    };
    const glm::vec3 dark(0.07f, 0.14f, 0.22f), snow(0.46f, 0.65f, 0.78f);
    for (const auto& pk : peaks) {
        const unsigned int b = static_cast<unsigned int>(mv.size());
        mv.push_back({{pk.x, pk.y, pk.z + pk.h}, snow});
        mv.push_back({{pk.x - pk.w, pk.y - 0.5f, pk.z}, dark});
        mv.push_back({{pk.x + pk.w, pk.y - 0.5f, pk.z}, dark});
        mv.push_back({{pk.x, pk.y + pk.w * 0.6f, pk.z}, dark});
        mi.insert(mi.end(), {b, b + 1, b + 2, b, b + 2, b + 3, b, b + 3, b + 1});
    }
    const unsigned int cb = static_cast<unsigned int>(mv.size());
    const glm::vec3 cabDark(0.10f, 0.12f, 0.16f), warmWin(1.00f, 0.80f, 0.42f);
    mv.push_back({{-0.32f, 7.6f, 0.0f}, cabDark}); mv.push_back({{0.32f, 7.6f, 0.0f}, cabDark});
    mv.push_back({{0.32f, 7.6f, 0.32f}, cabDark}); mv.push_back({{-0.32f, 7.6f, 0.32f}, cabDark});
    mv.push_back({{0.0f, 7.6f, 0.55f}, cabDark});
    mv.push_back({{-0.10f, 7.58f, 0.08f}, warmWin}); mv.push_back({{0.10f, 7.58f, 0.08f}, warmWin});
    mv.push_back({{0.10f, 7.58f, 0.24f}, warmWin}); mv.push_back({{-0.10f, 7.58f, 0.24f}, warmWin});
    mi.insert(mi.end(), {cb, cb+1, cb+2, cb, cb+2, cb+3, cb+3, cb+2, cb+4, cb+5, cb+6, cb+7, cb+5, cb+7, cb+8});

    // 4. Cracks + snow
    std::mt19937 rng(12);
    std::uniform_real_distribution<float> u55(-5.5f, 5.5f), uLen(0.45f, 2.2f), uAng(0.0f, 2.0f * kPi), uSn(-7.0f, 7.0f), uSy(-4.0f, 9.0f), uSz(0.1f, 4.5f);
    std::normal_distribution<float> wob(0.0f, 0.04f);
    std::vector<SimpleVertex> cracks, snowPts;
    for (int c = 0; c < 55; ++c) {
        const float cx = u55(rng), cy = u55(rng), len = uLen(rng), a = uAng(rng);
        float wAcc = 0.0f;
        glm::vec3 prev(cx, cy, 0.002f);
        for (int s = 1; s < 10; ++s) {
            const float t = static_cast<float>(s) / 9.0f;
            wAcc += wob(rng);
            glm::vec3 cur(cx + len * t * std::cos(a) + wAcc, cy + len * t * std::sin(a), 0.002f);
            cracks.push_back({prev, {0.46f, 0.78f, 0.94f}});
            cracks.push_back({cur, {0.46f, 0.78f, 0.94f}});
            prev = cur;
        }
    }
    for (int s = 0; s < 280; ++s) snowPts.push_back({{uSn(rng), uSy(rng), uSz(rng)}, {0.85f, 0.96f, 1.0f}});

    // Upload VAOs
    unsigned int vaoLotus, vboL, eboL;
    glGenVertexArrays(1, &vaoLotus); glGenBuffers(1, &vboL); glGenBuffers(1, &eboL);
    glBindVertexArray(vaoLotus);
    glBindBuffer(GL_ARRAY_BUFFER, vboL); glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(lv.size() * sizeof(CrystalVertex)), lv.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, eboL); glBufferData(GL_ELEMENT_ARRAY_BUFFER, static_cast<GLsizeiptr>(li.size() * sizeof(unsigned int)), li.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(0); glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(CrystalVertex), reinterpret_cast<void*>(offsetof(CrystalVertex, pos)));
    glEnableVertexAttribArray(1); glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(CrystalVertex), reinterpret_cast<void*>(offsetof(CrystalVertex, normal)));
    glEnableVertexAttribArray(2); glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(CrystalVertex), reinterpret_cast<void*>(offsetof(CrystalVertex, color)));
    glEnableVertexAttribArray(3); glVertexAttribPointer(3, 2, GL_FLOAT, GL_FALSE, sizeof(CrystalVertex), reinterpret_cast<void*>(offsetof(CrystalVertex, uv)));
    glEnableVertexAttribArray(4); glVertexAttribPointer(4, 1, GL_FLOAT, GL_FALSE, sizeof(CrystalVertex), reinterpret_cast<void*>(offsetof(CrystalVertex, delay)));

    unsigned int vaoAur, vboA, eboA;
    glGenVertexArrays(1, &vaoAur); glGenBuffers(1, &vboA); glGenBuffers(1, &eboA);
    glBindVertexArray(vaoAur);
    glBindBuffer(GL_ARRAY_BUFFER, vboA); glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(av.size() * sizeof(AuroraVertex)), av.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, eboA); glBufferData(GL_ELEMENT_ARRAY_BUFFER, static_cast<GLsizeiptr>(ai.size() * sizeof(unsigned int)), ai.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(0); glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(AuroraVertex), reinterpret_cast<void*>(offsetof(AuroraVertex, pos)));
    glEnableVertexAttribArray(1); glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(AuroraVertex), reinterpret_cast<void*>(offsetof(AuroraVertex, color)));
    glEnableVertexAttribArray(2); glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(AuroraVertex), reinterpret_cast<void*>(offsetof(AuroraVertex, uv)));

    unsigned int vaoMtn, vboM, eboM;
    glGenVertexArrays(1, &vaoMtn); glGenBuffers(1, &vboM); glGenBuffers(1, &eboM);
    glBindVertexArray(vaoMtn);
    glBindBuffer(GL_ARRAY_BUFFER, vboM); glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(mv.size() * sizeof(SimpleVertex)), mv.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, eboM); glBufferData(GL_ELEMENT_ARRAY_BUFFER, static_cast<GLsizeiptr>(mi.size() * sizeof(unsigned int)), mi.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(0); glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(SimpleVertex), reinterpret_cast<void*>(offsetof(SimpleVertex, pos)));
    glEnableVertexAttribArray(1); glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(SimpleVertex), reinterpret_cast<void*>(offsetof(SimpleVertex, color)));

    auto makeArrVao = [](const std::vector<SimpleVertex>& v) {
        unsigned int vao, vbo;
        glGenVertexArrays(1, &vao); glGenBuffers(1, &vbo);
        glBindVertexArray(vao); glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(v.size() * sizeof(SimpleVertex)), v.data(), GL_STATIC_DRAW);
        glEnableVertexAttribArray(0); glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(SimpleVertex), reinterpret_cast<void*>(offsetof(SimpleVertex, pos)));
        glEnableVertexAttribArray(1); glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(SimpleVertex), reinterpret_cast<void*>(offsetof(SimpleVertex, color)));
        return vao;
    };
    unsigned int vaoCracks = makeArrVao(cracks), vaoSnow = makeArrVao(snowPts);

    AppState st;
    glfwSetWindowUserPointer(window, &st);
    glfwSetKeyCallback(window, [](GLFWwindow* w, int k, int, int act, int) {
        if (act != GLFW_PRESS && act != GLFW_REPEAT) return;
        auto* s = static_cast<AppState*>(glfwGetWindowUserPointer(w));
        if (k == GLFW_KEY_ESCAPE) glfwSetWindowShouldClose(w, GLFW_TRUE);
        else if (k == GLFW_KEY_SPACE && act == GLFW_PRESS) s->paused = !s->paused;
        else if (k == GLFW_KEY_R && act == GLFW_PRESS) { s->timeAcc = 0.0f; s->userOrbited = false; }
        else if (k == GLFW_KEY_UP || k == GLFW_KEY_RIGHT) s->speed = std::min(4.0f, s->speed + 0.2f);
        else if (k == GLFW_KEY_DOWN || k == GLFW_KEY_LEFT) s->speed = std::max(0.1f, s->speed - 0.2f);
        else if (k == GLFW_KEY_EQUAL || k == GLFW_KEY_KP_ADD || k == GLFW_KEY_W) { s->userOrbited = true; s->dist = std::max(1.5f, s->dist - 0.4f); }
        else if (k == GLFW_KEY_MINUS || k == GLFW_KEY_KP_SUBTRACT || k == GLFW_KEY_S) { s->userOrbited = true; s->dist = std::min(14.0f, s->dist + 0.4f); }
    });
    glfwSetMouseButtonCallback(window, [](GLFWwindow* w, int b, int a, int) {
        auto* s = static_cast<AppState*>(glfwGetWindowUserPointer(w));
        if (b == GLFW_MOUSE_BUTTON_LEFT) { s->dragging = (a == GLFW_PRESS); glfwGetCursorPos(w, &s->lx, &s->ly); }
    });
    glfwSetCursorPosCallback(window, [](GLFWwindow* w, double x, double y) {
        auto* s = static_cast<AppState*>(glfwGetWindowUserPointer(w));
        if (!s->dragging) return;
        s->userOrbited = true;
        s->yaw -= static_cast<float>((x - s->lx) * 0.35);
        s->pitch = std::clamp(s->pitch + static_cast<float>((y - s->ly) * 0.35), 5.0f, 86.0f);
        s->lx = x; s->ly = y;
    });
    glfwSetScrollCallback(window, [](GLFWwindow* w, double, double yo) {
        auto* s = static_cast<AppState*>(glfwGetWindowUserPointer(w));
        s->userOrbited = true;
        s->dist = std::clamp(s->dist - static_cast<float>(yo * 0.6), 1.5f, 14.0f);
    });

    double lastT = glfwGetTime();
    while (!glfwWindowShouldClose(window)) {
        const double now = glfwGetTime();
        const float dt = static_cast<float>(now - lastT);
        lastT = now;
        if (!st.paused) st.timeAcc += dt * st.speed;

        int fbW = 0, fbH = 0;
        glfwGetFramebufferSize(window, &fbW, &fbH);
        glViewport(0, 0, fbW, fbH);
        glClearColor(0.025f, 0.068f, 0.118f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        float cp = std::clamp(st.timeAcc / 6.5f, 0.0f, 1.0f);
        cp = cp * cp * (3.0f - 2.0f * cp);
        const float autoPitch = 62.0f * (1.0f - cp) + 14.0f * cp;
        const float autoDist = 2.9f * (1.0f - cp) + 4.8f * cp;

        const float az = glm::radians(st.yaw + std::sin(st.timeAcc * 0.2f) * 8.0f);
        const float el = glm::radians(st.userOrbited ? st.pitch : autoPitch);
        const float d = st.userOrbited ? st.dist : autoDist;
        const glm::vec3 target(0.0f, 0.4f * cp, 0.25f);
        const glm::vec3 eye = target + glm::vec3(d * std::cos(el) * std::cos(az), d * std::cos(el) * std::sin(az), d * std::sin(el));
        const glm::mat4 view = glm::lookAt(eye, target, glm::vec3(0.0f, 0.0f, 1.0f));
        const glm::mat4 proj = glm::perspective(glm::radians(45.0f), static_cast<float>(fbW) / std::max(fbH, 1), 0.1f, 60.0f);

        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glUseProgram(progSimp);
        glUniformMatrix4fv(glGetUniformLocation(progSimp, "uView"), 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(glGetUniformLocation(progSimp, "uProj"), 1, GL_FALSE, glm::value_ptr(proj));
        glUniform1f(glGetUniformLocation(progSimp, "uPointSize"), 3.2f);
        glUniform1f(glGetUniformLocation(progSimp, "uAlpha"), 0.95f);
        glBindVertexArray(vaoMtn); glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(mi.size()), GL_UNSIGNED_INT, nullptr);
        glUniform1f(glGetUniformLocation(progSimp, "uAlpha"), 0.32f);
        glBindVertexArray(vaoCracks); glDrawArrays(GL_LINES, 0, static_cast<GLsizei>(cracks.size()));
        glUniform1f(glGetUniformLocation(progSimp, "uAlpha"), 0.72f);
        glBindVertexArray(vaoSnow); glDrawArrays(GL_POINTS, 0, static_cast<GLsizei>(snowPts.size()));

        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        glDisable(GL_DEPTH_TEST);
        glUseProgram(progAur);
        glUniformMatrix4fv(glGetUniformLocation(progAur, "uView"), 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(glGetUniformLocation(progAur, "uProj"), 1, GL_FALSE, glm::value_ptr(proj));
        glUniform1f(glGetUniformLocation(progAur, "uTime"), st.timeAcc);
        glBindVertexArray(vaoAur); glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(ai.size()), GL_UNSIGNED_INT, nullptr);
        glEnable(GL_DEPTH_TEST);

        const float bloom = std::clamp(st.timeAcc / 4.2f, 0.0f, 1.0f);
        glUseProgram(progCrys);
        glUniformMatrix4fv(glGetUniformLocation(progCrys, "uView"), 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(glGetUniformLocation(progCrys, "uProj"), 1, GL_FALSE, glm::value_ptr(proj));
        glUniform3fv(glGetUniformLocation(progCrys, "uCameraPos"), 1, glm::value_ptr(eye));
        glUniform1f(glGetUniformLocation(progCrys, "uTime"), st.timeAcc);
        glUniform1f(glGetUniformLocation(progCrys, "uBloom"), bloom);

        glDepthMask(GL_FALSE);
        glUniform1f(glGetUniformLocation(progCrys, "uReflect"), 1.0f);
        glBindVertexArray(vaoLotus); glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(li.size()), GL_UNSIGNED_INT, nullptr);
        glUniform1f(glGetUniformLocation(progCrys, "uReflect"), 0.0f);
        glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(li.size()), GL_UNSIGNED_INT, nullptr);
        glDepthMask(GL_TRUE);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}
