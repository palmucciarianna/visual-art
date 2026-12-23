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
struct MorphVertex { glm::vec2 ringPos; glm::vec2 butterflyPos; glm::vec3 color; float size; float phase; };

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

float smoothstep(float x) {
    const float t = std::clamp(x, 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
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

    GLFWwindow* window = glfwCreateWindow(960, 960, "Ring / Butterfly — OpenGL 4.1", nullptr, nullptr);
    if (!window) { glfwTerminate(); return 1; }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);
    if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress))) return 1;

    glEnable(GL_BLEND);
    glEnable(GL_PROGRAM_POINT_SIZE);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);

    unsigned int prog = loadProgram("shaders/morph.vert", "shaders/morph.frag");

    std::mt19937 rng(4);
    std::uniform_real_distribution<float> uSz(5.0f, 13.0f), uPh(0.0f, 2.0f * kPi), uStar(-1.7f, 1.7f), uSSz(2.0f, 5.0f);

    const int N = 1600;
    std::vector<MorphVertex> pts, stars;
    pts.reserve(N);
    for (int i = 0; i < N; ++i) {
        const float q = static_cast<float>(i) / static_cast<float>(N - 1);
        const float T = 12.0f * kPi * q;
        const float r = std::exp(std::cos(T)) - 2.0f * std::cos(4.0f * T) + std::pow(std::sin(T / 12.0f), 5.0f);
        const glm::vec2 bPos(r * std::cos(T) * 0.36f, r * std::sin(T) * 0.36f);
        const float A = 2.0f * kPi * static_cast<float>(i) / static_cast<float>(N);
        const glm::vec2 rPos(1.15f * std::cos(A), 1.15f * std::sin(A));
        const glm::vec3 col(0.20f + 0.80f * q, 0.92f - 0.55f * q, 1.00f - 0.10f * q);
        pts.push_back({rPos, bPos, col, uSz(rng), uPh(rng)});
    }
    for (int i = 0; i < 140; ++i) {
        const glm::vec2 sp(uStar(rng), uStar(rng));
        stars.push_back({sp, sp, {0.72f, 0.87f, 1.0f}, uSSz(rng), uPh(rng)});
    }

    auto makeVao = [](const std::vector<MorphVertex>& v) {
        unsigned int vao, vbo;
        glGenVertexArrays(1, &vao); glGenBuffers(1, &vbo);
        glBindVertexArray(vao); glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(v.size() * sizeof(MorphVertex)), v.data(), GL_STATIC_DRAW);
        glEnableVertexAttribArray(0); glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(MorphVertex), reinterpret_cast<void*>(offsetof(MorphVertex, ringPos)));
        glEnableVertexAttribArray(1); glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(MorphVertex), reinterpret_cast<void*>(offsetof(MorphVertex, butterflyPos)));
        glEnableVertexAttribArray(2); glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(MorphVertex), reinterpret_cast<void*>(offsetof(MorphVertex, color)));
        glEnableVertexAttribArray(3); glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, sizeof(MorphVertex), reinterpret_cast<void*>(offsetof(MorphVertex, size)));
        glEnableVertexAttribArray(4); glVertexAttribPointer(4, 1, GL_FLOAT, GL_FALSE, sizeof(MorphVertex), reinterpret_cast<void*>(offsetof(MorphVertex, phase)));
        return vao;
    };
    unsigned int vaoPts = makeVao(pts), vaoStars = makeVao(stars);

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
        glClearColor(0.020f, 0.027f, 0.067f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        const float p = std::fmod(st.time, 10.0f) / 10.0f;
        const float blend = (p < 0.5f) ? smoothstep((p - 0.12f) / 0.28f) : 1.0f - smoothstep((p - 0.62f) / 0.28f);

        glUseProgram(prog);
        glUniform1f(glGetUniformLocation(prog, "uTime"), st.time);
        glUniform1f(glGetUniformLocation(prog, "uBlend"), 0.0f);
        glBindVertexArray(vaoStars); glDrawArrays(GL_POINTS, 0, static_cast<GLsizei>(stars.size()));
        glUniform1f(glGetUniformLocation(prog, "uBlend"), blend);
        glBindVertexArray(vaoPts); glDrawArrays(GL_POINTS, 0, static_cast<GLsizei>(pts.size()));

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}
