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
struct GardenVertex { glm::vec3 pos; glm::vec3 color; float sway; };
struct FireflyVertex { glm::vec3 pos; float size; float phase; };

float terrainHeight(float x, float y) {
    return 0.45f * std::sin(x * 0.42f) * std::cos(y * 0.42f) + 0.18f * std::sin(x * 0.9f + y * 0.7f);
}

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
    float time = 0.0f, yaw = 90.0f, pitch = -6.0f;
    glm::vec3 pos{0.0f, -4.2f, 1.35f};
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

    GLFWwindow* window = glfwCreateWindow(1100, 720, "Her Garden 3D — OpenGL 4.1 (WASD + Mouse)", nullptr, nullptr);
    if (!window) { glfwTerminate(); return 1; }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);
    if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress))) return 1;

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glEnable(GL_PROGRAM_POINT_SIZE);

    unsigned int progG = loadProgram("shaders/garden.vert", "shaders/garden.frag");
    unsigned int progF = loadProgram("shaders/firefly.vert", "shaders/firefly.frag");

    std::vector<GardenVertex> hills, flowers;
    const int nGrid = 56;
    for (int i = 0; i < nGrid - 1; ++i) {
        for (int j = 0; j < nGrid - 1; ++j) {
            const float x0 = -10.0f + 20.0f * static_cast<float>(i) / (nGrid - 1);
            const float x1 = -10.0f + 20.0f * static_cast<float>(i + 1) / (nGrid - 1);
            const float y0 = -10.0f + 20.0f * static_cast<float>(j) / (nGrid - 1);
            const float y1 = -10.0f + 20.0f * static_cast<float>(j + 1) / (nGrid - 1);
            const float z00 = terrainHeight(x0, y0), z10 = terrainHeight(x1, y0), z01 = terrainHeight(x0, y1), z11 = terrainHeight(x1, y1);
            const float sh = 0.75f + 0.25f * (z00 + 0.6f);
            const glm::vec3 col(0.06f * sh, 0.20f * sh, 0.14f * sh);
            hills.push_back({{x0, y0, z00}, col, 0.0f}); hills.push_back({{x1, y0, z10}, col, 0.0f}); hills.push_back({{x1, y1, z11}, col, 0.0f});
            hills.push_back({{x0, y0, z00}, col, 0.0f}); hills.push_back({{x1, y1, z11}, col, 0.0f}); hills.push_back({{x0, y1, z01}, col, 0.0f});
        }
    }

    std::mt19937 rng(22);
    std::uniform_real_distribution<float> u01(0.0f, 1.0f), uAng(0.0f, 2.0f * kPi);
    for (int i = 0; i < 900; ++i) {
        const float gx = -8.5f + 17.0f * u01(rng), gy = -8.5f + 17.0f * u01(rng), gz = terrainHeight(gx, gy);
        const float gh = 0.18f + 0.24f * u01(rng), a = kPi * u01(rng);
        const float dx = 0.025f * std::cos(a), dy = 0.025f * std::sin(a);
        flowers.push_back({{gx - dx, gy - dy, gz}, {0.10f, 0.34f, 0.18f}, 0.0f});
        flowers.push_back({{gx + dx, gy + dy, gz}, {0.10f, 0.34f, 0.18f}, 0.0f});
        flowers.push_back({{gx, gy, gz + gh}, {0.24f, 0.56f, 0.30f}, 1.0f});
    }

    const glm::vec3 pal[5] = {{1.00f,0.44f,0.62f},{0.98f,0.74f,0.84f},{0.98f,0.86f,0.42f},{0.76f,0.64f,1.00f},{1.00f,0.98f,0.96f}};
    for (int i = 0; i < 400; ++i) {
        const float px = -8.2f + 16.4f * u01(rng), py = -8.2f + 16.4f * u01(rng), pz = terrainHeight(px, py);
        const float h = 0.32f + 0.46f * u01(rng), r = 0.09f + 0.07f * u01(rng);
        const glm::vec3 col = pal[i % 5];
        flowers.push_back({{px - 0.022f, py, pz}, {0.18f, 0.46f, 0.24f}, 0.0f});
        flowers.push_back({{px + 0.022f, py, pz}, {0.18f, 0.46f, 0.24f}, 0.0f});
        flowers.push_back({{px, py, pz + h}, {0.28f, 0.62f, 0.34f}, 1.0f});
        const float tz = pz + h;
        for (int k = 0; k < 6; ++k) {
            const float a0 = static_cast<float>(k) * (2.0f * kPi / 6.0f), a1 = a0 + (2.0f * kPi / 6.0f) * 0.72f;
            flowers.push_back({{px, py, tz}, col, 1.0f});
            flowers.push_back({{px + r * std::cos(a0), py + r * std::sin(a0), tz + 0.03f}, col, 1.0f});
            flowers.push_back({{px + r * std::cos(a1), py + r * std::sin(a1), tz + 0.03f}, col, 1.0f});
        }
        const float rc = r * 0.35f;
        for (int k = 0; k < 5; ++k) {
            const float a0 = static_cast<float>(k) * (2.0f * kPi / 5.0f), a1 = static_cast<float>(k + 1) * (2.0f * kPi / 5.0f);
            flowers.push_back({{px, py, tz + 0.035f}, {1.0f, 0.88f, 0.38f}, 1.0f});
            flowers.push_back({{px + rc * std::cos(a0), py + rc * std::sin(a0), tz + 0.04f}, {1.0f, 0.88f, 0.38f}, 1.0f});
            flowers.push_back({{px + rc * std::cos(a1), py + rc * std::sin(a1), tz + 0.04f}, {1.0f, 0.88f, 0.38f}, 1.0f});
        }
    }

    std::vector<FireflyVertex> flies, stars;
    for (int i = 0; i < 140; ++i) {
        const float fx = -8.0f + 16.0f * u01(rng), fy = -8.0f + 16.0f * u01(rng);
        flies.push_back({{fx, fy, terrainHeight(fx, fy) + 0.35f + 1.85f * u01(rng)}, 9.0f + 11.0f * u01(rng), uAng(rng)});
    }
    for (int i = 0; i < 300; ++i) {
        const float a = uAng(rng), el = 0.08f + (kPi * 0.40f) * u01(rng), rad = 26.0f;
        stars.push_back({{rad * std::cos(el) * std::cos(a), rad * std::cos(el) * std::sin(a), rad * std::sin(el)}, 2.5f + 3.0f * u01(rng), uAng(rng)});
    }

    auto makeGVao = [](const std::vector<GardenVertex>& v) {
        unsigned int vao, vbo;
        glGenVertexArrays(1, &vao); glGenBuffers(1, &vbo);
        glBindVertexArray(vao); glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(v.size() * sizeof(GardenVertex)), v.data(), GL_STATIC_DRAW);
        glEnableVertexAttribArray(0); glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(GardenVertex), reinterpret_cast<void*>(offsetof(GardenVertex, pos)));
        glEnableVertexAttribArray(1); glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(GardenVertex), reinterpret_cast<void*>(offsetof(GardenVertex, color)));
        glEnableVertexAttribArray(2); glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, sizeof(GardenVertex), reinterpret_cast<void*>(offsetof(GardenVertex, sway)));
        return vao;
    };
    auto makeFVao = [](const std::vector<FireflyVertex>& v) {
        unsigned int vao, vbo;
        glGenVertexArrays(1, &vao); glGenBuffers(1, &vbo);
        glBindVertexArray(vao); glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(v.size() * sizeof(FireflyVertex)), v.data(), GL_STATIC_DRAW);
        glEnableVertexAttribArray(0); glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(FireflyVertex), reinterpret_cast<void*>(offsetof(FireflyVertex, pos)));
        glEnableVertexAttribArray(1); glVertexAttribPointer(1, 1, GL_FLOAT, GL_FALSE, sizeof(FireflyVertex), reinterpret_cast<void*>(offsetof(FireflyVertex, size)));
        glEnableVertexAttribArray(2); glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, sizeof(FireflyVertex), reinterpret_cast<void*>(offsetof(FireflyVertex, phase)));
        return vao;
    };
    unsigned int vaoH = makeGVao(hills), vaoFl = makeGVao(flowers), vaoFf = makeFVao(flies), vaoSt = makeFVao(stars);

    AppState st;
    glfwSetWindowUserPointer(window, &st);
    glfwSetKeyCallback(window, [](GLFWwindow* w, int k, int, int act, int) {
        if (act != GLFW_PRESS) return;
        auto* s = static_cast<AppState*>(glfwGetWindowUserPointer(w));
        if (k == GLFW_KEY_ESCAPE) glfwSetWindowShouldClose(w, GLFW_TRUE);
        else if (k == GLFW_KEY_SPACE) s->paused = !s->paused;
        else if (k == GLFW_KEY_R) { s->pos = {0.0f, -4.2f, 1.35f}; s->yaw = 90.0f; s->pitch = -6.0f; }
    });
    glfwSetMouseButtonCallback(window, [](GLFWwindow* w, int b, int a, int) {
        auto* s = static_cast<AppState*>(glfwGetWindowUserPointer(w));
        if (b == GLFW_MOUSE_BUTTON_LEFT) { s->dragging = (a == GLFW_PRESS); glfwGetCursorPos(w, &s->lx, &s->ly); }
    });
    glfwSetCursorPosCallback(window, [](GLFWwindow* w, double x, double y) {
        auto* s = static_cast<AppState*>(glfwGetWindowUserPointer(w));
        if (!s->dragging) return;
        s->yaw -= static_cast<float>((x - s->lx) * 0.25);
        s->pitch = std::clamp(s->pitch - static_cast<float>((y - s->ly) * 0.25), -75.0f, 75.0f);
        s->lx = x; s->ly = y;
    });
    glfwSetScrollCallback(window, [](GLFWwindow* w, double, double yo) {
        auto* s = static_cast<AppState*>(glfwGetWindowUserPointer(w));
        const float yr = glm::radians(s->yaw);
        s->pos += glm::vec3(std::cos(yr), std::sin(yr), 0.0f) * static_cast<float>(yo * 0.45);
    });

    double lastT = glfwGetTime();
    while (!glfwWindowShouldClose(window)) {
        const double now = glfwGetTime();
        const float dt = std::min(static_cast<float>(now - lastT), 0.05f);
        lastT = now;
        if (!st.paused) st.time += dt;

        const float yr = glm::radians(st.yaw), pr = glm::radians(st.pitch);
        const glm::vec3 fwd(std::cos(pr) * std::cos(yr), std::cos(pr) * std::sin(yr), std::sin(pr));
        const glm::vec3 right = glm::normalize(glm::cross(fwd, glm::vec3(0.0f, 0.0f, 1.0f)));
        const float mv = 3.2f * dt;
        if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS) st.pos += fwd * mv;
        if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS) st.pos -= fwd * mv;
        if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS) st.pos += right * mv;
        if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS) st.pos -= right * mv;
        if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS) st.pos.z += mv;
        if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS) st.pos.z = std::max(0.35f, st.pos.z - mv);

        int fbW = 0, fbH = 0;
        glfwGetFramebufferSize(window, &fbW, &fbH);
        glViewport(0, 0, fbW, fbH);
        const float daylight = (std::cos(2.0f * kPi * (st.time / 18.0f)) + 1.0f) * 0.5f;
        glClearColor(0.020f + 0.18f * daylight, 0.032f + 0.36f * daylight, 0.10f + 0.44f * daylight, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        const glm::mat4 view = glm::lookAt(st.pos, st.pos + fwd, glm::vec3(0.0f, 0.0f, 1.0f));
        const glm::mat4 proj = glm::perspective(glm::radians(50.0f), static_cast<float>(fbW) / std::max(fbH, 1), 0.1f, 60.0f);

        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        glUseProgram(progF);
        glUniformMatrix4fv(glGetUniformLocation(progF, "uView"), 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(glGetUniformLocation(progF, "uProj"), 1, GL_FALSE, glm::value_ptr(proj));
        glUniform1f(glGetUniformLocation(progF, "uTime"), st.time * 0.4f);
        glUniform1f(glGetUniformLocation(progF, "uNight"), std::max(0.0f, 1.0f - daylight * 1.3f));
        glBindVertexArray(vaoSt); glDrawArrays(GL_POINTS, 0, static_cast<GLsizei>(stars.size()));

        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glUseProgram(progG);
        glUniformMatrix4fv(glGetUniformLocation(progG, "uView"), 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(glGetUniformLocation(progG, "uProj"), 1, GL_FALSE, glm::value_ptr(proj));
        glUniform1f(glGetUniformLocation(progG, "uTime"), st.time);
        glBindVertexArray(vaoH); glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(hills.size()));
        glBindVertexArray(vaoFl); glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(flowers.size()));

        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        glUseProgram(progF);
        glUniform1f(glGetUniformLocation(progF, "uTime"), st.time);
        glUniform1f(glGetUniformLocation(progF, "uNight"), 1.0f - daylight * 0.80f);
        glBindVertexArray(vaoFf); glDrawArrays(GL_POINTS, 0, static_cast<GLsizei>(flies.size()));

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}
