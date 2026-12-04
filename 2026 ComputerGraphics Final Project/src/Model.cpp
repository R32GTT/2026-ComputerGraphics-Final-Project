#include "Model.h"

#include "Assets.h"

#include <assimp/cimport.h>
#include <assimp/material.h>
#include <assimp/postprocess.h>
#include <assimp/scene.h>

#include <algorithm>
#include <cctype>
#include <cfloat>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <unordered_map>

namespace
{
    glm::mat4 ToGlm(const aiMatrix4x4& matrix)
    {
        return glm::mat4(
            matrix.a1, matrix.b1, matrix.c1, matrix.d1,
            matrix.a2, matrix.b2, matrix.c2, matrix.d2,
            matrix.a3, matrix.b3, matrix.c3, matrix.d3,
            matrix.a4, matrix.b4, matrix.c4, matrix.d4);
    }

    glm::vec3 ToGlm(const aiColor4D& color)
    {
        return glm::vec3(color.r, color.g, color.b);
    }

    std::string ToLower(std::string value)
    {
        std::transform(
            value.begin(),
            value.end(),
            value.begin(),
            [](unsigned char character)
            {
                return static_cast<char>(std::tolower(character));
            });
        return value;
    }

    std::shared_ptr<Texture> LoadEmbeddedTexture(
        const aiScene* scene,
        const aiString& reference,
        std::unordered_map<std::string, std::shared_ptr<Texture>>& cache)
    {
        const std::string name = reference.C_Str();
        if (name.empty() || name[0] != '*')
        {
            return nullptr;
        }

        const int index = std::atoi(name.c_str() + 1);
        if (index < 0 || static_cast<unsigned>(index) >= scene->mNumTextures)
        {
            return nullptr;
        }

        const std::string key = "embedded:" + std::to_string(index);
        const auto existing = cache.find(key);
        if (existing != cache.end())
        {
            return existing->second;
        }

        const aiTexture* texture = scene->mTextures[index];
        if (texture == nullptr || texture->mHeight != 0)
        {
            std::cerr << "[Model] Unsupported uncompressed embedded texture " << name << '\n';
            return nullptr;
        }

        std::shared_ptr<Texture> loaded = Texture::LoadFromMemory(
            reinterpret_cast<const unsigned char*>(texture->pcData),
            static_cast<int>(texture->mWidth),
            true);
        cache.emplace(key, loaded);
        return loaded;
    }

    std::shared_ptr<Texture> ResolveTexture(
        const aiScene* scene,
        const std::filesystem::path& modelDirectory,
        const aiString& reference,
        std::unordered_map<std::string, std::shared_ptr<Texture>>& cache)
    {
        if (const std::shared_ptr<Texture> embedded = LoadEmbeddedTexture(scene, reference, cache))
        {
            return embedded;
        }

        const std::filesystem::path referenced(reference.C_Str());
        if (referenced.empty())
        {
            return nullptr;
        }

        std::vector<std::filesystem::path> candidates;
        if (referenced.is_absolute())
        {
            candidates.push_back(referenced);
        }
        else
        {
            candidates.push_back(modelDirectory / referenced);
            candidates.push_back(modelDirectory / referenced.filename());
            candidates.push_back(modelDirectory / "textures" / referenced.filename());
            candidates.push_back(Assets::Root() / "assets" / referenced);
            candidates.push_back(
                Assets::Root() / "assets" / "textures" / referenced.filename());
        }

        std::error_code error;
        for (const std::filesystem::path& candidate : candidates)
        {
            if (!std::filesystem::is_regular_file(candidate, error))
            {
                continue;
            }

            const std::string key =
                std::filesystem::absolute(candidate, error).lexically_normal().string();
            const auto existing = cache.find(key);
            if (existing != cache.end())
            {
                return existing->second;
            }

            std::shared_ptr<Texture> loaded = Texture::LoadFromFile(candidate, true);
            cache.emplace(key, loaded);
            return loaded;
        }

        const std::string wanted = ToLower(referenced.filename().string());
        for (const std::filesystem::directory_entry& entry :
             std::filesystem::recursive_directory_iterator(modelDirectory, error))
        {
            if (!entry.is_regular_file(error))
            {
                continue;
            }

            if (ToLower(entry.path().filename().string()) != wanted)
            {
                continue;
            }

            std::shared_ptr<Texture> loaded = Texture::LoadFromFile(entry.path(), true);
            cache.emplace(entry.path().string(), loaded);
            return loaded;
        }

        std::cerr << "[Model] Missing texture: " << reference.C_Str() << '\n';
        return nullptr;
    }

    ModelMaterial BuildMaterial(
        const aiScene* scene,
        const aiMaterial* material,
        const std::filesystem::path& modelDirectory,
        std::unordered_map<std::string, std::shared_ptr<Texture>>& textureCache)
    {
        ModelMaterial result;

        aiColor4D color(1.0f, 1.0f, 1.0f, 1.0f);
        if (aiGetMaterialColor(material, AI_MATKEY_BASE_COLOR, &color) != AI_SUCCESS)
        {
            aiGetMaterialColor(material, AI_MATKEY_COLOR_DIFFUSE, &color);
        }
        result.baseColor = ToGlm(color);

        aiColor4D emissive(0.0f, 0.0f, 0.0f, 1.0f);
        if (aiGetMaterialColor(material, AI_MATKEY_COLOR_EMISSIVE, &emissive) == AI_SUCCESS)
        {
            result.emissive = ToGlm(emissive);
        }

        float opacity = 1.0f;
        if (aiGetMaterialFloat(material, AI_MATKEY_OPACITY, &opacity) == AI_SUCCESS)
        {
            result.opacity = std::clamp(opacity, 0.0f, 1.0f);
        }

        aiColor4D specular(0.0f, 0.0f, 0.0f, 1.0f);
        if (aiGetMaterialColor(material, AI_MATKEY_COLOR_SPECULAR, &specular) == AI_SUCCESS)
        {
            result.specularStrength = std::clamp(
                std::max(specular.r, std::max(specular.g, specular.b)),
                0.0f,
                1.0f);
        }

        int twoSided = 0;
        if (aiGetMaterialInteger(material, AI_MATKEY_TWOSIDED, &twoSided) == AI_SUCCESS)
        {
            result.doubleSided = twoSided != 0;
        }

        aiString texturePath;
        aiReturn textureResult =
            aiGetMaterialTexture(material, aiTextureType_BASE_COLOR, 0, &texturePath);
        if (textureResult != AI_SUCCESS)
        {
            textureResult =
                aiGetMaterialTexture(material, aiTextureType_DIFFUSE, 0, &texturePath);
        }
        if (textureResult == AI_SUCCESS)
        {
            result.albedo = ResolveTexture(scene, modelDirectory, texturePath, textureCache);
        }

        return result;
    }

    void ComputeNodeGlobals(
        const std::vector<ModelNode>& nodes,
        std::size_t nodeIndex,
        const glm::mat4& parent,
        std::vector<glm::mat4>& globals)
    {
        globals[nodeIndex] = parent * nodes[nodeIndex].local;
        for (const std::uint32_t child : nodes[nodeIndex].children)
        {
            ComputeNodeGlobals(nodes, child, globals[nodeIndex], globals);
        }
    }
}

std::shared_ptr<const Model> Model::Load(const std::filesystem::path& path)
{
    constexpr unsigned int flags =
        aiProcess_Triangulate |
        aiProcess_FlipUVs |
        aiProcess_JoinIdenticalVertices |
        aiProcess_GenSmoothNormals |
        aiProcess_ValidateDataStructure |
        aiProcess_ImproveCacheLocality |
        aiProcess_FindInvalidData;

    std::unique_ptr<const aiScene, decltype(&aiReleaseImport)> scene(
        aiImportFile(path.string().c_str(), flags),
        &aiReleaseImport);
    if (!scene)
    {
        std::cerr << "[Model] Failed to load " << path.string()
                  << ": " << aiGetErrorString() << '\n';
        return nullptr;
    }

    std::shared_ptr<Model> model(new Model());
    std::unordered_map<std::string, std::shared_ptr<Texture>> textureCache;

    std::function<std::uint32_t(const aiNode*, std::uint32_t)> addNode =
        [&](const aiNode* node, std::uint32_t parent)
    {
        const std::uint32_t index = static_cast<std::uint32_t>(model->m_nodes.size());
        ModelNode converted;
        converted.name = node->mName.C_Str();
        converted.local = ToGlm(node->mTransformation);
        converted.parent = parent;
        converted.meshIndices.reserve(node->mNumMeshes);
        for (unsigned int meshIndex = 0; meshIndex < node->mNumMeshes; ++meshIndex)
        {
            converted.meshIndices.push_back(node->mMeshes[meshIndex]);
        }
        model->m_nodes.push_back(std::move(converted));

        for (unsigned int childIndex = 0; childIndex < node->mNumChildren; ++childIndex)
        {
            const std::uint32_t child = addNode(node->mChildren[childIndex], index);
            model->m_nodes[index].children.push_back(child);
        }

        return index;
    };

    if (scene->mRootNode != nullptr)
    {
        model->m_rootNode = addNode(scene->mRootNode, 0);
    }

    std::vector<glm::mat4> nodeGlobals(model->m_nodes.size(), glm::mat4(1.0f));
    if (!model->m_nodes.empty())
    {
        ComputeNodeGlobals(model->m_nodes, model->m_rootNode, glm::mat4(1.0f), nodeGlobals);
    }

    glm::vec3 boundsMin(FLT_MAX);
    glm::vec3 boundsMax(-FLT_MAX);
    bool hasBounds = false;
    for (std::size_t nodeIndex = 0; nodeIndex < model->m_nodes.size(); ++nodeIndex)
    {
        for (const std::uint32_t meshIndex : model->m_nodes[nodeIndex].meshIndices)
        {
            if (meshIndex >= scene->mNumMeshes)
            {
                continue;
            }

            const aiMesh* mesh = scene->mMeshes[meshIndex];
            for (unsigned int vertexIndex = 0; vertexIndex < mesh->mNumVertices; ++vertexIndex)
            {
                const aiVector3D& position = mesh->mVertices[vertexIndex];
                const glm::vec3 transformed =
                    glm::vec3(nodeGlobals[nodeIndex] * glm::vec4(position.x, position.y, position.z, 1.0f));
                boundsMin = glm::min(boundsMin, transformed);
                boundsMax = glm::max(boundsMax, transformed);
                hasBounds = true;
            }
        }
    }
    if (hasBounds)
    {
        model->m_bounds.min = boundsMin;
        model->m_bounds.max = boundsMax;
    }

    model->m_materials.reserve(scene->mNumMaterials);
    for (unsigned int materialIndex = 0; materialIndex < scene->mNumMaterials; ++materialIndex)
    {
        model->m_materials.push_back(BuildMaterial(
            scene.get(),
            scene->mMaterials[materialIndex],
            path.parent_path(),
            textureCache));
    }

    model->m_meshes.reserve(scene->mNumMeshes);
    for (unsigned int meshIndex = 0; meshIndex < scene->mNumMeshes; ++meshIndex)
    {
        const aiMesh* mesh = scene->mMeshes[meshIndex];

        std::vector<Vertex> vertices;
        vertices.reserve(mesh->mNumVertices);
        for (unsigned int vertexIndex = 0; vertexIndex < mesh->mNumVertices; ++vertexIndex)
        {
            const aiVector3D& position = mesh->mVertices[vertexIndex];
            const aiVector3D normal =
                mesh->mNormals != nullptr ? mesh->mNormals[vertexIndex] : aiVector3D(0.0f, 1.0f, 0.0f);

            glm::vec3 color(1.0f);
            if (mesh->mColors[0] != nullptr)
            {
                const aiColor4D& vertexColor = mesh->mColors[0][vertexIndex];
                color = glm::vec3(vertexColor.r, vertexColor.g, vertexColor.b);
            }

            glm::vec2 texCoord(0.0f);
            if (mesh->mTextureCoords[0] != nullptr)
            {
                const aiVector3D& coordinate = mesh->mTextureCoords[0][vertexIndex];
                texCoord = glm::vec2(coordinate.x, coordinate.y);
            }

            vertices.push_back({glm::vec3(position.x, position.y, position.z),
                                glm::vec3(normal.x, normal.y, normal.z),
                                color,
                                texCoord});
        }

        std::vector<std::uint32_t> indices;
        indices.reserve(mesh->mNumFaces * 3);
        for (unsigned int faceIndex = 0; faceIndex < mesh->mNumFaces; ++faceIndex)
        {
            const aiFace& face = mesh->mFaces[faceIndex];
            if (face.mNumIndices != 3)
            {
                continue;
            }

            indices.push_back(face.mIndices[0]);
            indices.push_back(face.mIndices[1]);
            indices.push_back(face.mIndices[2]);
        }

        const std::uint32_t materialIndex =
            mesh->mMaterialIndex < model->m_materials.size() ? mesh->mMaterialIndex : 0;
        model->m_meshes.push_back(ModelMesh{
            Mesh(std::move(vertices), std::move(indices), GL_TRIANGLES),
            materialIndex,
            mesh->mName.C_Str()});
    }

    std::cout << "[Model] " << path.string() << ": "
              << model->m_nodes.size() << " nodes, "
              << model->m_meshes.size() << " meshes, "
              << model->m_materials.size() << " materials\n";
    std::cout << "[Model] Bounds min=(" << model->m_bounds.min.x << ", "
              << model->m_bounds.min.y << ", " << model->m_bounds.min.z
              << ") max=(" << model->m_bounds.max.x << ", "
              << model->m_bounds.max.y << ", " << model->m_bounds.max.z << ")\n";

    return model;
}

ModelInstance::ModelInstance(std::shared_ptr<const Model> model)
    : m_model(std::move(model))
{
    if (m_model)
    {
        m_nodeGlobals.resize(m_model->Nodes().size(), glm::mat4(1.0f));
        UpdateGlobals();
    }
}

void ModelInstance::UpdateGlobals()
{
    if (!m_model || m_model->Nodes().empty())
    {
        return;
    }

    std::function<void(std::uint32_t, const glm::mat4&)> update =
        [&](std::uint32_t nodeIndex, const glm::mat4& parent)
    {
        const ModelNode& node = m_model->Nodes()[nodeIndex];
        m_nodeGlobals[nodeIndex] = parent * node.local;
        for (const std::uint32_t child : node.children)
        {
            update(child, m_nodeGlobals[nodeIndex]);
        }
    };

    update(m_model->RootNode(), glm::mat4(1.0f));
}

void ModelInstance::Draw(
    Shader& shader,
    const glm::mat4& worldTransform,
    float alpha,
    const glm::vec3& tint) const
{
    if (!m_model || m_nodeGlobals.empty())
    {
        return;
    }

    bool cullingEnabled = true;
    for (std::size_t nodeIndex = 0; nodeIndex < m_model->Nodes().size(); ++nodeIndex)
    {
        const ModelNode& node = m_model->Nodes()[nodeIndex];
        for (const std::uint32_t meshIndex : node.meshIndices)
        {
            if (meshIndex >= m_model->Meshes().size())
            {
                continue;
            }

            const ModelMesh& mesh = m_model->Meshes()[meshIndex];
            const ModelMaterial& material = m_model->Materials()[mesh.materialIndex];

            if (material.doubleSided && cullingEnabled)
            {
                glDisable(GL_CULL_FACE);
                cullingEnabled = false;
            }
            else if (!material.doubleSided && !cullingEnabled)
            {
                glEnable(GL_CULL_FACE);
                cullingEnabled = true;
            }

            const glm::mat4 model = worldTransform * m_nodeGlobals[nodeIndex];
            shader.SetMat4("uModel", model);
            shader.SetMat3("uNormalMatrix", glm::transpose(glm::inverse(glm::mat3(model))));
            shader.SetVec3("uBaseColor", tint * material.baseColor);
            shader.SetVec3("uEmissive", material.emissive);
            shader.SetFloat("uSpecularStrength", material.specularStrength);
            shader.SetFloat("uAlpha", std::clamp(alpha * material.opacity, 0.0f, 1.0f));
            shader.SetBool("uUseLighting", true);

            if (material.albedo)
            {
                material.albedo->Bind(0);
                shader.SetInt("uAlbedo", 0);
                shader.SetBool("uHasAlbedo", true);
            }
            else
            {
                shader.SetBool("uHasAlbedo", false);
            }

            mesh.mesh.Draw();
        }
    }

    if (!cullingEnabled)
    {
        glEnable(GL_CULL_FACE);
    }
}

std::shared_ptr<const Model> ModelLibrary::Load(const std::string& assetPath)
{
    std::filesystem::path path(assetPath);
    if (path.is_relative())
    {
        path = Assets::Get(path);
    }

    std::error_code error;
    path = std::filesystem::absolute(path, error).lexically_normal();
    const std::string key = path.string();

    const auto existing = m_cache.find(key);
    if (existing != m_cache.end())
    {
        return existing->second;
    }

    std::shared_ptr<const Model> model = Model::Load(path);
    if (model)
    {
        m_cache.emplace(key, model);
    }
    return model;
}

void ModelLibrary::Clear()
{
    m_cache.clear();
}
