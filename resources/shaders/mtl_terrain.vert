#version 410 core

layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aUV;

uniform mat4 vTransform;
uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

// CreateTerrain baja el terreno (y - offset); aqui lo deshacemos para
// volver a la escala del pixel de perlin (0..255) y comparar con los umbrales.
uniform float uHeightOffset;

out vec3 vNormal;
out vec2 vUV;
out float vHeight;   // altura POR VERTICE; la GPU la interpola por pixel

void main() {
    vNormal = aNormal;
    vUV     = aUV;
    vHeight = aPos.y + uHeightOffset;
    gl_Position = projection * view * model * vec4(aPos, 1.0);
}