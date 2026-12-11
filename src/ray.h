#ifndef RAY_H
#define RAY_H

#include "vec3.h"

class ray {
    public:
        // Constructors
        ray() {}

        ray(const point3& origin, const vec3& direction, double time) : orig(origin), dir(direction), tm(time) {}

        ray(const point3& origin, const vec3& direction) : ray(origin, direction, 0) {}

        // Accessors
        const point3& origin() const {
            return orig;
        }

        const vec3& direction() const {
            return dir;
        }

        double time() const {
            return tm;
        }

        // Get the point along the ray at parameter t.
        point3 at(double t) const {
            return orig + t * dir;
        }

    private:
        point3 orig;
        vec3 dir;
        double tm = 0;
};

#endif