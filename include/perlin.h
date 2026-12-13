#ifndef PERLIN_H
#define PERLIN_H

#include "glm/fwd.hpp"
#include <fstream>

class PerlinNoise
{
    public:
        PerlinNoise(const unsigned int scale_, unsigned int octaves_, float freq_ = 1, float amp_ = 1);
        ~PerlinNoise();

    public:
        float Perlin(float x, float y);
        float Height(double worldX, double worldY);
        float dotGridGradient(int ix, int iy, float x, float y);
        glm::vec2 randomGradient(int ix, int iy);
        float interpolate(float a0, float a1, float w);
    

    
    
    public:
        void GuardarPGM(const char* ruta, int width, int height);
    
        glm::int8* pixels;


    private:
        unsigned int octaves;
        unsigned int scale;
        float freq;
        float amp;


};

#endif