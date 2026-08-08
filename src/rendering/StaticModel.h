#pragma once

#include <glm/glm.hpp>
#include <string>
#include <memory>
#include <unordered_map>

class Shader;
class Texture;

// Assimp-backed static mesh loader/renderer. Loads positions, normals and
// UVs so it works with the project's lit + textured shader.
class StaticModel {
public:
    // Loads (and caches) a model by path. Returns nullptr on failure.
    static std::shared_ptr<StaticModel> Load(const std::string& path);

    ~StaticModel();

    // texture == nullptr draws with a flat objectColor instead.
    void Draw(Shader& shader, const glm::mat4& modelMatrix, const glm::vec3& color,
              std::shared_ptr<Texture> texture = nullptr) const;

    float GetBoundingRadius() const { return boundingRadius; }
    glm::vec3 GetCenter() const { return center; }
    float GetHeight() const { return height; }

private:
    StaticModel() = default;
    bool LoadFromFile(const std::string& path);

    unsigned int vao = 0, vbo = 0, ebo = 0;
    unsigned int indexCount = 0;
    float boundingRadius = 1.0f;
    float height = 1.0f;
    glm::vec3 center{0.0f};

    static std::unordered_map<std::string, std::shared_ptr<StaticModel>> cache;
};
