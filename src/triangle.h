#ifndef TRIANGLE_H
#define TRIANGLE_H

#include "hittable.h"
#include <cmath>

class triangle : public hittable {
public:
    triangle(const point3& a, const point3& b, const point3& c, shared_ptr<material> mat) : a(a), edge1(b - a), edge2(c - a), mat(mat) {}

    bool hit(
        const ray& r,
        interval ray_t,
        hit_record& rec
    ) const override {
        // Moller-Trumbore ray-triangle intersection.
        vec3 pvec = cross(r.direction(), edge2);
        double determinant = dot(edge1, pvec);

        // Reject parallel rays and degenerate triangles.
        if (std::fabs(determinant) < 1e-8)
            return false;

        double inverse_determinant = 1.0 / determinant;

        // First barycentric coordinate.
        vec3 tvec = r.origin() - a;
        double u = dot(tvec, pvec) * inverse_determinant;

        if (u < 0.0 || u > 1.0)
            return false;

        // Second barycentric coordinate.
        vec3 qvec = cross(tvec, edge1);
        double v = dot(r.direction(), qvec) * inverse_determinant;

        if (v < 0.0 || u + v > 1.0)
            return false;

        // Distance parameter along the ray.
        double t = dot(edge2, qvec) * inverse_determinant;

        if (!ray_t.surrounds(t))
            return false;

        rec.t = t;
        rec.p = r.at(t);

        vec3 outward_normal = unit_vector(cross(edge1, edge2));
        rec.set_face_normal(r, outward_normal);
        rec.mat = mat;

        return true;
    }

private:
    point3 a;
    vec3 edge1;
    vec3 edge2;
    shared_ptr<material> mat;
};

#endif