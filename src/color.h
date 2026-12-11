#ifndef COLOR_H
#define COLOR_H

#include "vec3.h"
#include "interval.h"
#include <iostream>

using color = vec3;

inline double linear_to_gamma(double linear_component)
{
    if (linear_component > 0)
        return std::sqrt(linear_component);

    return 0;
}

inline color tone_map(const color& hdr_color, double exposure = 0.0) {
    double exposure_scale = std::pow(2.0, exposure);

    double r = std::fmax(0.0, hdr_color.x() * exposure_scale);
    double g = std::fmax(0.0, hdr_color.y() * exposure_scale);
    double b = std::fmax(0.0, hdr_color.z() * exposure_scale);

    return color(r / (1.0 + r), g / (1.0 + g), b / (1.0 + b));
}

inline void write_color(std::ostream& os, const color& pixel_color){
    double r = pixel_color.x();
    double g = pixel_color.y();
    double b = pixel_color.z();

    r = linear_to_gamma(r);
    g = linear_to_gamma(g);
    b = linear_to_gamma(b);

    // Translate the [0,1] component values to the byte range [0,255].
    static const interval intensity(0.000, 0.999);
    int rbyte = int(256 * intensity.clamp(r));
    int gbyte = int(256 * intensity.clamp(g));
    int bbyte = int(256 * intensity.clamp(b));

    os << rbyte << " " << gbyte << " " << bbyte << "\n";
} 

#endif