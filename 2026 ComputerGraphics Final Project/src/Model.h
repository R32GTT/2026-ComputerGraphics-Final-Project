#pragma once

#include "Mesh.h"
#include "Shader.h"
#include "Texture.h"

#include <glm/glm.hpp>

#include <cstdint>
#include <filesystem>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

struct ModelBounds
{
    glm::vec3 min{0.0f};
    glm::vec3 max{0.0f};
};

struct ModelMaterial
{
    glm::vec3 baseColor{1.0f};
    glm::vec3 emissive{0.0f};
    float opacity = 1.0f;
    float specularStrength = 0.35f;
    bool doubleSided = false;
    std::shared_ptr<Texture> albedo;
};

struct ModelNode
{
    std::string name;
    glm::mat4 local{1.0f};
    std::vector<std::uint32_t> meshIndices;
    std::vector<std::uint32_t> children;
    std::uint32_t parent = 0;
};

struct ModelMesh
{
    Mesh mesh;
    std::uint32_t materialIndex = 0;
    std::string name;
};

class Model
{
public:
    static std::shared_ptr<const Model> Load(const std::filesystem::path& path);

    const std::vector<ModelNode>& Nodes() const { return m_nodes; }
    const std::vector<ModelMesh>& Meshes() const { return m_meshes; }
    const std::vector<ModelMaterial>& Materials() const { return m_materials; }
    const ModelBounds& Bounds() const { return m_bounds; }
    std::uint32_t RootNode() const { return m_rootNode; }

private:
    Model() = default;

    std::uint32_t m_rootNode = 0;
    std::vector<ModelNode> m_nodes;
    std::vector<ModelMesh> m_meshes;
    std::vector<ModelMaterial> m_materials;
    ModelBounds m_bounds;
};

class ModelInstance
{
public:
    explicit ModelInstance(std::shared_ptr<const Model> model);

    void Draw(
        Shader& shader,
        const glm::mat4& worldTransform,
        float alpha,
        const glm::vec3& tint) const;

    const std::shared_ptr<const Model>& GetModel() const { return m_model; }

private:
    void UpdateGlobals();

    std::shared_ptr<const Model> m_model;
    std::vector<glm::mat4> m_nodeGlobals;
};

class ModelLibrary
{
public:
    std::shared_ptr<const Model> Load(const std::string& assetPath);
    void Clear();

private:
    std::unordered_map<std::string, std::shared_ptr<const Model>> m_cache;
};
