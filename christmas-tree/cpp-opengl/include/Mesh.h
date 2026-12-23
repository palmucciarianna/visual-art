#pragma once

#include <glm/glm.hpp>
#include <vector>

struct TreeVertex {
    glm::vec3 pos;
    glm::vec3 normal;
    glm::vec3 color;
    float birth;
};

class Mesh {
public:
    Mesh() = default;
    ~Mesh();

    Mesh(const Mesh&) = delete;
    Mesh& operator=(const Mesh&) = delete;
    Mesh(Mesh&& other) noexcept;
    Mesh& operator=(Mesh&& other) noexcept;

    void upload(const std::vector<TreeVertex>& vertices, const std::vector<unsigned int>& indices);
    void draw() const;
    void destroy();

private:
    unsigned int m_vao = 0;
    unsigned int m_vbo = 0;
    unsigned int m_ebo = 0;
    std::size_t m_indexCount = 0;
};
