#version 330 core
layout(location = 0) in vec2 pos;
uniform mat4 projection;
uniform vec2 rectPos;
uniform vec2 rectSize;

void main() {
    vec2 world = rectPos + pos * rectSize;
    gl_Position = projection * vec4(world, 0.0, 1.0);
}
