#version 410 core

in vec3 vNormal;
in vec2 vUV;
in float vHeight;
out vec4 FragColor;

uniform vec3  uKd;
uniform vec3  uKa;
uniform vec3  uKe;
uniform float ud;
uniform int   uIllum;


uniform vec3 uSunDir;
uniform vec3 uSunColor;

uniform vec3 uIa;

void main() {

    vec3 base = uKd;

      if (vHeight < 120.0)
    {
        base = vec3(0.25f, 0.4f, 0.15f);
    }
    else if (vHeight > 130.0 && vHeight < 175.0)
    {
         base = vec3(0.55f, 0.15f, 0.15f);
    }
    else if (vHeight > 185.0)
    {
        base = vec3(1.0f, 1.0f, 1.0f);
    }
    else
    {
        base = vec3(0.75f, 0.75f, 0.25f);
    }

    vec3 color = base + uKe;

    if (uIllum >= 1) {
        vec3 amb = uKa;
        color += amb * uIa;
    }

    vec3  N    = normalize(vNormal);
    float diff = max(dot(N, normalize(uSunDir)), 0.0);
    vec3 luz = uSunColor * diff;
    color += uKd * luz;

    FragColor = vec4(color, ud);
    
}