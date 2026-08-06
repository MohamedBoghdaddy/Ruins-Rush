#pragma once
#ifndef TEXTURE_H
#define TEXTURE_H

#include <string>
#include <memory>
#include <unordered_map>

class Texture {
public:
    static std::shared_ptr<Texture> Load(const std::string& path);

    ~Texture();

    void Bind(unsigned int unit = 0) const;
    unsigned int GetID() const { return id; }

private:
    Texture() = default;
    bool LoadFromFile(const std::string& path);

    unsigned int id = 0;
    int width = 0, height = 0, channels = 0;

    static std::unordered_map<std::string, std::shared_ptr<Texture>> cache;
};

#endif
