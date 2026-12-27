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
struct GardenVertex { glm::vec2 pos; glm::vec3 color; float sway; };
struct FireflyVertex { glm::vec2 pos; float size; float phase; };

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

struct AppState { float time = 0.0f, speed = 1.0f; bool paused = false; };

}  // namespace

int main() {
    if (!glfwInit()) return 1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    GLFWwindow* window = glfwCreateWindow(1100, 680, "Her Garden — OpenGL 4.1", nullptr, nullptr);
    if (!window) { glfwTerminate(); return 1; }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);
    if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress))) return 1;

    glEnable(GL_BLEND);
    glEnable(GL_PROGRAM_POINT_SIZE);

    unsigned int progG = loadProgram("shaders/garden.vert", "shaders/garden.frag");
    unsigned int progF = loadProgram("shaders/firefly.vert", "shaders/firefly.frag");

    std::vector<GardenVertex> hills, flowers;
    const struct { float base, amp, phase; glm::vec3 col; } layers[4] = {
        {0.32f, 0.08f, 0.5f, {0.16f, 0.30f, 0.32f}},
        {0.24f, 0.07f, 1.8f, {0.12f, 0.26f, 0.26f}},
        {0.17f, 0.05f, 3.2f, {0.08f, 0.20f, 0.21f}},
        {0.10f, 0.04f, 4.6f, {0.05f, 0.14f, 0.17f}},
    };
    const int nSeg = 200;
    for (const auto& l : layers) {
        for (int i = 0; i < nSeg - 1; ++i) {
            const float x0 = static_cast<float>(i) / (nSeg - 1), x1 = static_cast<float>(i + 1) / (nSeg - 1);
            const float y0 = l.base + l.amp * std::sin(2.0f * kPi * x0 * 1.3f + l.phase) + 0.025f * std::sin(2.0f * kPi * x0 * 3.0f + l.phase);
            const float y1 = l.base + l.amp * std::sin(2.0f * kPi * x1 * 1.3f + l.phase) + 0.025f * std::sin(2.0f * kPi * x1 * 3.0f + l.phase);
            hills.push_back({{x0, 0.0f}, l.col, 0.0f}); hills.push_back({{x1, 0.0f}, l.col, 0.0f}); hills.push_back({{x1, y1}, l.col, 0.0f});
            hills.push_back({{x0, 0.0f}, l.col, 0.0f}); hills.push_back({{x1, y1}, l.col, 0.0f}); hills.push_back({{x0, y0}, l.col, 0.0f});
        }
    }

    std::mt19937 rng(22);
    std::uniform_real_distribution<float> u01(0.0f, 1.0f), uY(0.03f, 0.35f), uH(0.05f, 0.20f), uSz(10.0f, 22.0f), uPh(0.0f, 2.0f * kPi);
    const glm::vec3 grassCol(0.16f, 0.42f, 0.26f), grassTip(0.26f, 0.58f, 0.34f);
    for (int i = 0; i < 360; ++i) {
        const float gx = u01(rng), gy = 0.28f * u01(rng), gh = 0.03f + 0.06f * u01(rng), gw = 0.0020f;
        flowers.push_back({{gx - gw, gy}, grassCol, 0.0f});
        flowers.push_back({{gx + gw, gy}, grassCol, 0.0f});
        flowers.push_back({{gx + (u01(rng) - 0.5f) * 0.012f, gy + gh}, grassTip, 1.0f});
    }

    const glm::vec3 stemCol(0.24f, 0.52f, 0.32f);
    const glm::vec3 pal[5] = {{1.00f,0.44f,0.62f},{0.98f,0.74f,0.84f},{0.98f,0.86f,0.42f},{0.76f,0.64f,1.00f},{1.00f,0.98f,0.96f}};
    for (int i = 0; i < 280; ++i) {
        const float px = 0.015f + 0.97f * u01(rng), py = uY(rng), h = uH(rng), w = 0.0020f;
        const glm::vec3 col = pal[i % 5];
        flowers.push_back({{px - w, py}, stemCol, 0.0f}); flowers.push_back({{px + w, py}, stemCol, 0.0f}); flowers.push_back({{px + w, py + h}, stemCol, 1.0f});
        flowers.push_back({{px - w, py}, stemCol, 0.0f}); flowers.push_back({{px + w, py + h}, stemCol, 1.0f}); flowers.push_back({{px - w, py + h}, stemCol, 1.0f});
        const float ty = py + h, depthScale = 0.65f + 0.55f * (1.0f - py / 0.36f), r = 0.013f * depthScale;
        for (int k = 0; k < 6; ++k) {
            const float a0 = static_cast<float>(k) * (2.0f * kPi / 6.0f), a1 = a0 + (2.0f * kPi / 6.0f) * 0.72f;
            flowers.push_back({{px, ty}, col, 1.0f});
            flowers.push_back({{px + r * std::cos(a0), ty + r * 1.45f * std::sin(a0)}, col, 1.0f});
            flowers.push_back({{px + r * std::cos(a1), ty + r * 1.45f * std::sin(a1)}, col, 1.0f});
        }
        const float rc = r * 0.38f;
        for (int k = 0; k < 5; ++k) {
            const float a0 = static_cast<float>(k) * (2.0f * kPi / 5.0f), a1 = static_cast<float>(k + 1) * (2.0f * kPi / 5.0f);
            flowers.push_back({{px, ty}, {1.0f, 0.88f, 0.38f}, 1.0f});
            flowers.push_back({{px + rc * std::cos(a0), ty + rc * 1.45f * std::sin(a0)}, {1.0f, 0.88f, 0.38f}, 1.0f});
            flowers.push_back({{px + rc * std::cos(a1), ty + rc * 1.45f * std::sin(a1)}, {1.0f, 0.88f, 0.38f}, 1.0f});
        }
    }

    std::vector<FireflyVertex> flies, stars;
    for (int i = 0; i < 75; ++i) flies.push_back({{0.03f + 0.94f * u01(rng), 0.10f + 0.76f * u01(rng)}, uSz(rng), uPh(rng)});
    for (int i = 0; i < 160; ++i) stars.push_back({{u01(rng), 0.35f + 0.63f * u01(rng)}, 2.5f + 3.0f * u01(rng), uPh(rng)});

    auto makeGVao = [](const std::vector<GardenVertex>& v) {
        unsigned int vao, vbo;
        glGenVertexArrays(1, &vao); glGenBuffers(1, &vbo);
        glBindVertexArray(vao); glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(v.size() * sizeof(GardenVertex)), v.data(), GL_STATIC_DRAW);
        glEnableVertexAttribArray(0); glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(GardenVertex), reinterpret_cast<void*>(offsetof(GardenVertex, pos)));
        glEnableVertexAttribArray(1); glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(GardenVertex), reinterpret_cast<void*>(offsetof(GardenVertex, color)));
        glEnableVertexAttribArray(2); glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, sizeof(GardenVertex), reinterpret_cast<void*>(offsetof(GardenVertex, sway)));
        return vao;
    };
    auto makeFVao = [](const std::vector<FireflyVertex>& v) {
        unsigned int vao, vbo;
        glGenVertexArrays(1, &vao); glGenBuffers(1, &vbo);
        glBindVertexArray(vao); glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(v.size() * sizeof(FireflyVertex)), v.data(), GL_STATIC_DRAW);
        glEnableVertexAttribArray(0); glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(FireflyVertex), reinterpret_cast<void*>(offsetof(FireflyVertex, pos)));
        glEnableVertexAttribArray(1); glVertexAttribPointer(1, 1, GL_FLOAT, GL_FALSE, sizeof(FireflyVertex), reinterpret_cast<void*>(offsetof(FireflyVertex, size)));
        glEnableVertexAttribArray(2); glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, sizeof(FireflyVertex), reinterpret_cast<void*>(offsetof(FireflyVertex, phase)));
        return vao;
    };
    unsigned int vaoH = makeGVao(hills), vaoFl = makeGVao(flowers), vaoFf = makeFVao(flies), vaoSt = makeFVao(stars);

    AppState st;
    glfwSetWindowUserPointer(window, &st);
    glfwSetKeyCallback(window, [](GLFWwindow* w, int k, int, int act, int) {
        if (act != GLFW_PRESS && act != GLFW_REPEAT) return;
        auto* s = static_cast<AppState*>(glfwGetWindowUserPointer(w));
        if (k == GLFW_KEY_ESCAPE) glfwSetWindowShouldClose(w, GLFW_TRUE);
        else if (k == GLFW_KEY_SPACE && act == GLFW_PRESS) s->paused = !s->paused;
        else if (k == GLFW_KEY_R && act == GLFW_PRESS) s->time = 0.0f;
        else if (k == GLFW_KEY_UP || k == GLFW_KEY_RIGHT) s->speed = std::min(4.0f, s->speed + 0.2f);
        else if (k == GLFW_KEY_DOWN || k == GLFW_KEY_LEFT) s->speed = std::max(0.2f, s->speed - 0.2f);
    });

    double lastT = glfwGetTime();
    while (!glfwWindowShouldClose(window)) {
        const double now = glfwGetTime();
        const float dt = static_cast<float>(now - lastT);
        lastT = now;
        if (!st.paused) st.time += dt * st.speed;

        int fbW = 0, fbH = 0;
        glfwGetFramebufferSize(window, &fbW, &fbH);
        glViewport(0, 0, fbW, fbH);
        const float daylight = (std::cos(2.0f * kPi * (st.time / 16.0f)) + 1.0f) * 0.5f;
        glClearColor(0.020f + 0.18f * daylight, 0.032f + 0.36f * daylight, 0.10f + 0.44f * daylight, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        glUseProgram(progF);
        glUniform1f(glGetUniformLocation(progF, "uTime"), st.time * 0.4f);
        glUniform1f(glGetUniformLocation(progF, "uNight"), std::max(0.0f, 1.0f - daylight * 1.3f));
        glBindVertexArray(vaoSt); glDrawArrays(GL_POINTS, 0, static_cast<GLsizei>(stars.size()));

        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glUseProgram(progG);
        glUniform1f(glGetUniformLocation(progG, "uTime"), st.time);
        glBindVertexArray(vaoH); glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(hills.size()));
        glBindVertexArray(vaoFl); glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(flowers.size()));

        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        glUseProgram(progF);
        glUniform1f(glGetUniformLocation(progF, "uTime"), st.time);
        glUniform1f(glGetUniformLocation(progF, "uNight"), 1.0f - daylight * 0.85f);
        glBindVertexArray(vaoFf); glDrawArrays(GL_POINTS, 0, static_cast<GLsizei>(flies.size()));

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}
