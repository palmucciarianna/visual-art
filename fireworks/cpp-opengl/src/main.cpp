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

struct CityVertex { glm::vec2 pos; glm::vec3 color; };
struct PointVertex { glm::vec2 pos; glm::vec3 color; float size; float alpha; };
struct Particle { glm::vec2 pos; glm::vec2 vel; glm::vec3 color; float life; float size; };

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
    std::mt19937 rng{7};
    std::vector<Particle> particles;
    float burstTimer = 0.0f;
    float speed = 1.0f;
    int burstIdx = 0;
    bool paused = false;

    void spawnBurst() {
        static const glm::vec3 palette[6] = {
            {1.00f, 0.82f, 0.40f}, {1.00f, 0.36f, 0.45f}, {0.61f, 0.96f, 1.00f},
            {0.80f, 0.71f, 0.86f}, {1.00f, 1.00f, 1.00f}, {0.72f, 0.95f, 0.55f},
        };
        std::uniform_real_distribution<float> xDist(-0.72f, 0.72f), yDist(0.05f, 0.72f);
        std::uniform_real_distribution<float> angDist(0.0f, 6.2831853f), spdDist(0.22f, 0.88f), szDist(6.0f, 14.0f);
        std::uniform_int_distribution<int> cntDist(95, 165);

        const glm::vec2 center(xDist(rng), yDist(rng));
        const glm::vec3 col = palette[burstIdx++ % 6];
        const int n = cntDist(rng);
        for (int i = 0; i < n; ++i) {
            const float a = angDist(rng), sp = spdDist(rng);
            particles.push_back({center, {std::cos(a) * sp, std::sin(a) * sp}, col, 1.0f, szDist(rng)});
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

    GLFWwindow* window = glfwCreateWindow(1080, 720, "Fireworks — OpenGL 4.1", nullptr, nullptr);
    if (!window) { glfwTerminate(); return 1; }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);
    if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress))) return 1;

    glEnable(GL_BLEND);
    glEnable(GL_PROGRAM_POINT_SIZE);

    unsigned int progCity = loadProgram("shaders/city.vert", "shaders/city.frag");
    unsigned int progPts = loadProgram("shaders/fw_point.vert", "shaders/fw_point.frag");

    AppState st;
    std::uniform_real_distribution<float> wDist(0.045f, 0.10f), hDist(0.08f, 0.34f);
    std::uniform_real_distribution<float> sxDist(-1.0f, 1.0f), syDist(-0.5f, 0.98f), ssDist(2.0f, 4.5f), saDist(0.25f, 0.65f);

    std::vector<CityVertex> city;
    const glm::vec3 cityCol(0.063f, 0.102f, 0.169f);
    for (int i = 0; i < 26; ++i) {
        const float x0 = -1.0f + 2.0f * static_cast<float>(i) / 26.0f, x1 = x0 + wDist(st.rng), y0 = -1.0f, y1 = -1.0f + hDist(st.rng);
        city.push_back({{x0, y0}, cityCol}); city.push_back({{x1, y0}, cityCol}); city.push_back({{x1, y1}, cityCol});
        city.push_back({{x0, y0}, cityCol}); city.push_back({{x1, y1}, cityCol}); city.push_back({{x0, y1}, cityCol});
    }
    std::vector<PointVertex> stars;
    for (int i = 0; i < 130; ++i) stars.push_back({{sxDist(st.rng), syDist(st.rng)}, {0.85f, 0.90f, 1.0f}, ssDist(st.rng), saDist(st.rng)});

    unsigned int vaoCity, vboCity, vaoStars, vboStars, vaoFw, vboFw;
    glGenVertexArrays(1, &vaoCity); glGenBuffers(1, &vboCity);
    glBindVertexArray(vaoCity); glBindBuffer(GL_ARRAY_BUFFER, vboCity);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(city.size() * sizeof(CityVertex)), city.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(0); glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(CityVertex), reinterpret_cast<void*>(offsetof(CityVertex, pos)));
    glEnableVertexAttribArray(1); glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(CityVertex), reinterpret_cast<void*>(offsetof(CityVertex, color)));

    auto setupPtVao = [](unsigned int& vao, unsigned int& vbo, const void* data, std::size_t bytes, GLenum usage) {
        glGenVertexArrays(1, &vao); glGenBuffers(1, &vbo);
        glBindVertexArray(vao); glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(bytes), data, usage);
        glEnableVertexAttribArray(0); glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(PointVertex), reinterpret_cast<void*>(offsetof(PointVertex, pos)));
        glEnableVertexAttribArray(1); glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(PointVertex), reinterpret_cast<void*>(offsetof(PointVertex, color)));
        glEnableVertexAttribArray(2); glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, sizeof(PointVertex), reinterpret_cast<void*>(offsetof(PointVertex, size)));
        glEnableVertexAttribArray(3); glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, sizeof(PointVertex), reinterpret_cast<void*>(offsetof(PointVertex, alpha)));
    };
    setupPtVao(vaoStars, vboStars, stars.data(), stars.size() * sizeof(PointVertex), GL_STATIC_DRAW);
    setupPtVao(vaoFw, vboFw, nullptr, 4096 * sizeof(PointVertex), GL_DYNAMIC_DRAW);
    st.spawnBurst();

    glfwSetWindowUserPointer(window, &st);
    glfwSetKeyCallback(window, [](GLFWwindow* w, int k, int, int act, int) {
        if (act != GLFW_PRESS && act != GLFW_REPEAT) return;
        auto* s = static_cast<AppState*>(glfwGetWindowUserPointer(w));
        if (k == GLFW_KEY_ESCAPE) glfwSetWindowShouldClose(w, GLFW_TRUE);
        else if (k == GLFW_KEY_SPACE && act == GLFW_PRESS) s->paused = !s->paused;
        else if (k == GLFW_KEY_R && act == GLFW_PRESS) s->spawnBurst();
        else if (k == GLFW_KEY_UP || k == GLFW_KEY_RIGHT) s->speed = std::min(3.0f, s->speed + 0.2f);
        else if (k == GLFW_KEY_DOWN || k == GLFW_KEY_LEFT) s->speed = std::max(0.2f, s->speed - 0.2f);
    });

    std::vector<PointVertex> gpuPts;
    double lastT = glfwGetTime();
    while (!glfwWindowShouldClose(window)) {
        const double now = glfwGetTime();
        const float dt = std::min(static_cast<float>(now - lastT), 0.05f) * st.speed;
        lastT = now;

        if (!st.paused) {
            st.burstTimer += dt;
            if (st.burstTimer >= 0.55f) { st.burstTimer = 0.0f; st.spawnBurst(); }
            for (auto& p : st.particles) {
                p.pos += p.vel * dt;
                p.vel.y -= 0.52f * dt;
                p.vel *= (1.0f - 0.65f * dt);
                p.life -= 0.68f * dt;
            }
            st.particles.erase(std::remove_if(st.particles.begin(), st.particles.end(), [](const Particle& p) {
                return p.life <= 0.0f || p.pos.y <= -0.95f;
            }), st.particles.end());
        }

        int fbW = 0, fbH = 0;
        glfwGetFramebufferSize(window, &fbW, &fbH);
        glViewport(0, 0, fbW, fbH);
        glClearColor(0.020f, 0.031f, 0.071f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glUseProgram(progPts);
        glBindVertexArray(vaoStars);
        glDrawArrays(GL_POINTS, 0, static_cast<GLsizei>(stars.size()));

        glUseProgram(progCity);
        glBindVertexArray(vaoCity);
        glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(city.size()));

        if (!st.particles.empty()) {
            gpuPts.clear();
            for (const auto& p : st.particles) gpuPts.push_back({p.pos, p.color, p.size * p.life, p.life});
            glBindBuffer(GL_ARRAY_BUFFER, vboFw);
            glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(gpuPts.size() * sizeof(PointVertex)), gpuPts.data(), GL_DYNAMIC_DRAW);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE);
            glUseProgram(progPts);
            glBindVertexArray(vaoFw);
            glDrawArrays(GL_POINTS, 0, static_cast<GLsizei>(gpuPts.size()));
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}
