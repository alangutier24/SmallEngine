#version 410 core

in vec3 vDir;
out vec4 FragColor;

uniform vec3 uSunDir;      // normalizado, apunta HACIA el sol
uniform vec3 uZenith;      // color arriba
uniform vec3 uHorizon;     // color en el horizonte
uniform vec3 uGround;      // color debajo del horizonte
uniform vec3 uSunColor;

void main() {
    vec3 dir = normalize(vDir);
    float h = dir.y;                       // -1 abajo, 0 horizonte, 1 arriba

    // Degradado del cielo: horizonte -> cenit (pow para que el horizonte sea mas ancho)
    vec3 sky = mix(uHorizon, uZenith, pow(max(h, 0.0), 0.5));

    // Debajo del horizonte: se funde rapido hacia el color del suelo
    vec3 ground = mix(uHorizon, uGround, smoothstep(0.0, 0.15, -h));
    vec3 color = h >= 0.0 ? sky : ground;

    // Sol: disco + halo
    float s = max(dot(dir, normalize(uSunDir)), 0.0);
    float disk = smoothstep(0.9995, 0.9998, s);
    float glow = pow(s, 64.0) * 0.6 + pow(s, 8.0) * 0.15;
    color += uSunColor * (disk + glow);

    FragColor = vec4(color, 1.0);
}
