#include "Application.h"

#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <cstdio>
#include <filesystem>
#include <iostream>
#include <vector>

#ifdef _WIN32
#define POPEN _popen
#define PCLOSE _pclose
#else
#define POPEN popen
#define PCLOSE pclose
#endif

Application::Application(AppOptions options)
    : m_options(std::move(options)),
      m_camera(8.4f, -55.0f, 15.0f),
      m_animation(10.0f) {}

Application::~Application() {
    m_scene.destroy();
    m_renderer.shutdown();
    if (m_window != nullptr) {
        glfwDestroyWindow(m_window);
        m_window = nullptr;
    }
    glfwTerminate();
}

bool Application::init() {
    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW.\n";
        return false;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif
    glfwWindowHint(GLFW_SAMPLES, 4);
    if (m_options.exportMp4) {
        glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);
    }

    m_window = glfwCreateWindow(m_options.width, m_options.height, "Procedural Christmas Tree — OpenGL 4.1", nullptr, nullptr);
    if (!m_window) {
        std::cerr << "Failed to create OpenGL 4.1 Core window.\n";
        glfwTerminate();
        return false;
    }

    glfwMakeContextCurrent(m_window);
    glfwSwapInterval(1);

    if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress))) {
        std::cerr << "Failed to initialize GLAD.\n";
        return false;
    }

    glfwSetWindowUserPointer(m_window, this);
    glfwSetKeyCallback(m_window, keyCallback);
    glfwSetMouseButtonCallback(m_window, mouseButtonCallback);
    glfwSetCursorPosCallback(m_window, cursorPosCallback);
    glfwSetScrollCallback(m_window, scrollCallback);
    glfwSetFramebufferSizeCallback(m_window, framebufferSizeCallback);

    if (!m_renderer.init(m_options.shaderDir)) {
        std::cerr << "Failed to initialize shaders from: " << m_options.shaderDir << "\n";
        return false;
    }

    rebuildScene();
    return true;
}

void Application::rebuildScene() {
    TreeSettings settings;
    settings.detail = m_options.highQuality ? 1.0f : 0.55f;
    settings.ornamentCount = m_options.highQuality ? 40 : 24;
    settings.fairyLightCount = m_options.highQuality ? 260 : 140;
    settings.snowCount = m_options.highQuality ? 350 : 160;
    m_scene.build(settings, 12);
}

int Application::run() {
    return m_options.exportMp4 ? runHeadlessExport() : runInteractive();
}

int Application::runInteractive() {
    double lastTime = glfwGetTime();
    while (!glfwWindowShouldClose(m_window)) {
        const double now = glfwGetTime();
        const float dt = static_cast<float>(now - lastTime);
        lastTime = now;

        m_animation.update(dt);
        int fbW = 0, fbH = 0;
        glfwGetFramebufferSize(m_window, &fbW, &fbH);
        m_renderer.render(m_camera, m_scene, m_animation, fbW, fbH);

        glfwSwapBuffers(m_window);
        glfwPollEvents();
    }
    return 0;
}

int Application::runHeadlessExport() {
    int fbW = 0, fbH = 0;
    glfwGetFramebufferSize(m_window, &fbW, &fbH);

    const std::filesystem::path outPath(m_options.outputPath);
    if (outPath.has_parent_path()) {
        std::filesystem::create_directories(outPath.parent_path());
    }

    const std::string cmd =
        "ffmpeg -y -f rawvideo -vcodec rawvideo -pix_fmt rgb24 -s " +
        std::to_string(fbW) + "x" + std::to_string(fbH) +
        " -r " + std::to_string(m_options.exportFps) +
        " -i - -vf vflip -an -vcodec libx264 -pix_fmt yuv420p -b:v 5000k \"" +
        m_options.outputPath + "\"";

    FILE* pipe = POPEN(cmd.c_str(), "w");
    if (!pipe) {
        std::cerr << "Failed to launch ffmpeg.\n";
        return 1;
    }

    const int totalFrames = static_cast<int>(m_animation.duration() * static_cast<float>(m_options.exportFps));
    std::vector<unsigned char> pixels(static_cast<std::size_t>(fbW) * static_cast<std::size_t>(fbH) * 3);

    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    for (int f = 0; f < totalFrames; ++f) {
        const float t = static_cast<float>(f) / static_cast<float>(m_options.exportFps);
        m_animation.setTime(t);
        m_camera.setOrbit(-55.0f + t * 4.0f, 15.0f);
        m_renderer.render(m_camera, m_scene, m_animation, fbW, fbH);
        glReadPixels(0, 0, fbW, fbH, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
        std::fwrite(pixels.data(), 1, pixels.size(), pipe);
    }

    const int rc = PCLOSE(pipe);
    if (rc != 0) {
        std::cerr << "ffmpeg exited with status: " << rc << "\n";
        return 1;
    }
    std::cout << "Exported MP4 to: " << m_options.outputPath << "\n";
    return 0;
}

void Application::keyCallback(GLFWwindow* window, int key, int /*scancode*/, int action, int /*mods*/) {
    if (action != GLFW_PRESS && action != GLFW_REPEAT) return;
    auto* app = static_cast<Application*>(glfwGetWindowUserPointer(window));
    if (!app) return;

    if (key == GLFW_KEY_ESCAPE) {
        glfwSetWindowShouldClose(window, GLFW_TRUE);
    } else if (key == GLFW_KEY_SPACE && action == GLFW_PRESS) {
        app->m_animation.togglePause();
    } else if (key == GLFW_KEY_R && action == GLFW_PRESS) {
        app->m_animation.restart();
    } else if (key == GLFW_KEY_UP || key == GLFW_KEY_RIGHT) {
        app->m_animation.adjustSpeed(0.2f);
    } else if (key == GLFW_KEY_DOWN || key == GLFW_KEY_LEFT) {
        app->m_animation.adjustSpeed(-0.2f);
    } else if (key == GLFW_KEY_EQUAL || key == GLFW_KEY_KP_ADD || key == GLFW_KEY_W) {
        app->m_camera.zoom(1.5f);
    } else if (key == GLFW_KEY_MINUS || key == GLFW_KEY_KP_SUBTRACT || key == GLFW_KEY_S) {
        app->m_camera.zoom(-1.5f);
    } else if (key == GLFW_KEY_P && action == GLFW_PRESS) {
        app->m_options.highQuality = !app->m_options.highQuality;
        app->rebuildScene();
    }
}

void Application::mouseButtonCallback(GLFWwindow* window, int button, int action, int /*mods*/) {
    auto* app = static_cast<Application*>(glfwGetWindowUserPointer(window));
    if (!app) return;
    if (button == GLFW_MOUSE_BUTTON_LEFT) {
        app->m_dragging = (action == GLFW_PRESS);
        if (app->m_dragging) {
            glfwGetCursorPos(window, &app->m_lastMouseX, &app->m_lastMouseY);
        }
    }
}

void Application::cursorPosCallback(GLFWwindow* window, double xpos, double ypos) {
    auto* app = static_cast<Application*>(glfwGetWindowUserPointer(window));
    if (!app || !app->m_dragging) return;
    const double dx = xpos - app->m_lastMouseX;
    const double dy = ypos - app->m_lastMouseY;
    app->m_lastMouseX = xpos;
    app->m_lastMouseY = ypos;
    app->m_camera.orbit(static_cast<float>(-dx * 0.35), static_cast<float>(dy * 0.35));
}

void Application::scrollCallback(GLFWwindow* window, double /*xoffset*/, double yoffset) {
    auto* app = static_cast<Application*>(glfwGetWindowUserPointer(window));
    if (!app) return;
    app->m_camera.zoom(static_cast<float>(yoffset * 2.0));
}

void Application::framebufferSizeCallback(GLFWwindow* /*window*/, int width, int height) {
    glViewport(0, 0, width, height);
}
