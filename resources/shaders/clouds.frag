#version 410 core
// Variante de smoke.frag para nubes en el cielo:
//  - sale con alpha (1 - transmission) en vez de un fondo opaco,
//  - la luz viene del sol (uLightDir, en espacio LOCAL del cubo),
//  - termino ambiente para que la cara a contraluz no quede negra.

out vec4 FragColor;

in vec3 rayOrigin;   // camara en espacio local del cubo
in vec3 vLocalPos;   // posicion del fragmento en espacio local

uniform sampler3D uDensity;   // R32F, densidad ya bakeada en CPU (Renderer::Init)
uniform vec3 uLightDir;       // hacia el sol, espacio local, normalizado
uniform vec3 uLightColor;
uniform vec3 uAmbient;

#define PI 3.14159265359

bool intersectBox(vec3 orig, vec3 dir, out float tNear, out float tFar) {
    vec3 ta = (vec3(-0.5) - orig) / dir;
    vec3 tb = (vec3( 0.5) - orig) / dir;
    vec3 t1 = min(ta, tb);
    vec3 t2 = max(ta, tb);
    tNear = max(t1.x, max(t1.y, t1.z));
    tFar  = min(t2.x, min(t2.y, t2.z));
    return tFar > 0.0 && tNear < tFar;
}

float phase(float g, float cosTheta) {
    float denom = 1.0 + g * g - 2.0 * g * cosTheta;
    return (1.0 / (4.0 * PI)) * (1.0 - g * g) / (denom * sqrt(denom));
}

float ign(vec2 q) {
    return fract(52.9829189 * fract(dot(q, vec2(0.06711056, 0.00583715))));
}

float density(vec3 pos) {
    return texture(uDensity, pos + 0.5).r;   // local [-0.5,0.5] -> uvw [0,1]
}

const int LIGHT_STEPS = 6;

void main()
{
    vec3 ray_dir = normalize(vLocalPos - rayOrigin);

    float tNear, tFar;
    if (!intersectBox(rayOrigin, ray_dir, tNear, tFar)) discard;
    tNear = max(tNear, 0.0);   // la camara puede estar dentro del cubo

    float sigma_a = 2.0;
    float sigma_s = 8.0;
    float sigma_t = sigma_a + sigma_s;

    float step_size = 0.03;
    int   ns = max(1, int(ceil((tFar - tNear) / step_size)));
    step_size = (tFar - tNear) / float(ns);

    // Mezcla de dos lobulos: brillo fuerte hacia el sol + algo de retro-dispersion.
    float cosT = dot(ray_dir, uLightDir);
    float ph = mix(phase(-0.2, cosT), phase(0.7, cosT), 0.6);

    float transmission = 1.0;
    vec3  result       = vec3(0.0);

    float jitter = ign(gl_FragCoord.xy);

    for (int n = 0; n < ns; ++n) {
        float t   = tNear + step_size * (float(n) + jitter);
        vec3  pos = rayOrigin + ray_dir * t;

        float d = density(pos);
        if (d <= 0.0) continue;

        float lNear, lFar;
        float lightAtten = 1.0;
        if (intersectBox(pos, uLightDir, lNear, lFar)) {
            float l_step = lFar / float(LIGHT_STEPS);
            float tau    = 0.0;
            for (int m = 0; m < LIGHT_STEPS; ++m) {
                vec3 lpos = pos + uLightDir * l_step * (float(m) + 0.5);
                tau += density(lpos) * l_step;
            }
            lightAtten = exp(-tau * sigma_t);
        }

        vec3 inScatter = uLightColor * lightAtten * ph + uAmbient;
        result += transmission * d * sigma_s * inScatter * step_size;

        transmission *= exp(-d * sigma_t * step_size);
        if (transmission < 0.01) break;   // ya es opaco: no sigas marchando
    }

    // Alpha premultiplicado: blend con (GL_ONE, GL_ONE_MINUS_SRC_ALPHA)
    FragColor = vec4(result, 1.0 - transmission);
}
