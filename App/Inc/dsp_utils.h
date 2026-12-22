#pragma once
#include <cmath>

#define PI_F 3.1415927410125732421875f
#define TWOPI_F (2.0f * PI_F)

namespace daisysp
{
    inline float fclamp(float in, float min, float max)
    {
        return in < min ? min : (in > max ? max : in);
    }

    inline float fmax(float a, float b)
    {
        return (a > b) ? a : b;
    }

    inline float fmin(float a, float b)
    {
        return (a < b) ? a : b;
    }
} // namespace daisysp
