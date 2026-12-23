#pragma once

#include "Mesh.h"
#include "Tree.h"
#include <vector>

class InstancedSpheres {
public:
    ~InstancedSpheres();
    void upload(const std::vector<SphereInstance>& instances);
    void draw() const;
    void destroy();

private:
    unsigned int m_vao = 0;
    unsigned int m_vbo = 0;
    unsigned int m_ebo = 0;
    unsigned int m_instVbo = 0;
    std::size_t m_indexCount = 0;
    std::size_t m_instCount = 0;
};

class InstancedFoliage {
public:
    ~InstancedFoliage();
    void upload(const std::vector<FoliageInstance>& instances);
    void draw() const;
    void destroy();

private:
    unsigned int m_vao = 0;
    unsigned int m_vbo = 0;
    unsigned int m_ebo = 0;
    unsigned int m_instVbo = 0;
    std::size_t m_indexCount = 0;
    std::size_t m_instCount = 0;
};

class Scene {
public:
    void build(const TreeSettings& settings, unsigned int seed);
    void destroy();

    Mesh ground;
    Mesh trunk;
    Mesh star;
    InstancedFoliage foliage;
    InstancedSpheres ornaments;
    InstancedSpheres garland;
    InstancedSpheres lights;
    InstancedSpheres skyStars;
    InstancedSpheres snow;
};
