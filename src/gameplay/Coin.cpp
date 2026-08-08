#include "Coin.h"
#include "../rendering/Shader.h"
#include "../rendering/Geometry.h"
#include <glm/gtc/matrix_transform.hpp>

void Coin::Draw(Shader& shader) {
    glm::mat4 model = glm::translate(glm::mat4(1.0f), position);
    model = glm::rotate(model, glm::radians(rotation), glm::vec3(0.0f, 1.0f, 0.0f));
    model = glm::scale(model, glm::vec3(0.6f, 0.2f, 0.6f)); // bigger, more visible coin

    Geometry::DrawSphere(model, shader, glm::vec3(1.0f, 0.8f, 0.0f)); // Gold
}
