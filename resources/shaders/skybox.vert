#version 410 core

layout (location = 0) in vec3 aPos;

uniform mat4 view;        // sin traslacion: mat4(mat3(view))
uniform mat4 projection;

out vec3 vDir;

void main() {
    // La posicion del cubo unitario ES la direccion de la vista.
    vDir = aPos;

    vec4 clip = projection * view * vec4(aPos, 1.0);
    // z = w  ->  despues de dividir por w, la profundidad queda en 1.0 (el far plane).
    gl_Position = clip.xyww;
}
