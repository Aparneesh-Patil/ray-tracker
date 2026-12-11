#ifndef RTWEEKEND_H
#define RTWEEKEND_H

#include <cstdlib>
#include <cmath>
#include <iostream>
#include <limits>
#include <memory>
#include <random>


// C++ Std Usings

using std::make_shared;
using std::shared_ptr;

// Constants

const double infinity = std::numeric_limits<double>::infinity();
const double pi = 3.1415926535897932385;

// Utility Functions

inline double degrees_to_radians(double degrees) {
    return degrees * pi / 180.0;
}

// Each thread gets its own random number generator.
inline std::mt19937& random_generator() {
    thread_local std::mt19937 generator(42);
    return generator;
}

// Set the random seed for the current thread.
inline void seed_random(unsigned int seed) {
    random_generator().seed(seed);
}

// Random double in [0, 1).
inline double random_double() {
    thread_local std::uniform_real_distribution<double>
        distribution(0.0, 1.0);

    return distribution(random_generator());
}

// Random double in [min, max).
inline double random_double(double min, double max) {
    return min + (max - min) * random_double();
}

// Random integer in [min, max].
inline int random_int(int min, int max) {
    std::uniform_int_distribution<int>
        distribution(min, max);

    return distribution(random_generator());
}

// Common Headers

#include "color.h"
#include "ray.h"
#include "vec3.h"
#include "interval.h"

#endif