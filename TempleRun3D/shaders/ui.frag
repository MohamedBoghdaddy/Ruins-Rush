#version 330 core
uniform vec4 color; // rgba, alpha < 1 for the transparent navbar look
out vec4 FragColor;

void main() {
    FragColor = color;
}
