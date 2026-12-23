#pragma once

#include "Animation.h"
#include "Camera.h"
#include "Renderer.h"
#include "Scene.h"
#include <string>

struct GLFWwindow;

struct AppOptions {
    int width = 960;
    int height = 1080;
    bool highQuality = true;
    bool exportMp4 = false;
    int exportFps = 24;
    std::string outputPath = "output/christmas_tree_cpp.mp4";
    std::string shaderDir = "shaders";
};

class Application {
public:
    explicit Application(AppOptions options);
    ~Application();

    bool init();
    int run();

private:
    AppOptions m_options;
    GLFWwindow* m_window = nullptr;
    Camera m_camera;
    AnimationController m_animation;
    Scene m_scene;
    Renderer m_renderer;

    bool m_dragging = false;
    double m_lastMouseX = 0.0;
    double m_lastMouseY = 0.0;

    void rebuildScene();
    int runInteractive();
    int runHeadlessExport();

    static void keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods);
    static void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods);
    static void cursorPosCallback(GLFWwindow* window, double xpos, double ypos);
    static void scrollCallback(GLFWwindow* window, double xoffset, double yoffset);
    static void framebufferSizeCallback(GLFWwindow* window, int width, int height);
};
