#include "Hud.h"

#include "Assets.h"
#include "MathUtils.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <unordered_map>

namespace
{
    using Glyph = std::array<unsigned char, 7>;

    const std::unordered_map<char, Glyph>& Font()
    {
        static const std::unordered_map<char, Glyph> font = {
            {'A', {0b01110, 0b10001, 0b10001, 0b11111, 0b10001, 0b10001, 0b10001}},
            {'B', {0b11110, 0b10001, 0b10001, 0b11110, 0b10001, 0b10001, 0b11110}},
            {'C', {0b01110, 0b10001, 0b10000, 0b10000, 0b10000, 0b10001, 0b01110}},
            {'D', {0b11100, 0b10010, 0b10001, 0b10001, 0b10001, 0b10010, 0b11100}},
            {'E', {0b11111, 0b10000, 0b10000, 0b11110, 0b10000, 0b10000, 0b11111}},
            {'F', {0b11111, 0b10000, 0b10000, 0b11110, 0b10000, 0b10000, 0b10000}},
            {'G', {0b01110, 0b10001, 0b10000, 0b10111, 0b10001, 0b10001, 0b01111}},
            {'H', {0b10001, 0b10001, 0b10001, 0b11111, 0b10001, 0b10001, 0b10001}},
            {'I', {0b11111, 0b00100, 0b00100, 0b00100, 0b00100, 0b00100, 0b11111}},
            {'J', {0b00111, 0b00010, 0b00010, 0b00010, 0b00010, 0b10010, 0b01100}},
            {'K', {0b10001, 0b10010, 0b10100, 0b11000, 0b10100, 0b10010, 0b10001}},
            {'L', {0b10000, 0b10000, 0b10000, 0b10000, 0b10000, 0b10000, 0b11111}},
            {'M', {0b10001, 0b11011, 0b10101, 0b10101, 0b10001, 0b10001, 0b10001}},
            {'N', {0b10001, 0b10001, 0b11001, 0b10101, 0b10011, 0b10001, 0b10001}},
            {'O', {0b01110, 0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b01110}},
            {'P', {0b11110, 0b10001, 0b10001, 0b11110, 0b10000, 0b10000, 0b10000}},
            {'Q', {0b01110, 0b10001, 0b10001, 0b10001, 0b10101, 0b10010, 0b01101}},
            {'R', {0b11110, 0b10001, 0b10001, 0b11110, 0b10100, 0b10010, 0b10001}},
            {'S', {0b01111, 0b10000, 0b10000, 0b01110, 0b00001, 0b00001, 0b11110}},
            {'T', {0b11111, 0b00100, 0b00100, 0b00100, 0b00100, 0b00100, 0b00100}},
            {'U', {0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b01110}},
            {'V', {0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b01010, 0b00100}},
            {'W', {0b10001, 0b10001, 0b10001, 0b10101, 0b10101, 0b10101, 0b01010}},
            {'X', {0b10001, 0b10001, 0b01010, 0b00100, 0b01010, 0b10001, 0b10001}},
            {'Y', {0b10001, 0b10001, 0b01010, 0b00100, 0b00100, 0b00100, 0b00100}},
            {'Z', {0b11111, 0b00001, 0b00010, 0b00100, 0b01000, 0b10000, 0b11111}},
            {'0', {0b01110, 0b10001, 0b10011, 0b10101, 0b11001, 0b10001, 0b01110}},
            {'1', {0b00100, 0b01100, 0b00100, 0b00100, 0b00100, 0b00100, 0b01110}},
            {'2', {0b01110, 0b10001, 0b00001, 0b00010, 0b00100, 0b01000, 0b11111}},
            {'3', {0b11110, 0b00001, 0b00001, 0b01110, 0b00001, 0b00001, 0b11110}},
            {'4', {0b00010, 0b00110, 0b01010, 0b10010, 0b11111, 0b00010, 0b00010}},
            {'5', {0b11111, 0b10000, 0b11110, 0b00001, 0b00001, 0b10001, 0b01110}},
            {'6', {0b00110, 0b01000, 0b10000, 0b11110, 0b10001, 0b10001, 0b01110}},
            {'7', {0b11111, 0b00001, 0b00010, 0b00100, 0b01000, 0b01000, 0b01000}},
            {'8', {0b01110, 0b10001, 0b10001, 0b01110, 0b10001, 0b10001, 0b01110}},
            {'9', {0b01110, 0b10001, 0b10001, 0b01111, 0b00001, 0b00010, 0b01100}},
            {' ', {0, 0, 0, 0, 0, 0, 0}},
            {':', {0, 0b00100, 0b00100, 0, 0b00100, 0b00100, 0}},
            {'.', {0, 0, 0, 0, 0, 0b00110, 0b00110}},
            {'-', {0, 0, 0, 0b11111, 0, 0, 0}},
            {'_', {0, 0, 0, 0, 0, 0, 0b11111}},
            {'/', {0b00001, 0b00010, 0b00010, 0b00100, 0b01000, 0b01000, 0b10000}},
            {'%', {0b11001, 0b11010, 0b00010, 0b00100, 0b01000, 0b01011, 0b10011}},
            {'+', {0, 0b00100, 0b00100, 0b11111, 0b00100, 0b00100, 0}},
            {'[', {0b01110, 0b01000, 0b01000, 0b01000, 0b01000, 0b01000, 0b01110}},
            {']', {0b01110, 0b00010, 0b00010, 0b00010, 0b00010, 0b00010, 0b01110}},
            {'<', {0b00010, 0b00100, 0b01000, 0b10000, 0b01000, 0b00100, 0b00010}},
            {'>', {0b01000, 0b00100, 0b00010, 0b00001, 0b00010, 0b00100, 0b01000}},
            {'!', {0b00100, 0b00100, 0b00100, 0b00100, 0b00100, 0, 0b00100}},
            {'?', {0b01110, 0b10001, 0b00001, 0b00010, 0b00100, 0, 0b00100}},
            {'(', {0b00010, 0b00100, 0b01000, 0b01000, 0b01000, 0b00100, 0b00010}},
            {')', {0b01000, 0b00100, 0b00010, 0b00010, 0b00010, 0b00100, 0b01000}},
            {',', {0, 0, 0, 0, 0b00110, 0b00110, 0b00100}},
            {'=', {0, 0, 0b11111, 0, 0b11111, 0, 0}},
            {'*', {0, 0b10101, 0b01110, 0b11111, 0b01110, 0b10101, 0}},
            {'|', {0b00100, 0b00100, 0b00100, 0b00100, 0b00100, 0b00100, 0b00100}},
            {'#', {0b01010, 0b11111, 0b01010, 0b01010, 0b11111, 0b01010, 0}},
            {'&', {0b01100, 0b10010, 0b10100, 0b01000, 0b10101, 0b10010, 0b01101}},
        };
        return font;
    }

    char NormalizeCharacter(char character)
    {
        if (character >= 'a' && character <= 'z')
        {
            return static_cast<char>(character - 'a' + 'A');
        }
        return character;
    }
}

void Hud::Initialize()
{
    m_shader.LoadFromFiles(
        Assets::Get("shaders/hud.vert").string(),
        Assets::Get("shaders/hud.frag").string());

    glGenVertexArrays(1, &m_vertexArray);
    glGenBuffers(1, &m_vertexBuffer);

    glBindVertexArray(m_vertexArray);
    glBindBuffer(GL_ARRAY_BUFFER, m_vertexBuffer);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex2D),
        reinterpret_cast<const void*>(offsetof(Vertex2D, position)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex2D),
        reinterpret_cast<const void*>(offsetof(Vertex2D, color)));
    glBindVertexArray(0);

    m_vertices.reserve(60000);
}

void Hud::Begin(int width, int height)
{
    m_width = std::max(width, 1);
    m_height = std::max(height, 1);
    m_vertices.clear();
}

void Hud::End()
{
    if (m_vertices.empty() || m_vertexArray == 0)
    {
        return;
    }

    const GLboolean depthWasEnabled = glIsEnabled(GL_DEPTH_TEST);
    const GLboolean cullWasEnabled = glIsEnabled(GL_CULL_FACE);

    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    m_shader.Bind();
    m_shader.SetVec2("uViewport", glm::vec2(
        static_cast<float>(m_width),
        static_cast<float>(m_height)));

    glBindVertexArray(m_vertexArray);
    glBindBuffer(GL_ARRAY_BUFFER, m_vertexBuffer);
    glBufferData(
        GL_ARRAY_BUFFER,
        static_cast<GLsizeiptr>(m_vertices.size() * sizeof(Vertex2D)),
        m_vertices.data(),
        GL_DYNAMIC_DRAW);
    glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(m_vertices.size()));
    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    if (depthWasEnabled)
    {
        glEnable(GL_DEPTH_TEST);
    }
    if (cullWasEnabled)
    {
        glEnable(GL_CULL_FACE);
    }
    glDisable(GL_BLEND);
    m_vertices.clear();
}

void Hud::Text(
    float x,
    float y,
    const std::string& text,
    float pixelSize,
    const glm::vec4& color)
{
    float cursorX = x;
    for (char character : text)
    {
        PushGlyph(cursorX, y, character, pixelSize, color);
        cursorX += 6.0f * pixelSize;
    }
}

float Hud::TextWidth(const std::string& text, float pixelSize) const
{
    if (text.empty())
    {
        return 0.0f;
    }
    return (static_cast<float>(text.size()) * 6.0f - 1.0f) * pixelSize;
}

void Hud::Rect(float x, float y, float width, float height, const glm::vec4& color)
{
    PushQuad(
        {x, y},
        {x + width, y},
        {x + width, y + height},
        {x, y + height},
        color);
}

void Hud::Line(
    float x0,
    float y0,
    float x1,
    float y1,
    float thickness,
    const glm::vec4& color)
{
    const glm::vec2 start(x0, y0);
    const glm::vec2 end(x1, y1);
    glm::vec2 direction = end - start;
    const float length = glm::length(direction);
    if (length < 0.001f)
    {
        return;
    }
    direction /= length;

    const glm::vec2 normal(-direction.y, direction.x);
    const glm::vec2 offset = normal * (thickness * 0.5f);

    PushQuad(
        start + offset,
        end + offset,
        end - offset,
        start - offset,
        color);
}

void Hud::Circle(
    float centerX,
    float centerY,
    float radius,
    int segments,
    float thickness,
    const glm::vec4& color)
{
    const int count = std::max(segments, 8);
    for (int i = 0; i < count; ++i)
    {
        const float a0 = (static_cast<float>(i) / static_cast<float>(count)) * Math::TwoPi;
        const float a1 = (static_cast<float>(i + 1) / static_cast<float>(count)) * Math::TwoPi;
        Line(
            centerX + std::cos(a0) * radius,
            centerY + std::sin(a0) * radius,
            centerX + std::cos(a1) * radius,
            centerY + std::sin(a1) * radius,
            thickness,
            color);
    }
}

void Hud::PushQuad(
    const glm::vec2& topLeft,
    const glm::vec2& topRight,
    const glm::vec2& bottomRight,
    const glm::vec2& bottomLeft,
    const glm::vec4& color)
{
    m_vertices.push_back({topLeft, color});
    m_vertices.push_back({topRight, color});
    m_vertices.push_back({bottomRight, color});
    m_vertices.push_back({topLeft, color});
    m_vertices.push_back({bottomRight, color});
    m_vertices.push_back({bottomLeft, color});
}

void Hud::PushGlyph(
    float x,
    float y,
    char character,
    float pixelSize,
    const glm::vec4& color)
{
    const std::array<unsigned char, 7>* glyph = FindGlyph(character);
    if (glyph == nullptr)
    {
        return;
    }

    for (int row = 0; row < 7; ++row)
    {
        for (int column = 0; column < 5; ++column)
        {
            const unsigned char mask = static_cast<unsigned char>(1u << (4 - column));
            if (((*glyph)[row] & mask) != 0)
            {
                Rect(
                    x + static_cast<float>(column) * pixelSize,
                    y + static_cast<float>(row) * pixelSize,
                    pixelSize + 0.35f,
                    pixelSize + 0.35f,
                    color);
            }
        }
    }
}

const std::array<unsigned char, 7>* Hud::FindGlyph(char character)
{
    const auto& font = Font();
    const char normalized = NormalizeCharacter(character);
    const auto found = font.find(normalized);
    return found != font.end() ? &found->second : nullptr;
}
