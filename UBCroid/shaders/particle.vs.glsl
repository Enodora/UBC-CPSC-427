#version 330 core
in vec3 in_position;
in vec3 instancePos; // x, y, size

uniform mat3 projection;
out vec2 texcoord;

void main() {
    vec2 pos = instancePos.xy + (in_position.xy * instancePos.z);
    gl_Position = vec4(projection * vec3(pos, 1.0), 1.0);
    texcoord = vec2(0); // Not used but required for linkage
}