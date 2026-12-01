#pragma once

#include "GL.h"

#include <glm/glm.hpp>

#include <string>
#include <unordered_map>

class Shader
{
public:
    Shader() = default;
    ~Shader();

    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;

    void LoadFromFiles(const std::string& vertexPath, const std::string& fragmentPath);

    void Bind() const;
    static void Unbind();

    void SetBool(const std::string& name, bool value) const;
    void SetInt(const std::string& name, int value) const;
    void SetFloat(const std::string& name, float value) const;
    void SetVec2(const std::string& name, const glm::vec2& value) const;
    void SetVec3(const std::string& name, const glm::vec3& value) const;
    void SetVec4(const std::string& name, const glm::vec4& value) const;
    void SetMat3(const std::string& name, const glm::mat3& value) const;
    void SetMat4(const std::string& name, const glm::mat4& value) const;

private:
    GLint UniformLocation(const std::string& name) const;
    static std::string ReadFile(const std::string& path);
    static GLuint Compile(GLenum type, const std::string& source, const std::string& debugName);

    GLuint m_program = 0;
    mutable std::unordered_map<std::string, GLint> m_uniformLocations;
};
