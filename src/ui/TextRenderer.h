#pragma once

#include <glm/glm.hpp>
#include <map>
#include <memory>
#include <string>

class Shader;

class TextRenderer {
public:
    TextRenderer(const std::string& fontPath, unsigned int pixelHeight = 48);
    ~TextRenderer();

    // Renders text in screen space (pixel coordinates, origin top-left) for
    // a `screenWidth` x `screenHeight` orthographic projection.
    void RenderText(const std::string& text, float x, float y, float scale,
                     const glm::vec3& color, int screenWidth, int screenHeight);

    // Width in pixels the given text would occupy at the given scale —
    // useful for centering.
    float MeasureWidth(const std::string& text, float scale) const;

    bool IsValid() const { return valid; }

private:
    struct Character {
        unsigned int textureID;
        glm::ivec2 size;
        glm::ivec2 bearing;
        long advance;
    };

    std::map<char, Character> characters;
    std::unique_ptr<Shader> shader;
    unsigned int vao = 0, vbo = 0;
    bool valid = false;
};
