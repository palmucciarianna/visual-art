#include "Shader.h"

#include <glad/glad.h>
#include <glm/gtc/type_ptr.hpp>

#include <fstream>
#include <iostream>
#include <sstream>

Shader::~Shader() {
    if (m_program != 0) {
        glDeleteProgram(m_program);
        m_program = 0;
    }
}

Shader::Shader(Shader&& other) noexcept : m_program(other.m_program) {
    other.m_program = 0;
}

Shader& Shader::operator=(Shader&& other) noexcept {
    if (this != &other) {
        if (m_program != 0) glDeleteProgram(m_program);
        m_program = other.m_program;
        other.m_program = 0;
    }
    return *this;
}

bool Shader::loadFromFiles(const std::string& vertexPath, const std::string& fragmentPath) {
    auto readFile = [](const std::string& path) -> std::string {
        std::ifstream f(path);
        if (!f.is_open()) {
            std::cerr << "Failed to open shader: " << path << "\n";
            return "";
        }
        std::stringstream ss;
        ss << f.rdbuf();
        return ss.str();
    };

    const std::string vSrc = readFile(vertexPath);
    const std::string fSrc = readFile(fragmentPath);
    if (vSrc.empty() || fSrc.empty()) return false;

    const unsigned int vs = compileStage(GL_VERTEX_SHADER, vSrc, vertexPath);
    const unsigned int fs = compileStage(GL_FRAGMENT_SHADER, fSrc, fragmentPath);
    if (vs == 0 || fs == 0) {
        if (vs) glDeleteShader(vs);
        if (fs) glDeleteShader(fs);
        return false;
    }

    const unsigned int prog = glCreateProgram();
    glAttachShader(prog, vs);
    glAttachShader(prog, fs);
    glLinkProgram(prog);

    int ok = 0;
    glGetProgramiv(prog, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[1024];
        glGetProgramInfoLog(prog, sizeof(log), nullptr, log);
        std::cerr << "Shader link error:\n" << log << "\n";
        glDeleteProgram(prog);
        glDeleteShader(vs);
        glDeleteShader(fs);
        return false;
    }

    glDeleteShader(vs);
    glDeleteShader(fs);
    if (m_program != 0) glDeleteProgram(m_program);
    m_program = prog;
    return true;
}

unsigned int Shader::compileStage(unsigned int type, const std::string& source, const std::string& label) {
    const unsigned int s = glCreateShader(type);
    const char* ptr = source.c_str();
    glShaderSource(s, 1, &ptr, nullptr);
    glCompileShader(s);
    int ok = 0;
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[1024];
        glGetShaderInfoLog(s, sizeof(log), nullptr, log);
        std::cerr << "Shader compile error (" << label << "):\n" << log << "\n";
        glDeleteShader(s);
        return 0;
    }
    return s;
}

void Shader::use() const { glUseProgram(m_program); }
void Shader::setMat4(const std::string& n, const glm::mat4& m) const {
    glUniformMatrix4fv(glGetUniformLocation(m_program, n.c_str()), 1, GL_FALSE, glm::value_ptr(m));
}
void Shader::setVec3(const std::string& n, const glm::vec3& v) const {
    glUniform3fv(glGetUniformLocation(m_program, n.c_str()), 1, glm::value_ptr(v));
}
void Shader::setFloat(const std::string& n, float v) const {
    glUniform1f(glGetUniformLocation(m_program, n.c_str()), v);
}
