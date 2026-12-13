#include "perlin.h"
#include "glm/glm.hpp"
#include <cmath>

PerlinNoise::PerlinNoise(const unsigned int scale_, unsigned int octaves_,  float freq_, float amp_)
{

    scale = scale_;
    octaves = octaves_;
    freq = freq_;
    amp = amp_;

}

PerlinNoise::~PerlinNoise()
{
    free(pixels);
}

glm::vec2 PerlinNoise::randomGradient(int ix, int iy) {
    // No precomputed gradients mean this works for any number of grid coordinates
    const unsigned w = 8 * sizeof(unsigned);
    const unsigned s = w / 2; 
    unsigned a = ix, b = iy;
    a *= 3284157443;
 
    b ^= a << s | a >> w - s;
    b *= 1911520717;
 
    a ^= b << s | b >> w - s;
    a *= 2048419325;
    float random = a * (3.14159265 / ~(~0u >> 1)); // in [0, 2*Pi]
    
    // Create the vector from the angle
    glm::vec2 v;
    v.x = std::sin(random);
    v.y = std::cos(random);
 
    return v;
}

float PerlinNoise::dotGridGradient(int ix, int iy, float x, float y)
{
    glm::vec2 gradient = randomGradient(ix, iy);

    float dx = x - ix;
    float dy = y - iy;

    return (dx * gradient.x + dy * gradient.y);
}

float PerlinNoise::interpolate(float a0, float a1, float w)
{
    return (a1 - a0) * (3.0 - w * 2.0) * w * w + a0;
}

float PerlinNoise::Perlin(float x, float y)
{
    int x0 = floor(x);
    int y0 = floor(y);
    int x1 = x0 + 1;
    int y1 = y0 + 1;

    float sx = x - (float)x0;
    float sy = y - (float)y0;

    float n0 = dotGridGradient(x0, y0, x, y);
    float n1 = dotGridGradient(x1, y0, x, y);
    float ix0 = interpolate(n0, n1, sx);

    n0 = dotGridGradient(x0, y1, x, y);
    n1 = dotGridGradient(x1, y1, x, y);
    float ix1 = interpolate(n0, n1, sx);

    float value = interpolate(ix0, ix1, sy);

    return value;
}
  
// void PerlinNoise::GuardarPGM(const char* ruta, int width, int height)
// {
//     std::ofstream ofs(ruta, std::ios::binary);   // binary es importante
//     ofs << "P5\n" << width << " " << height << "\n255\n";

//     for (int y = 0; y < height; ++y)
//     {
//         for (int x = 0; x < width; ++x)
//         {
//             int index = (y * width + x) * 4;
//             unsigned char gris = pixels[index];
//             ofs.write(reinterpret_cast<const char*>(&gris), 1);
//         }
//     }
// }
    
float PerlinNoise::Height(double worldX, double worldY){

    float frequencie = freq;
    float amplitud = amp;

    float val = 0;

    for (int i = 0; i < octaves; i++)
    {
        val += Perlin(worldX * frequencie / scale, worldY * frequencie / scale) * amplitud;

        frequencie *= 2;
        amplitud /= 2;
    }

    // Contrast
    val *= 1.2;
    
    // Clipping
    if (val > 1.0f)
        val = 1.0f;
    else if (val < -1.0f)
        val = -1.0f;

    return val;
}   