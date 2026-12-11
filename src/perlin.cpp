#include "perlin.h"
#include "glm/glm.hpp"
#include <cmath>

PerlinNoise::PerlinNoise(const unsigned int size, const unsigned int windowWidth, const unsigned int windowHeight)
{
    pixels = new glm::int8[windowWidth * windowHeight * 4];
 
    for (int x = 0; x < windowWidth; x++)
    {
        for (int y = 0; y < windowHeight; y++)
        {
            int index = (y * windowWidth + x) * 4;
 
            
            float val = 0;
 
            float freq = 1;
            float amp = 1;
 
            for (int i = 0; i < 12; i++)
            {
                val += Perlin(x * freq / size, y * freq / size) * amp;
 
                freq *= 2;
                amp /= 2;
 
            }
 
            // Contrast
            val *= 1.2;
            
            // Clipping
            if (val > 1.0f)
                val = 1.0f;
            else if (val < -1.0f)
                val = -1.0f;
 
            // Convert 1 to -1 into 255 to 0
            int color = (int)(((val + 1.0f) * 0.5f) * 255);
 
            // Set pixel color
            pixels[index] = color;
            pixels[index + 1] = color;
            pixels[index + 2] = color;
            pixels[index + 3] = 255;
        }
    }
}

PerlinNoise::~PerlinNoise()
{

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
    int x0 = (int)x;
    int y0 = (int)y;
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
  
void PerlinNoise::GuardarPGM(const char* ruta, int width, int height)
{
    std::ofstream ofs(ruta, std::ios::binary);   // binary es importante
    ofs << "P5\n" << width << " " << height << "\n255\n";

    for (int y = 0; y < height; ++y)
    {
        for (int x = 0; x < width; ++x)
        {
            int index = (y * width + x) * 4;
            unsigned char gris = pixels[index];
            ofs.write(reinterpret_cast<const char*>(&gris), 1);
        }
    }
}
    
   