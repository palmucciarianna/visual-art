#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <random>
#include <sstream>
#include <string>
#include <vector>

namespace {

constexpr float kPi = 3.14159265f;

struct CrystalVertex {
    glm::vec3 pos;
    glm::vec3 normal;
    glm::vec3 color;
    float radial;
};

struct SimpleVertex {
    glm::vec3 pos;
    glm::vec3 color;
};

unsigned int loadProgram(const std::string& vPath, const std::string& fPath) {
    auto read = [](const std::string& p) {
        std::ifstream f(p);
        std::stringstream ss;
        ss << f.rdbuf();
        return ss.str();
    };
    auto compile = [](unsigned int type, const std::string& src) {
        unsigned int s = glCreateShader(type);
        const char* c = src.c_str();
        glShaderSource(s, 1, &c, nullptr);
        glCompileShader(s);
        return s;
    };
    unsigned int vs = compile(GL_VERTEX_SHADER, read(vPath));
    unsigned int fs = compile(GL_FRAGMENT_SHADER, read(fPath));
    unsigned int prog = glCreateProgram();
    glAttachShader(prog, vs);
    glAttachShader(prog, fs);
    glLinkProgram(prog);
    glDeleteShader(vs);
    glDeleteShader(fs);
    return prog;
}

struct AppState {
    float yaw = -35.0f;
    float pitch = 58.0f;
    float distance = 3.8f;
    float speed = 1.0f;
    float timeAcc = 0.0f;
    bool paused = false;
    bool dragging = false;
    double lastX = 0.0, lastY = 0.0;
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
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    unsigned int progCrys = loadProgram("shaders/crystal.vert", "shaders/crystal.frag");
    unsigned int progSimp = loadProgram("shaders/simple.vert", "shaders/simple.frag");

    // Crystal petals
    std::vector<CrystalVertex> pv;
    std::vector<unsigned int> pi;
    const int petalCount = 9, nu = 26;
    const glm::vec3 baseCol(0.72f, 0.93f, 1.00f), tipCol(0.92f, 0.98f, 1.00f);
    for (int k = 0; k < petalCount; ++k) {
        const float angle = static_cast<float>(k) * (2.0f * kPi / static_cast<float>(petalCount));
        const float ca = std::cos(angle), sa = std::sin(angle), nx = -sa, ny = ca;
        const unsigned int start = static_cast<unsigned int>(pv.size());
        for (int iu = 0; iu < nu; ++iu) {
            const float t = static_cast<float>(iu) / static_cast<float>(nu - 1);
            const float r = 0.08f + 1.42f * t;
            const float w = 0.28f * std::pow(std::sin(kPi * t), 0.72f);
            const float rz = 0.14f * std::sin(kPi * t) + 0.05f * static_cast<float>(k % 2);
            const glm::vec3 col = glm::mix(baseCol, tipCol, t);
            pv.push_back({{r * ca - w * nx, r * sa - w * ny, rz * 0.45f}, {-nx * 0.7f, -ny * 0.7f, 0.6f}, col, t});
            pv.push_back({{r * ca, r * sa, rz + 0.06f}, {0.0f, 0.0f, 1.0f}, col, t});
            pv.push_back({{r * ca + w * nx, r * sa + w * ny, rz * 0.45f}, {nx * 0.7f, ny * 0.7f, 0.6f}, col, t});
            pv.push_back({{r * ca, r * sa, rz * 0.15f}, {0.0f, 0.0f, -1.0f}, col, t});
        }
        for (int iu = 0; iu < nu - 1; ++iu) {
            const unsigned int a = start + static_cast<unsigned int>(iu * 4), b = a + 4;
            pi.insert(pi.end(), {a+0,a+1,b+0, b+0,a+1,b+1, a+1,a+2,b+1, b+1,a+2,b+2, a+2,a+3,b+2, b+2,a+3,b+3, a+3,a+0,b+3, b+3,a+0,b+0});
        }
    }

    // Core sphere
    std::vector<CrystalVertex> cv;
    std::vector<unsigned int> ci;
    const int stacks = 14, slices = 20;
    for (int i = 0; i <= stacks; ++i) {
        const float phi = kPi * static_cast<float>(i) / static_cast<float>(stacks);
        for (int j = 0; j <= slices; ++j) {
            const float th = 2.0f * kPi * static_cast<float>(j) / static_cast<float>(slices);
            const glm::vec3 n(std::sin(phi) * std::cos(th), std::sin(phi) * std::sin(th), std::cos(phi));
            cv.push_back({glm::vec3(0.0f, 0.0f, 0.08f) + 0.16f * n, n, {1.0f, 0.91f, 0.78f}, 0.0f});
        }
    }
    for (int i = 0; i < stacks; ++i) {
        for (int j = 0; j < slices; ++j) {
            const unsigned int a = static_cast<unsigned int>(i * (slices + 1) + j), b = a + static_cast<unsigned int>(slices + 1);
            ci.insert(ci.end(), {a, b, a + 1, b, b + 1, a + 1});
        }
    }

    // Cracks and stars
    std::mt19937 rng(12);
    std::uniform_real_distribution<float> u26(-2.6f, 2.6f), uLen(0.3f, 1.35f), uAng(0.0f, 2.0f * kPi), uStar(-3.2f, 3.2f), uZ(0.05f, 2.2f);
    std::normal_distribution<float> wob(0.0f, 0.025f);
    std::vector<SimpleVertex> cracks, stars;
    for (int c = 0; c < 38; ++c) {
        const float cx = u26(rng), cy = u26(rng), len = uLen(rng), a = uAng(rng);
        float wAcc = 0.0f;
        glm::vec3 prev(cx, cy, -0.02f);
        for (int s = 1; s < 9; ++s) {
            const float t = static_cast<float>(s) / 8.0f;
            wAcc += wob(rng);
            glm::vec3 cur(cx + len * t * std::cos(a) + wAcc, cy + len * t * std::sin(a), -0.02f);
            cracks.push_back({prev, {0.32f, 0.48f, 0.57f}});
            cracks.push_back({cur, {0.32f, 0.48f, 0.57f}});
            prev = cur;
        }
    }
    for (int s = 0; s < 140; ++s) stars.push_back({{uStar(rng), uStar(rng), uZ(rng)}, {0.85f, 0.96f, 1.0f}});

    auto makeCrysVAO = [](const std::vector<CrystalVertex>& v, const std::vector<unsigned int>& idx) {
        unsigned int vao, vbo, ebo;
        glGenVertexArrays(1, &vao); glGenBuffers(1, &vbo); glGenBuffers(1, &ebo);
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(v.size() * sizeof(CrystalVertex)), v.data(), GL_STATIC_DRAW);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, static_cast<GLsizeiptr>(idx.size() * sizeof(unsigned int)), idx.data(), GL_STATIC_DRAW);
        glEnableVertexAttribArray(0); glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(CrystalVertex), reinterpret_cast<void*>(offsetof(CrystalVertex, pos)));
        glEnableVertexAttribArray(1); glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(CrystalVertex), reinterpret_cast<void*>(offsetof(CrystalVertex, normal)));
        glEnableVertexAttribArray(2); glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(CrystalVertex), reinterpret_cast<void*>(offsetof(CrystalVertex, color)));
        glEnableVertexAttribArray(3); glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, sizeof(CrystalVertex), reinterpret_cast<void*>(offsetof(CrystalVertex, radial)));
        return vao;
    };
    auto makeSimpVAO = [](const std::vector<SimpleVertex>& v) {
        unsigned int vao, vbo;
        glGenVertexArrays(1, &vao); glGenBuffers(1, &vbo);
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(v.size() * sizeof(SimpleVertex)), v.data(), GL_STATIC_DRAW);
        glEnableVertexAttribArray(0); glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(SimpleVertex), reinterpret_cast<void*>(offsetof(SimpleVertex, pos)));
        glEnableVertexAttribArray(1); glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(SimpleVertex), reinterpret_cast<void*>(offsetof(SimpleVertex, color)));
        return vao;
    };

    unsigned int vaoPetals = makeCrysVAO(pv, pi);
    unsigned int vaoCore = makeCrysVAO(cv, ci);
    unsigned int vaoCracks = makeSimpVAO(cracks);
    unsigned int vaoStars = makeSimpVAO(stars);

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
        else if (k == GLFW_KEY_EQUAL || k == GLFW_KEY_KP_ADD || k == GLFW_KEY_W) s->distance = std::max(1.5f, s->distance - 0.4f);
        else if (k == GLFW_KEY_MINUS || k == GLFW_KEY_KP_SUBTRACT || k == GLFW_KEY_S) s->distance = std::min(12.0f, s->distance + 0.4f);
    });
    glfwSetMouseButtonCallback(window, [](GLFWwindow* w, int b, int a, int) {
        auto* s = static_cast<AppState*>(glfwGetWindowUserPointer(w));
        if (b == GLFW_MOUSE_BUTTON_LEFT) { s->dragging = (a == GLFW_PRESS); glfwGetCursorPos(w, &s->lastX, &s->lastY); }
    });
    glfwSetCursorPosCallback(window, [](GLFWwindow* w, double x, double y) {
        auto* s = static_cast<AppState*>(glfwGetWindowUserPointer(w));
        if (!s->dragging) return;
        s->yaw -= static_cast<float>((x - s->lastX) * 0.35);
        s->pitch = std::clamp(s->pitch + static_cast<float>((y - s->lastY) * 0.35), 10.0f, 88.0f);
        s->lastX = x; s->lastY = y;
    });
    glfwSetScrollCallback(window, [](GLFWwindow* w, double, double yo) {
        auto* s = static_cast<AppState*>(glfwGetWindowUserPointer(w));
        s->distance = std::clamp(s->distance - static_cast<float>(yo * 0.6), 1.5f, 12.0f);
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
        glClearColor(0.027f, 0.075f, 0.129f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        const float az = glm::radians(st.yaw + st.timeAcc * 6.0f);
        const float el = glm::radians(st.pitch);
        const glm::vec3 target(0.0f, 0.0f, 0.05f);
        const glm::vec3 eye = target + glm::vec3(st.distance * std::cos(el) * std::cos(az), st.distance * std::cos(el) * std::sin(az), st.distance * std::sin(el));
        const glm::mat4 view = glm::lookAt(eye, target, glm::vec3(0.0f, 0.0f, 1.0f));
        const glm::mat4 proj = glm::perspective(glm::radians(45.0f), static_cast<float>(fbW) / std::max(fbH, 1), 0.1f, 40.0f);

        glUseProgram(progSimp);
        glUniformMatrix4fv(glGetUniformLocation(progSimp, "uView"), 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(glGetUniformLocation(progSimp, "uProj"), 1, GL_FALSE, glm::value_ptr(proj));
        glUniform1f(glGetUniformLocation(progSimp, "uPointSize"), 3.5f);
        glUniform1f(glGetUniformLocation(progSimp, "uAlpha"), 0.28f);
        glBindVertexArray(vaoCracks); glDrawArrays(GL_LINES, 0, static_cast<GLsizei>(cracks.size()));
        glUniform1f(glGetUniformLocation(progSimp, "uAlpha"), 0.65f);
        glBindVertexArray(vaoStars); glDrawArrays(GL_POINTS, 0, static_cast<GLsizei>(stars.size()));

        const float grow = std::clamp(std::fmod(st.timeAcc, 8.0f) / 3.6f, 0.0f, 1.0f);
        const float pulse = 1.0f + 0.04f * std::sin(st.timeAcc * 3.0f);
        glUseProgram(progCrys);
        glUniformMatrix4fv(glGetUniformLocation(progCrys, "uView"), 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(glGetUniformLocation(progCrys, "uProj"), 1, GL_FALSE, glm::value_ptr(proj));
        glUniform3fv(glGetUniformLocation(progCrys, "uCameraPos"), 1, glm::value_ptr(eye));
        glUniform1f(glGetUniformLocation(progCrys, "uGrow"), grow);
        glUniform1f(glGetUniformLocation(progCrys, "uPulse"), pulse);
        glUniform1f(glGetUniformLocation(progCrys, "uIsCore"), 0.0f);
        glBindVertexArray(vaoPetals); glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(pi.size()), GL_UNSIGNED_INT, nullptr);
        glUniform1f(glGetUniformLocation(progCrys, "uIsCore"), 1.0f);
        glBindVertexArray(vaoCore); glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(ci.size()), GL_UNSIGNED_INT, nullptr);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}
