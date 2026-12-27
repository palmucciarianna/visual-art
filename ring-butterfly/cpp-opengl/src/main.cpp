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
struct MorphVertex { glm::vec3 ringPos; glm::vec3 butterflyPos; glm::vec3 color; float size; float phase; };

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

struct AppState {
    float time = 0.0f, speed = 1.0f, yaw = -90.0f, pitch = 18.0f, dist = 4.2f;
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
    std::uniform_real_distribution<float> uFill(0.65f, 1.04f), uSz(4.5f, 11.5f), uPh(0.0f, 2.0f * kPi), uStar(-3.0f, 3.0f), uSSz(2.0f, 5.0f);
    std::normal_distribution<float> n03(0.0f, 0.03f), n035(0.0f, 0.035f);

    const int N = 4500;
    std::vector<MorphVertex> pts, stars;
    pts.reserve(N);
    for (int i = 0; i < N; ++i) {
        const float q = static_cast<float>(i) / static_cast<float>(N - 1);
        const float T = 12.0f * kPi * q;
        const float r = std::exp(std::cos(T)) - 2.0f * std::cos(4.0f * T) + std::pow(std::sin(T / 12.0f), 5.0f);
        const float fill = uFill(rng);
        const glm::vec3 bPos(r * std::sin(T) * 0.38f * fill, r * std::cos(T) * 0.38f * fill, n03(rng));
        const float A = 2.0f * kPi * static_cast<float>(i) / static_cast<float>(N);
        const float rr = ((i % 3 == 0) ? 0.88f : 1.24f) + n035(rng);
        const glm::vec3 rPos(rr * std::cos(A), rr * std::sin(A), n03(rng));
        const glm::vec3 col(0.18f + 0.82f * q, 0.88f - 0.52f * q, 1.00f - 0.08f * q);
        pts.push_back({rPos, bPos, col, uSz(rng), uPh(rng)});
    }
    for (int i = 0; i < 220; ++i) {
        const glm::vec3 sp(uStar(rng), uStar(rng), uStar(rng));
        stars.push_back({sp, sp, {0.72f, 0.87f, 1.0f}, uSSz(rng), uPh(rng)});
    }

    auto makeVao = [](const std::vector<MorphVertex>& v) {
        unsigned int vao, vbo;
        glGenVertexArrays(1, &vao); glGenBuffers(1, &vbo);
        glBindVertexArray(vao); glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(v.size() * sizeof(MorphVertex)), v.data(), GL_STATIC_DRAW);
        glEnableVertexAttribArray(0); glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(MorphVertex), reinterpret_cast<void*>(offsetof(MorphVertex, ringPos)));
        glEnableVertexAttribArray(1); glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(MorphVertex), reinterpret_cast<void*>(offsetof(MorphVertex, butterflyPos)));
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
        else if (k == GLFW_KEY_EQUAL || k == GLFW_KEY_KP_ADD || k == GLFW_KEY_W) s->dist = std::max(1.8f, s->dist - 0.4f);
        else if (k == GLFW_KEY_MINUS || k == GLFW_KEY_KP_SUBTRACT || k == GLFW_KEY_S) s->dist = std::min(12.0f, s->dist + 0.4f);
    });
    glfwSetMouseButtonCallback(window, [](GLFWwindow* w, int b, int a, int) {
        auto* s = static_cast<AppState*>(glfwGetWindowUserPointer(w));
        if (b == GLFW_MOUSE_BUTTON_LEFT) { s->dragging = (a == GLFW_PRESS); glfwGetCursorPos(w, &s->lx, &s->ly); }
    });
    glfwSetCursorPosCallback(window, [](GLFWwindow* w, double x, double y) {
        auto* s = static_cast<AppState*>(glfwGetWindowUserPointer(w));
        if (!s->dragging) return;
        s->yaw -= static_cast<float>((x - s->lx) * 0.35);
        s->pitch = std::clamp(s->pitch + static_cast<float>((y - s->ly) * 0.35), -75.0f, 75.0f);
        s->lx = x; s->ly = y;
    });
    glfwSetScrollCallback(window, [](GLFWwindow* w, double, double yo) {
        auto* s = static_cast<AppState*>(glfwGetWindowUserPointer(w));
        s->dist = std::clamp(s->dist - static_cast<float>(yo * 0.5), 1.8f, 12.0f);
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
        glClearColor(0.016f, 0.022f, 0.055f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        const float az = glm::radians(st.yaw), el = glm::radians(st.pitch);
        const glm::vec3 eye(st.dist * std::cos(el) * std::cos(az), st.dist * std::cos(el) * std::sin(az), st.dist * std::sin(el));
        const glm::mat4 view = glm::lookAt(eye, glm::vec3(0.0f), glm::vec3(0.0f, 0.0f, 1.0f));
        const glm::mat4 proj = glm::perspective(glm::radians(44.0f), static_cast<float>(fbW) / std::max(fbH, 1), 0.1f, 30.0f);

        const float p = std::fmod(st.time, 10.0f) / 10.0f;
        const float blend = (p < 0.5f) ? smoothstep((p - 0.12f) / 0.28f) : 1.0f - smoothstep((p - 0.62f) / 0.28f);

        glUseProgram(prog);
        glUniformMatrix4fv(glGetUniformLocation(prog, "uView"), 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(glGetUniformLocation(prog, "uProj"), 1, GL_FALSE, glm::value_ptr(proj));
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
