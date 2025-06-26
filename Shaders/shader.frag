#version 450

layout(set = 0, binding = 0) buffer BitsetData {
    uint bitset[];
};

layout(set = 0, binding = 1) uniform GridInfo {
    int gridWidth;
    int gridHeight;
};

layout(location = 0) in vec2 fragTexCoord; // Input texture coordinates
layout(location = 0) out vec4 fragColor;   // Output fragment color

void main() {
    ivec2 coord = ivec2(round(fragTexCoord * vec2(gridWidth, gridHeight)));

    int index = coord.y * gridWidth + coord.x;
    int wordIndex = index / 32;
    int bitPosition = index % 32;

    uint word = bitset[wordIndex];
    uint bit = (word >> bitPosition) & 1u;

    fragColor = bit == 1u ? vec4(1.0) : vec4(0.0);
}