#pragma once

#include "Mesh.h"
#include "Shader.h"

class Terrain
{
public:
    Terrain() = default;

    void Initialize();
    void Draw(Shader& shader) const;

    float HeightAt(float x, float z) const;
    float SurfaceHeightAt(float x, float z) const;
    float HalfExtent() const { return m_halfExtent; }

private:
    static float HeightFunction(float x, float z);

    Mesh m_terrain;
    Mesh m_water;
    float m_halfExtent = 6000.0f;
};
