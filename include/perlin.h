#ifndef PERLIN_H
#define PERLIN_H

#include "glm/fwd.hpp"
#include <fstream>

class PerlinNoise
{
    public:
        PerlinNoise(const unsigned int size, const unsigned int windowWidth, const unsigned int windowHeight);
        ~PerlinNoise();

    public:
    float Perlin(float x, float y);
    float dotGridGradient(int ix, int iy, float x, float y);
    glm::vec2 randomGradient(int ix, int iy);
    float interpolate(float a0, float a1, float w);
    void GuardarPGM(const char* ruta, int width, int height);
    
    glm::int8* pixels;

};

#endif