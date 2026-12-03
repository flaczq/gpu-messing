#version 330 core

in vec3 FragPos;
in vec3 Color;

out vec4 FragColor;

void main() {
    float brightness = (Color.r + Color.g + Color.b) / 3.0;
    FragColor = vec4(Color * (1.0 - brightness), 1.0);
}