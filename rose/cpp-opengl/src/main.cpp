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
struct RoseVertex { glm::vec3 pos; glm::vec3 normal; glm::vec3 color; float delay; };
struct EmberVertex { glm::vec3 pos; float phase; };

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

template <typename EvalFn, typename ColorFn>
void addParametricGrid(std::vector<RoseVertex>& verts, std::vector<unsigned int>& idx, int nu, int nv, float delay, EvalFn evalPos, ColorFn evalCol) {
    const unsigned int base = static_cast<unsigned int>(verts.size());
    std::vector<glm::vec3> grid(static_cast<std::size_t>(nu * nv));
    for (int i = 0; i < nu; ++i)
        for (int j = 0; j < nv; ++j)
            grid[static_cast<std::size_t>(i * nv + j)] = evalPos(i, j);

    for (int i = 0; i < nu; ++i) {
        for (int j = 0; j < nv; ++j) {
            const int i0 = std::max(0, i - 1), i1 = std::min(nu - 1, i + 1);
            const int j0 = std::max(0, j - 1), j1 = std::min(nv - 1, j + 1);
            const glm::vec3 du = grid[static_cast<std::size_t>(i1 * nv + j)] - grid[static_cast<std::size_t>(i0 * nv + j)];
            const glm::vec3 dv = grid[static_cast<std::size_t>(i * nv + j1)] - grid[static_cast<std::size_t>(i * nv + j0)];
            glm::vec3 n = glm::cross(du, dv);
            const float len = glm::length(n);
            n = (len > 1e-6f) ? (n / len) : glm::vec3(0, 0, 1);
            verts.push_back({grid[static_cast<std::size_t>(i * nv + j)], n, evalCol(i, j), delay});
        }
    }
    for (int i = 0; i < nu - 1; ++i) {
        for (int j = 0; j < nv - 1; ++j) {
            const unsigned int a = base + static_cast<unsigned int>(i * nv + j), b = a + static_cast<unsigned int>(nv);
            idx.insert(idx.end(), {a, a + 1, b, b, a + 1, b + 1});
        }
    }
}

struct AppState {
    float yaw = 35.0f, pitch = 24.0f, dist = 3.1f, speed = 1.0f, timeAcc = 0.0f;
    bool paused = false, dragging = false;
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

    GLFWwindow* window = glfwCreateWindow(960, 960, "Rose — OpenGL 4.1", nullptr, nullptr);
    if (!window) { glfwTerminate(); return 1; }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);
    if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress))) return 1;

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glEnable(GL_PROGRAM_POINT_SIZE);

    unsigned int prog = loadProgram("shaders/rose.vert", "shaders/rose.frag");
    unsigned int progEmb = loadProgram("shaders/ember.vert", "shaders/ember.frag");

    std::vector<RoseVertex> verts;
    std::vector<unsigned int> idx;
    const glm::vec3 cDeep(0.36f, 0.02f, 0.09f), cVelvet(0.88f, 0.10f, 0.28f), cRim(1.00f, 0.62f, 0.72f);
    const float golden = 2.39996323f;

    // 36 spiral ruffled petals
    for (int p = 0; p < 36; ++p) {
        const float q = static_cast<float>(p) / 35.0f;
        const float theta = static_cast<float>(p) * golden;
        const float reach = 0.20f + 0.58f * std::sqrt(q);
        const float span = 1.36f - 0.54f * q;
        addParametricGrid(verts, idx, 24, 17, 0.03f + 0.36f * q,
            [&](int iu, int iv) {
                const float u = 0.03f + 0.97f * static_cast<float>(iu) / 23.0f;
                const float v = -1.0f + 2.0f * static_cast<float>(iv) / 16.0f;
                const float ruffle = 0.024f * u * std::sin(v * 5.0f + p);
                const float cupR = reach * (0.22f + 0.78f * u + 0.15f * std::sin(kPi * u) * std::cos(v * kPi * 0.5f)) + ruffle;
                const float ang = theta + v * span * (1.0f - 0.62f * u);
                const float tipCurl = -0.12f * q * std::pow(u, 2.6f);
                return glm::vec3(cupR * std::cos(ang), cupR * std::sin(ang), 0.68f - 0.24f * q + 0.26f * std::sin(kPi * u) - 0.09f * v * v + tipCurl + ruffle * 0.6f);
            },
            [&](int iu, int) {
                const float u = 0.03f + 0.97f * static_cast<float>(iu) / 23.0f;
                const float tone = std::clamp(0.18f + 0.68f * u + 0.14f * q, 0.0f, 1.0f);
                glm::vec3 c = glm::mix(cDeep, cVelvet, tone);
                return (u > 0.84f) ? glm::mix(c, cRim, 0.45f) : c;
            });
    }

    // Bud
    addParametricGrid(verts, idx, 14, 22, 0.0f,
        [](int iv, int iu) {
            const float v = kPi * static_cast<float>(iv) / 13.0f, u = 2.0f * kPi * static_cast<float>(iu) / 21.0f;
            return glm::vec3(0.16f * std::sin(v) * std::cos(u), 0.16f * std::sin(v) * std::sin(u), 0.68f + 0.22f * std::cos(v));
        },
        [](int, int) { return glm::vec3(0.52f, 0.04f, 0.15f); });

    // 5 Sepals
    for (int k = 0; k < 5; ++k) {
        const float ka = static_cast<float>(k) * (2.0f * kPi / 5.0f);
        addParametricGrid(verts, idx, 12, 9, -1.0f,
            [&](int iu, int iv) {
                const float u = static_cast<float>(iu) / 11.0f, v = -1.0f + 2.0f * static_cast<float>(iv) / 8.0f;
                const float sr = 0.06f + 0.34f * u, sw = 0.09f * (1.0f - u);
                const float sa = ka + v * sw / std::max(sr, 0.05f);
                return glm::vec3(sr * std::cos(sa), sr * std::sin(sa), 0.38f - 0.12f * u + 0.04f * v * v);
            },
            [](int, int) { return glm::vec3(0.18f, 0.48f, 0.24f); });
    }

    // Stem
    addParametricGrid(verts, idx, 32, 13, -1.0f,
        [](int iz, int ia) {
            const float z = -1.20f + 1.60f * static_cast<float>(iz) / 31.0f;
            const float a = 2.0f * kPi * static_cast<float>(ia) / 12.0f;
            return glm::vec3(0.075f * std::sin(z * 2.0f) + 0.042f * std::cos(a), 0.075f * std::cos(z * 2.0f) + 0.042f * std::sin(a), z);
        },
        [](int, int) { return glm::vec3(0.20f, 0.54f, 0.29f); });

    // 4 Leaves
    const struct { float side, zOff, rotY; } leafCfg[4] = {{-1.0f,-0.30f,0.0f},{1.0f,-0.45f,0.3f},{-0.8f,-0.70f,-0.4f},{0.9f,-0.82f,0.5f}};
    for (const auto& lc : leafCfg) {
        addParametricGrid(verts, idx, 18, 11, -1.0f,
            [&](int iu, int iv) {
                const float u = static_cast<float>(iu) / 17.0f, v = -1.0f + 2.0f * static_cast<float>(iv) / 10.0f;
                return glm::vec3(
                    lc.side * (0.06f + 0.65f * u) * std::cos(lc.rotY),
                    0.15f * std::sin(u * kPi) + 0.19f * v * std::sin(kPi * u) + lc.side * 0.25f * u * std::sin(lc.rotY),
                    lc.zOff + 0.32f * u - 0.10f * u * u + 0.05f * v * v
                );
            },
            [](int, int iv) {
                const float v = -1.0f + 2.0f * static_cast<float>(iv) / 10.0f;
                return (std::abs(v) < 0.18f) ? glm::vec3(0.52f, 0.80f, 0.44f) : glm::vec3(0.24f, 0.62f, 0.34f);
            });
    }

    std::mt19937 rng(9);
    std::uniform_real_distribution<float> u11(-1.1f, 1.1f), uZ(-0.8f, 1.2f), uPh(0.0f, 2.0f * kPi);
    std::vector<EmberVertex> embers;
    for (int i = 0; i < 90; ++i) embers.push_back({{u11(rng), u11(rng), uZ(rng)}, uPh(rng)});

    unsigned int vao, vbo, ebo, vaoEmb, vboEmb;
    glGenVertexArrays(1, &vao); glGenBuffers(1, &vbo); glGenBuffers(1, &ebo);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo); glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(verts.size() * sizeof(RoseVertex)), verts.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo); glBufferData(GL_ELEMENT_ARRAY_BUFFER, static_cast<GLsizeiptr>(idx.size() * sizeof(unsigned int)), idx.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(0); glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(RoseVertex), reinterpret_cast<void*>(offsetof(RoseVertex, pos)));
    glEnableVertexAttribArray(1); glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(RoseVertex), reinterpret_cast<void*>(offsetof(RoseVertex, normal)));
    glEnableVertexAttribArray(2); glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(RoseVertex), reinterpret_cast<void*>(offsetof(RoseVertex, color)));
    glEnableVertexAttribArray(3); glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, sizeof(RoseVertex), reinterpret_cast<void*>(offsetof(RoseVertex, delay)));

    glGenVertexArrays(1, &vaoEmb); glGenBuffers(1, &vboEmb);
    glBindVertexArray(vaoEmb);
    glBindBuffer(GL_ARRAY_BUFFER, vboEmb); glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(embers.size() * sizeof(EmberVertex)), embers.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(0); glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(EmberVertex), reinterpret_cast<void*>(offsetof(EmberVertex, pos)));
    glEnableVertexAttribArray(1); glVertexAttribPointer(1, 1, GL_FLOAT, GL_FALSE, sizeof(EmberVertex), reinterpret_cast<void*>(offsetof(EmberVertex, phase)));

    AppState st;
    glfwSetWindowUserPointer(window, &st);
    glfwSetKeyCallback(window, [](GLFWwindow* w, int k, int, int act, int) {
        if (act != GLFW_PRESS && act != GLFW_REPEAT) return;
        auto* s = static_cast<AppState*>(glfwGetWindowUserPointer(w));
        if (k == GLFW_KEY_ESCAPE) glfwSetWindowShouldClose(w, GLFW_TRUE);
        else if (k == GLFW_KEY_SPACE && act == GLFW_PRESS) s->paused = !s->paused;
        else if (k == GLFW_KEY_R && act == GLFW_PRESS) s->timeAcc = 0.0f;
        else if (k == GLFW_KEY_UP || k == GLFW_KEY_RIGHT) s->speed = std::min(4.0f, s->speed + 0.2f);
        else if (k == GLFW_KEY_DOWN || k == GLFW_KEY_LEFT) s->speed = std::max(0.1f, s->speed - 0.2f);
        else if (k == GLFW_KEY_EQUAL || k == GLFW_KEY_KP_ADD || k == GLFW_KEY_W) s->dist = std::max(1.4f, s->dist - 0.35f);
        else if (k == GLFW_KEY_MINUS || k == GLFW_KEY_KP_SUBTRACT || k == GLFW_KEY_S) s->dist = std::min(10.0f, s->dist + 0.35f);
    });
    glfwSetMouseButtonCallback(window, [](GLFWwindow* w, int b, int a, int) {
        auto* s = static_cast<AppState*>(glfwGetWindowUserPointer(w));
        if (b == GLFW_MOUSE_BUTTON_LEFT) { s->dragging = (a == GLFW_PRESS); glfwGetCursorPos(w, &s->lx, &s->ly); }
    });
    glfwSetCursorPosCallback(window, [](GLFWwindow* w, double x, double y) {
        auto* s = static_cast<AppState*>(glfwGetWindowUserPointer(w));
        if (!s->dragging) return;
        s->yaw -= static_cast<float>((x - s->lx) * 0.35);
        s->pitch = std::clamp(s->pitch + static_cast<float>((y - s->ly) * 0.35), -60.0f, 80.0f);
        s->lx = x; s->ly = y;
    });
    glfwSetScrollCallback(window, [](GLFWwindow* w, double, double yo) {
        auto* s = static_cast<AppState*>(glfwGetWindowUserPointer(w));
        s->dist = std::clamp(s->dist - static_cast<float>(yo * 0.5), 1.4f, 10.0f);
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
        glClearColor(0.035f, 0.020f, 0.030f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        const float az = glm::radians(st.yaw + st.timeAcc * 12.0f);
        const float el = glm::radians(st.pitch);
        const glm::vec3 target(0.0f, 0.0f, 0.12f);
        const glm::vec3 eye = target + glm::vec3(st.dist * std::cos(el) * std::cos(az), st.dist * std::cos(el) * std::sin(az), st.dist * std::sin(el));
        const glm::mat4 view = glm::lookAt(eye, target, glm::vec3(0.0f, 0.0f, 1.0f));
        const glm::mat4 proj = glm::perspective(glm::radians(42.0f), static_cast<float>(fbW) / std::max(fbH, 1), 0.1f, 30.0f);

        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glUseProgram(prog);
        glUniformMatrix4fv(glGetUniformLocation(prog, "uView"), 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(glGetUniformLocation(prog, "uProj"), 1, GL_FALSE, glm::value_ptr(proj));
        glUniform3fv(glGetUniformLocation(prog, "uCameraPos"), 1, glm::value_ptr(eye));
        glUniform1f(glGetUniformLocation(prog, "uBloom"), std::clamp(st.timeAcc / 5.5f, 0.0f, 1.0f));
        glUniform1f(glGetUniformLocation(prog, "uTime"), st.timeAcc);
        glBindVertexArray(vao);
        glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(idx.size()), GL_UNSIGNED_INT, nullptr);

        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        glUseProgram(progEmb);
        glUniformMatrix4fv(glGetUniformLocation(progEmb, "uView"), 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(glGetUniformLocation(progEmb, "uProj"), 1, GL_FALSE, glm::value_ptr(proj));
        glUniform1f(glGetUniformLocation(progEmb, "uTime"), st.timeAcc);
        glBindVertexArray(vaoEmb);
        glDrawArrays(GL_POINTS, 0, static_cast<GLsizei>(embers.size()));

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}
