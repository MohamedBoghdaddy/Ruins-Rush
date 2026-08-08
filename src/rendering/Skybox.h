#pragma once

#include <glm/glm.hpp>
#include <memory>
#include <string>
#include <vector>

class Shader;
class Texture;
class Camera;

// A handful of named environment textures (day/desert/mountain/night) drawn
// as a giant inverted sphere centered on the camera, cross-faded based on
// how far the player has run — this drives the "day -> desert -> mountains
// -> night" environment progression.
class Skybox {
public:
    Skybox();
    ~Skybox();

    void AddZone(const std::string& texturePath);
    void Draw(Camera& camera, const glm::mat4& projection, float distanceMeters, float zoneLength);

private:
    std::unique_ptr<Shader> shader;
    std::vector<std::shared_ptr<Texture>> zoneTextures;

    unsigned int vao = 0, vbo = 0, ebo = 0;
    unsigned int indexCount = 0;

    void BuildSphere();
};
