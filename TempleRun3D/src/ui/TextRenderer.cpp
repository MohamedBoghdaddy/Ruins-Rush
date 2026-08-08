#include "TextRenderer.h"
#include "../rendering/Shader.h"
#include <glad/glad.h>
#include <glm/gtc/matrix_transform.hpp>

#include <ft2build.h>
#include FT_FREETYPE_H

#include <iostream>

TextRenderer::TextRenderer(const std::string& fontPath, unsigned int pixelHeight) {
    shader = std::make_unique<Shader>("shaders/text.vert", "shaders/text.frag");

    FT_Library ft;
    if (FT_Init_FreeType(&ft)) {
        std::cerr << "[TextRenderer] Could not init FreeType" << std::endl;
        return;
    }

    FT_Face face;
    if (FT_New_Face(ft, fontPath.c_str(), 0, &face)) {
        std::cerr << "[TextRenderer] Failed to load font: " << fontPath << std::endl;
        FT_Done_FreeType(ft);
        return;
    }

    FT_Set_Pixel_Sizes(face, 0, pixelHeight);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    for (unsigned char c = 0; c < 128; ++c) {
        if (FT_Load_Char(face, c, FT_LOAD_RENDER)) {
            continue;
        }

        unsigned int texture;
        glGenTextures(1, &texture);
        glBindTexture(GL_TEXTURE_2D, texture);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RED,
                     face->glyph->bitmap.width, face->glyph->bitmap.rows,
                     0, GL_RED, GL_UNSIGNED_BYTE, face->glyph->bitmap.buffer);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        characters[c] = {
            texture,
            glm::ivec2(face->glyph->bitmap.width, face->glyph->bitmap.rows),
            glm::ivec2(face->glyph->bitmap_left, face->glyph->bitmap_top),
            (long)face->glyph->advance.x
        };
    }

    glBindTexture(GL_TEXTURE_2D, 0);
    FT_Done_Face(face);
    FT_Done_FreeType(ft);

    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(float) * 6 * 4, nullptr, GL_DYNAMIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    valid = !characters.empty();
    std::cout << "[TextRenderer] Loaded font " << fontPath << " with " << characters.size() << " glyphs" << std::endl;
}

TextRenderer::~TextRenderer() {
    for (auto& [ch, c] : characters) {
        glDeleteTextures(1, &c.textureID);
    }
    if (vbo) glDeleteBuffers(1, &vbo);
    if (vao) glDeleteVertexArrays(1, &vao);
}

float TextRenderer::MeasureWidth(const std::string& text, float scale) const {
    float width = 0.0f;
    for (char c : text) {
        auto it = characters.find(c);
        if (it == characters.end()) continue;
        width += (it->second.advance >> 6) * scale;
    }
    return width;
}

void TextRenderer::RenderText(const std::string& text, float x, float y, float scale,
                               const glm::vec3& color, int screenWidth, int screenHeight) {
    if (!valid) return;

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_DEPTH_TEST);

    shader->use();
    glm::mat4 projection = glm::ortho(0.0f, (float)screenWidth, 0.0f, (float)screenHeight);
    shader->setMat4("projection", projection);
    shader->setVec3("textColor", color);
    shader->setInt("text", 0);
    glActiveTexture(GL_TEXTURE0);
    glBindVertexArray(vao);

    // FreeType/screen Y grows downward from the top in our convention, but
    // glm::ortho here has Y growing upward from 0 like normal GL, so we
    // flip by treating `y` as distance from the top.
    float originY = (float)screenHeight - y;

    for (char c : text) {
        auto it = characters.find(c);
        if (it == characters.end()) continue;
        const Character& ch = it->second;

        float xpos = x + ch.bearing.x * scale;
        float ypos = originY - (ch.size.y - ch.bearing.y) * scale - ch.size.y * scale;

        float w = ch.size.x * scale;
        float h = ch.size.y * scale;

        float vertices[6][4] = {
            { xpos,     ypos + h, 0.0f, 0.0f },
            { xpos,     ypos,     0.0f, 1.0f },
            { xpos + w, ypos,     1.0f, 1.0f },

            { xpos,     ypos + h, 0.0f, 0.0f },
            { xpos + w, ypos,     1.0f, 1.0f },
            { xpos + w, ypos + h, 1.0f, 0.0f },
        };

        glBindTexture(GL_TEXTURE_2D, ch.textureID);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
        glDrawArrays(GL_TRIANGLES, 0, 6);

        x += (ch.advance >> 6) * scale;
    }

    glBindVertexArray(0);
    glBindTexture(GL_TEXTURE_2D, 0);
    glEnable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);
}
