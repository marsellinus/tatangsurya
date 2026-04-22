#ifndef SPHERE_H
#define SPHERE_H

#include <glad/gl.h>
#include <vector>

class Sphere {
public:
    Sphere(float radius = 1.0f, unsigned int sectorCount = 36, unsigned int stackCount = 18);
    void Draw() const;
    void DrawInstanced(unsigned int instanceCount) const;
    unsigned int getVAO() const { return vao; }

private:
    float radius;
    unsigned int sectorCount;
    unsigned int stackCount;
    unsigned int vao, vbo, ebo;
    unsigned int indexCount;
    
    std::vector<float> vertices;
    std::vector<unsigned int> indices;
    
    void buildVerticesSmooth();
    void setupMesh();
};

class Rock {
public:
    Rock(float radius = 1.0f, unsigned int sectorCount = 12, unsigned int stackCount = 12);
    void DrawInstanced(unsigned int instanceCount) const;
    unsigned int getVAO() const { return vao; }

private:
    unsigned int vao, vbo, ebo;
    unsigned int indexCount;
    void buildNoisyMesh(float radius, unsigned int sectorCount, unsigned int stackCount);
};

#endif
