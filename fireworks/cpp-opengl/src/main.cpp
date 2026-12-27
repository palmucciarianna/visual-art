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
struct Particle { glm::vec2 pos; glm::vec2 tail; glm::vec2 vel; glm::vec3 color; float life; float drag; };
struct Rocket { glm::vec2 pos; glm::vec2 vel; float targetY; int colorIdx; };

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
    std::vector<Rocket> rockets;
    float rocketTimer = 0.0f, speed = 1.0f;
    int burstIdx = 0;
    bool paused = false;

    static constexpr glm::vec3 palette[6] = {
        {1.00f, 0.80f, 0.30f}, {1.00f, 0.28f, 0.46f}, {0.38f, 0.90f, 1.00f},
        {0.84f, 0.56f, 1.00f}, {0.58f, 0.98f, 0.52f}, {1.00f, 0.54f, 0.22f},
    };

    void launchRocket() {
        std::uniform_real_distribution<float> xD(-0.74f, 0.74f), vxD(-0.10f, 0.10f), vyD(1.10f, 1.50f), tyD(0.20f, 0.76f);
        rockets.push_back({{xD(rng), -0.66f}, {vxD(rng), vyD(rng)}, tyD(rng), burstIdx++ % 6});
    }

    void spawnBurst(glm::vec2 center, int colIdx) {
        std::uniform_real_distribution<float> angD(0.0f, 6.2831853f), spdD(0.25f, 0.92f), lifeD(0.85f, 1.15f);
        std::normal_distribution<float> n025(0.0f, 0.025f);
        const int kind = burstIdx % 3;
        const int n = (kind == 0) ? 240 : ((kind == 1) ? 210 : 180);
        const glm::vec3 c1 = (kind == 2) ? glm::vec3(1.00f, 0.84f, 0.42f) : palette[colIdx];
        const glm::vec3 c2 = palette[(colIdx + 2) % 6];
        const float drag = (kind == 1) ? 1.15f : ((kind == 2) ? 0.60f : 0.95f);

        for (int i = 0; i < n; ++i) {
            const float a = angD(rng);
            float sp = spdD(rng);
            if (kind == 1) sp = ((i % 2 == 0) ? 0.68f : 0.36f) + n025(rng);
            else if (kind == 2) sp *= 0.78f;
            particles.push_back({center, center, {std::cos(a) * sp, std::sin(a) * sp}, (i % 4 == 0) ? c2 : c1, lifeD(rng), drag});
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
    glfwWindowHint(GLFW_SAMPLES, 4);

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
    std::uniform_real_distribution<float> u01(0.0f, 1.0f), wD(0.050f, 0.105f), hD(0.09f, 0.40f);
    std::uniform_real_distribution<float> sxD(-1.0f, 1.0f), syD(-0.58f, 0.98f), ssD(1.5f, 3.8f), saD(0.25f, 0.75f);

    const float waterY = -0.66f;
    std::vector<CityVertex> city;
    const glm::vec3 bCol(0.035f, 0.055f, 0.105f);
    for (int i = 0; i < 30; ++i) {
        const float x0 = -1.0f + 2.0f * static_cast<float>(i) / 30.0f, x1 = x0 + wD(st.rng);
        const float y0 = waterY, y1 = waterY + hD(st.rng);
        city.push_back({{x0, y0}, bCol}); city.push_back({{x1, y0}, bCol}); city.push_back({{x1, y1}, bCol});
        city.push_back({{x0, y0}, bCol}); city.push_back({{x1, y1}, bCol}); city.push_back({{x0, y1}, bCol});
        const int rows = static_cast<int>((y1 - y0) / 0.028f), cols = std::max(1, static_cast<int>((x1 - x0) / 0.020f));
        for (int r = 1; r < rows; ++r) {
            for (int c = 0; c < cols; ++c) {
                if (u01(st.rng) < 0.34f) {
                    const float wx = x0 + 0.007f + c * 0.018f, wy = y0 + 0.010f + r * 0.026f;
                    if (wx + 0.007f < x1 && wy + 0.010f < y1) {
                        const glm::vec3 wc = (u01(st.rng) < 0.72f) ? glm::vec3(1.0f, 0.84f, 0.45f) : glm::vec3(0.60f, 0.86f, 1.0f);
                        city.push_back({{wx, wy}, wc}); city.push_back({{wx + 0.007f, wy}, wc}); city.push_back({{wx + 0.007f, wy + 0.010f}, wc});
                        city.push_back({{wx, wy}, wc}); city.push_back({{wx + 0.007f, wy + 0.010f}, wc}); city.push_back({{wx, wy + 0.010f}, wc});
                    }
                }
            }
        }
    }
    const glm::vec3 w0(0.018f, 0.036f, 0.085f), w1(0.008f, 0.014f, 0.038f);
    city.push_back({{-1.0f, -1.0f}, w1}); city.push_back({{1.0f, -1.0f}, w1}); city.push_back({{1.0f, waterY}, w0});
    city.push_back({{-1.0f, -1.0f}, w1}); city.push_back({{1.0f, waterY}, w0}); city.push_back({{-1.0f, waterY}, w0});

    std::vector<PointVertex> stars;
    for (int i = 0; i < 200; ++i) stars.push_back({{sxD(st.rng), syD(st.rng)}, {0.85f, 0.90f, 1.0f}, ssD(st.rng), saD(st.rng)});

    unsigned int vaoCity, vboCity, vaoLines, vboLines, vaoStars, vboStars, vaoFw, vboFw;
    auto setupCityVao = [](unsigned int& vao, unsigned int& vbo, const void* data, std::size_t bytes, GLenum usage) {
        glGenVertexArrays(1, &vao); glGenBuffers(1, &vbo);
        glBindVertexArray(vao); glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(bytes), data, usage);
        glEnableVertexAttribArray(0); glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(CityVertex), reinterpret_cast<void*>(offsetof(CityVertex, pos)));
        glEnableVertexAttribArray(1); glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(CityVertex), reinterpret_cast<void*>(offsetof(CityVertex, color)));
    };
    setupCityVao(vaoCity, vboCity, city.data(), city.size() * sizeof(CityVertex), GL_STATIC_DRAW);
    setupCityVao(vaoLines, vboLines, nullptr, 40000 * sizeof(CityVertex), GL_DYNAMIC_DRAW);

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
    setupPtVao(vaoFw, vboFw, nullptr, 20000 * sizeof(PointVertex), GL_DYNAMIC_DRAW);
    st.launchRocket();

    glfwSetWindowUserPointer(window, &st);
    glfwSetKeyCallback(window, [](GLFWwindow* w, int k, int, int act, int) {
        if (act != GLFW_PRESS && act != GLFW_REPEAT) return;
        auto* s = static_cast<AppState*>(glfwGetWindowUserPointer(w));
        if (k == GLFW_KEY_ESCAPE) glfwSetWindowShouldClose(w, GLFW_TRUE);
        else if (k == GLFW_KEY_SPACE && act == GLFW_PRESS) s->paused = !s->paused;
        else if (k == GLFW_KEY_R && act == GLFW_PRESS) s->launchRocket();
        else if (k == GLFW_KEY_UP || k == GLFW_KEY_RIGHT) s->speed = std::min(3.0f, s->speed + 0.2f);
        else if (k == GLFW_KEY_DOWN || k == GLFW_KEY_LEFT) s->speed = std::max(0.2f, s->speed - 0.2f);
    });

    std::vector<PointVertex> gpuPts;
    std::vector<CityVertex> gpuLines;
    double lastT = glfwGetTime();
    while (!glfwWindowShouldClose(window)) {
        const double now = glfwGetTime();
        const float dt = std::min(static_cast<float>(now - lastT), 0.05f) * st.speed;
        lastT = now;

        if (!st.paused) {
            st.rocketTimer += dt;
            if (st.rocketTimer >= 0.42f) { st.rocketTimer = 0.0f; st.launchRocket(); }
            for (auto it = st.rockets.begin(); it != st.rockets.end();) {
                const glm::vec2 prev = it->pos;
                it->pos += it->vel * dt;
                it->vel.y -= 0.40f * dt;
                st.particles.push_back({it->pos, prev - it->vel * 0.04f, {0.0f, 0.0f}, {1.0f, 0.92f, 0.70f}, 0.35f, 1.0f});
                if (it->pos.y >= it->targetY || it->vel.y <= 0.15f) {
                    st.spawnBurst(it->pos, it->colorIdx);
                    it = st.rockets.erase(it);
                } else {
                    ++it;
                }
            }
            for (auto& p : st.particles) {
                p.tail = p.pos - p.vel * 0.055f;
                p.pos += p.vel * dt;
                p.vel.y -= 0.42f * dt;
                p.vel *= std::max(0.0f, 1.0f - p.drag * dt);
                p.life -= 0.58f * dt;
            }
            st.particles.erase(std::remove_if(st.particles.begin(), st.particles.end(), [](const Particle& p) {
                return p.life <= 0.0f || p.pos.y <= -0.66f;
            }), st.particles.end());
        }

        int fbW = 0, fbH = 0;
        glfwGetFramebufferSize(window, &fbW, &fbH);
        glViewport(0, 0, fbW, fbH);
        glClearColor(0.014f, 0.020f, 0.052f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glUseProgram(progPts);
        glBindVertexArray(vaoStars); glDrawArrays(GL_POINTS, 0, static_cast<GLsizei>(stars.size()));
        glUseProgram(progCity);
        glBindVertexArray(vaoCity); glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(city.size()));

        if (!st.particles.empty()) {
            gpuLines.clear();
            gpuPts.clear();
            for (const auto& p : st.particles) {
                const float l = std::clamp(p.life, 0.0f, 1.0f);
                const glm::vec3 ac = p.color * l;
                gpuLines.push_back({p.pos, ac});
                gpuLines.push_back({p.tail, ac * 0.15f});
                gpuPts.push_back({p.pos, p.color, 7.5f * l, l});
                gpuPts.push_back({{p.pos.x, -0.66f - (p.pos.y + 0.66f) * 0.25f}, p.color * 0.60f, 6.5f * l, l * 0.32f});
            }
            glBlendFunc(GL_SRC_ALPHA, GL_ONE);
            glUseProgram(progCity);
            glBindBuffer(GL_ARRAY_BUFFER, vboLines);
            glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(gpuLines.size() * sizeof(CityVertex)), gpuLines.data(), GL_DYNAMIC_DRAW);
            glBindVertexArray(vaoLines);
            glDrawArrays(GL_LINES, 0, static_cast<GLsizei>(gpuLines.size()));

            glUseProgram(progPts);
            glBindBuffer(GL_ARRAY_BUFFER, vboFw);
            glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(gpuPts.size() * sizeof(PointVertex)), gpuPts.data(), GL_DYNAMIC_DRAW);
            glBindVertexArray(vaoFw);
            glDrawArrays(GL_POINTS, 0, static_cast<GLsizei>(gpuPts.size()));
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}
