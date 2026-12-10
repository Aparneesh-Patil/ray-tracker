#ifndef AABB_H
#define AABB_H

#include "interval.h"
#include "ray.h"
#include <algorithm>

class aabb {
public:
    interval x, y, z;

    // empty because each interval is empty by default
    aabb() {}

    aabb(const point3& a, const point3& b)
        : x(std::fmin(a.x(), b.x()), std::fmax(a.x(), b.x())),
          y(std::fmin(a.y(), b.y()), std::fmax(a.y(), b.y())),
          z(std::fmin(a.z(), b.z()), std::fmax(a.z(), b.z())) {
        pad_to_minimums();
    }

    // Enclose two existing boxes.
    aabb(const aabb& a, const aabb& b)
        : x(a.x, b.x), y(a.y, b.y), z(a.z, b.z) {}

    const interval& axis_interval(int axis) const {
        if (axis == 1) return y;
        if (axis == 2) return z;
        return x;
    }

    int longest_axis() const {
        if (x.size() > y.size())
            return x.size() > z.size() ? 0 : 2;

        return y.size() > z.size() ? 1 : 2;
    }

    bool hit(const ray& r, interval ray_t) const {
        // Reject an empty box.
        if (x.min > x.max || y.min > y.max || z.min > z.max)
            return false;

        double origin[] = {
            r.origin().x(),
            r.origin().y(),
            r.origin().z()
        };

        double direction[] = {
            r.direction().x(),
            r.direction().y(),
            r.direction().z()
        };

        for (int axis = 0; axis < 3; ++axis) {
            const interval& slab = axis_interval(axis);

            // Avoid dividing by zero for parallel rays.
            if (direction[axis] == 0.0) {
                if (!slab.contains(origin[axis]))
                    return false;

                continue;
            }

            double t0 =
                (slab.min - origin[axis]) / direction[axis];

            double t1 =
                (slab.max - origin[axis]) / direction[axis];

            if (t0 > t1)
                std::swap(t0, t1);

            ray_t.min = std::max(ray_t.min, t0);
            ray_t.max = std::min(ray_t.max, t1);

            if (ray_t.max < ray_t.min)
                return false;
        }

        return true;
    }

private:
    void pad_to_minimums() {
        const double minimum_width = 0.0001;

        if (x.size() < minimum_width)
            x = x.expand(minimum_width - x.size());

        if (y.size() < minimum_width)
            y = y.expand(minimum_width - y.size());

        if (z.size() < minimum_width)
            z = z.expand(minimum_width - z.size());
    }
};

#endif