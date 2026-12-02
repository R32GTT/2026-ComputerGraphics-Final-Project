#pragma once

#include "Shader.h"

#include <glm/glm.hpp>

#include <array>
#include <string>
#include <vector>

class Hud
{
public:
    Hud() = default;

    void Initialize();

    void Begin(int width, int height);
    void End();

    void Text(
        float x,
        float y,
        const std::string& text,
        float pixelSize,
        const glm::vec4& color);
    float TextWidth(const std::string& text, float pixelSize) const;

    void Rect(float x, float y, float width, float height, const glm::vec4& color);
    void Line(
        float x0,
        float y0,
        float x1,
        float y1,
        float thickness,
        const glm::vec4& color);
    void Circle(
        float centerX,
        float centerY,
        float radius,
        int segments,
        float thickness,
        const glm::vec4& color);

private:
    struct Vertex2D
    {
        glm::vec2 position{0.0f};
        glm::vec4 color{1.0f};
    };

    void PushQuad(
        const glm::vec2& topLeft,
        const glm::vec2& topRight,
        const glm::vec2& bottomRight,
        const glm::vec2& bottomLeft,
        const glm::vec4& color);
    void PushGlyph(float x, float y, char character, float pixelSize, const glm::vec4& color);
    static const std::array<unsigned char, 7>* FindGlyph(char character);

    Shader m_shader;
    GLuint m_vertexArray = 0;
    GLuint m_vertexBuffer = 0;
    std::vector<Vertex2D> m_vertices;
    int m_width = 0;
    int m_height = 0;
};
