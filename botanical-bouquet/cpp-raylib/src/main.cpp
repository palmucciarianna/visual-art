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
struct BotPoint { glm::vec3 pos; glm::vec3 col; float size; float birth; float kind; float phase; };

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
    float yaw = -45.0f, pitch = 18.0f, dist = 4.8f, speed = 1.0f, timeAcc = 0.0f;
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

    GLFWwindow* window = glfwCreateWindow(960, 1080, "The Digital Bouquet — OpenGL 4.1", nullptr, nullptr);
    if (!window) { glfwTerminate(); return 1; }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);
    if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress))) return 1;

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glEnable(GL_PROGRAM_POINT_SIZE);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    unsigned int prog = loadProgram("shaders/botanical.vert", "shaders/botanical.frag");

    std::mt19937 rng(42);
    std::uniform_real_distribution<float> u01(0.0f, 1.0f), uAng(0.0f, 2.0f * kPi);
    std::normal_distribution<float> n01(0.0f, 0.018f);

    std::vector<BotPoint> pts;
    pts.reserve(30000);

    // 1. Soil bed
    for (int i = 0; i < 4200; ++i) {
        const float r = 1.85f * std::sqrt(u01(rng)), a = uAng(rng);
        const float x = r * std::cos(a), y = r * std::sin(a);
        const float z = 0.04f * std::sin(x * 3.0f) * std::cos(y * 3.0f) + n01(rng);
        const float sh = 0.18f + 0.26f * u01(rng);
        pts.push_back({{x, y, z}, {sh * 0.72f, sh * 0.48f, sh * 0.36f}, 2.5f + 2.3f * u01(rng), 0.0f, 0.0f, 0.0f});
    }

    const glm::vec3 roseDark[3] = {{0.52f, 0.05f, 0.16f}, {0.62f, 0.22f, 0.36f}, {0.74f, 0.62f, 0.64f}};
    const glm::vec3 roseLight[3] = {{0.92f, 0.24f, 0.40f}, {1.00f, 0.68f, 0.79f}, {0.99f, 0.94f, 0.93f}};
    const float golden = 2.39996323f;
    const int stemCount = 15;

    for (int idx = 0; idx < stemCount; ++idx) {
        const float frac = static_cast<float>(idx) / static_cast<float>(stemCount - 1);
        const float ang = static_cast<float>(idx) * golden;
        const float rBase = 0.14f + 0.42f * std::sqrt(frac);
        const float bx = rBase * std::cos(ang) * 0.45f, by = rBase * std::sin(ang) * 0.45f;
        const float reach = 1.65f + 1.05f * (1.0f - frac * 0.55f);
        const float lx = std::cos(ang) * (0.28f + 0.55f * frac), ly = std::sin(ang) * (0.28f + 0.55f * frac);
        const float phase = uAng(rng);

        std::vector<glm::vec3> stemPts(65);
        for (int i = 0; i < 65; ++i) {
            const float u = static_cast<float>(i) / 64.0f;
            const glm::vec3 sp(
                bx + lx * std::pow(u, 1.35f) + 0.06f * std::sin(u * 4.0f + phase),
                by + ly * std::pow(u, 1.35f) + 0.06f * std::cos(u * 3.5f + phase),
                reach * u
            );
            stemPts[static_cast<std::size_t>(i)] = sp;
            const float gt = 0.35f + 0.45f * u;
            for (int k = 0; k < 4; ++k) {
                const float ka = static_cast<float>(k) * (kPi * 0.5f);
                pts.push_back({{sp.x + 0.022f * std::cos(ka), sp.y + 0.022f * std::sin(ka), sp.z}, {0.16f * gt, 0.65f * gt, 0.30f * gt}, 3.6f, 0.05f + 0.38f * u, 1.0f, phase});
            }
        }

        for (int lIdx = 0; lIdx < 3; ++lIdx) {
            const float uAtt = 0.28f + lIdx * 0.18f;
            const glm::vec3 ap = stemPts[static_cast<std::size_t>(uAtt * 64.0f)];
            const float lAng = ang + (lIdx - 1) * 1.45f;
            const float lLen = 0.55f + 0.37f * u01(rng);
            for (int iu = 0; iu < 18; ++iu) {
                const float lu = static_cast<float>(iu) / 17.0f;
                const float w = 0.12f * std::sin(kPi * std::pow(lu, 0.75f));
                for (float iv : {-1.0f, -0.5f, 0.0f, 0.5f, 1.0f}) {
                    const float mr = (std::abs(iv) < 0.1f) ? 1.0f : 0.72f;
                    pts.push_back({
                        {ap.x + lLen * lu * std::cos(lAng) - w * iv * std::sin(lAng),
                         ap.y + lLen * lu * std::sin(lAng) + w * iv * std::cos(lAng),
                         ap.z + 0.26f * std::sin(kPi * lu) - 0.18f * lu * lu + 0.04f * iv * iv},
                        {0.18f * mr, 0.62f * mr, 0.28f * mr}, 3.4f, 0.25f + 0.25f * lu, 1.0f, phase
                    });
                }
            }
        }

        const glm::vec3 tip = stemPts.back();
        const glm::vec3 cDark = roseDark[idx % 3], cLight = roseLight[idx % 3];
        const float roseSz = 0.28f + 0.12f * (1.0f - frac * 0.4f);
        for (int pIdx = 0; pIdx < 25; ++pIdx) {
            const float q = static_cast<float>(pIdx) / 24.0f;
            const float pAng = ang + static_cast<float>(pIdx) * golden;
            const float pReach = roseSz * (0.28f + 0.72f * std::sqrt(q));
            const float pSpan = 1.35f - 0.50f * q;
            for (int iu = 0; iu < 9; ++iu) {
                const float u = 0.08f + 0.92f * static_cast<float>(iu) / 8.0f;
                const glm::vec3 col = glm::mix(cDark, cLight, u);
                for (int iv = 0; iv < 7; ++iv) {
                    const float v = -1.0f + 2.0f * static_cast<float>(iv) / 6.0f;
                    const float r = pReach * (0.25f + 0.75f * u);
                    const float th = pAng + v * pSpan * (1.0f - 0.6f * u);
                    pts.push_back({
                        {tip.x + r * std::cos(th), tip.y + r * std::sin(th), tip.z + roseSz * (0.45f - 0.22f * q + 0.24f * std::sin(kPi * u) - 0.08f * v * v)},
                        col, 4.2f, 0.42f + 0.35f * q, 2.0f, phase
                    });
                }
            }
        }
    }

    unsigned int vao, vbo;
    glGenVertexArrays(1, &vao); glGenBuffers(1, &vbo);
    glBindVertexArray(vao); glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(pts.size() * sizeof(BotPoint)), pts.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(0); glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(BotPoint), reinterpret_cast<void*>(offsetof(BotPoint, pos)));
    glEnableVertexAttribArray(1); glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(BotPoint), reinterpret_cast<void*>(offsetof(BotPoint, col)));
    glEnableVertexAttribArray(2); glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, sizeof(BotPoint), reinterpret_cast<void*>(offsetof(BotPoint, size)));
    glEnableVertexAttribArray(3); glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, sizeof(BotPoint), reinterpret_cast<void*>(offsetof(BotPoint, birth)));
    glEnableVertexAttribArray(4); glVertexAttribPointer(4, 1, GL_FLOAT, GL_FALSE, sizeof(BotPoint), reinterpret_cast<void*>(offsetof(BotPoint, kind)));
    glEnableVertexAttribArray(5); glVertexAttribPointer(5, 1, GL_FLOAT, GL_FALSE, sizeof(BotPoint), reinterpret_cast<void*>(offsetof(BotPoint, phase)));

    AppState st;
    glfwSetWindowUserPointer(window, &st);
    glfwSetKeyCallback(window, [](GLFWwindow* w, int k, int, int act, int) {
        if (act != GLFW_PRESS && act != GLFW_REPEAT) return;
        auto* s = static_cast<AppState*>(glfwGetWindowUserPointer(w));
        if (k == GLFW_KEY_ESCAPE) glfwSetWindowShouldClose(w, GLFW_TRUE);
        else if (k == GLFW_KEY_SPACE && act == GLFW_PRESS) s->paused = !s->paused;
        else if (k == GLFW_KEY_R && act == GLFW_PRESS) s->timeAcc = 0.0f;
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
        s->pitch = std::clamp(s->pitch + static_cast<float>((y - s->ly) * 0.35), -10.0f, 80.0f);
        s->lx = x; s->ly = y;
    });
    glfwSetScrollCallback(window, [](GLFWwindow* w, double, double yo) {
        auto* s = static_cast<AppState*>(glfwGetWindowUserPointer(w));
        s->dist = std::clamp(s->dist - static_cast<float>(yo * 0.55), 1.8f, 12.0f);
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
        glClearColor(0.055f, 0.024f, 0.035f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        const float az = glm::radians(st.yaw + st.timeAcc * 4.0f);
        const float el = glm::radians(st.pitch);
        const glm::vec3 target(0.0f, 0.0f, 1.35f);
        const glm::vec3 eye = target + glm::vec3(st.dist * std::cos(el) * std::cos(az), st.dist * std::cos(el) * std::sin(az), st.dist * std::sin(el));
        const glm::mat4 view = glm::lookAt(eye, target, glm::vec3(0.0f, 0.0f, 1.0f));
        const glm::mat4 proj = glm::perspective(glm::radians(44.0f), static_cast<float>(fbW) / std::max(fbH, 1), 0.1f, 40.0f);

        glUseProgram(prog);
        glUniformMatrix4fv(glGetUniformLocation(prog, "uView"), 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(glGetUniformLocation(prog, "uProj"), 1, GL_FALSE, glm::value_ptr(proj));
        glUniform1f(glGetUniformLocation(prog, "uTime"), st.timeAcc);
        glUniform1f(glGetUniformLocation(prog, "uProgress"), std::clamp(st.timeAcc / 8.5f, 0.0f, 1.0f));
        glBindVertexArray(vao);
        glDrawArrays(GL_POINTS, 0, static_cast<GLsizei>(pts.size()));

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}
