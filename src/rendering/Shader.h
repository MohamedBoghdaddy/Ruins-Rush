#pragma once
#ifndef SHADER_H
#define SHADER_H

#include <glm/glm.hpp>
#include <string>
#include <unordered_map>

class Shader {
public:
    Shader(const std::string& vertexPath, const std::string& fragmentPath);
    ~Shader();

    void use() const;
    void Use() const;  // Uppercase alias for MVP compatibility
    unsigned int getProgram() const { return _program; }

    // Uniform setters (lowercase)
    void setFloat(const std::string& name, float value);
    void setInt(const std::string& name, int value);
    void setVec2(const std::string& name, const glm::vec2& value);
    void setVec3(const std::string& name, const glm::vec3& value);
    void setVec4(const std::string& name, const glm::vec4& value);
    void setMat4(const std::string& name, const glm::mat4& value);
    void setMat3(const std::string& name, const glm::mat3& value);
    void setBool(const std::string& name, bool value);

    // Uppercase aliases for MVP compatibility
    void SetVec3(const std::string& name, const glm::vec3& value);
    void SetMat4(const std::string& name, const glm::mat4& value);

private:
    unsigned int _program;
    mutable std::unordered_map<std::string, int> _uniformCache;

    int getUniformLocation(const std::string& name);
    static unsigned int compileShader(const std::string& source, unsigned int type);
};

#endif // SHADER_H
