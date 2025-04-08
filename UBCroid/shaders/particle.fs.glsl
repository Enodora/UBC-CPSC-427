#version 330 core
out vec4 color;
uniform vec3 forceColor;

void main() {
    color = vec4(forceColor, 1.0);
}