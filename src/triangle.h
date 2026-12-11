#ifndef TRIANGLE_H
#define TRIANGLE_H

#include "hittable.h"
#include <cmath>

class triangle : public hittable {
public:

    triangle(
        const point3& a,
        const point3& b,
        const point3& c,
        shared_ptr<material> mat,
        const vec3& uv_a = vec3(0, 0, 0),
        const vec3& uv_b = vec3(1, 0, 0),
        const vec3& uv_c = vec3(0, 1, 0)
    )
        : a(a),
          edge1(b - a),
          edge2(c - a),
          mat(mat),
          uv_a(uv_a),
          uv_b(uv_b),
          uv_c(uv_c) {

        point3 minimum(
            std::fmin(a.x(), std::fmin(b.x(), c.x())),
            std::fmin(a.y(), std::fmin(b.y(), c.y())),
            std::fmin(a.z(), std::fmin(b.z(), c.z()))
        );

        point3 maximum(
            std::fmax(a.x(), std::fmax(b.x(), c.x())),
            std::fmax(a.y(), std::fmax(b.y(), c.y())),
            std::fmax(a.z(), std::fmax(b.z(), c.z()))
        );

        bbox = aabb(minimum, maximum);
    }

    // Assign normals to the three vertices.
    void set_vertex_normals(
        const vec3& na,
        const vec3& nb,
        const vec3& nc) {

        if (na.near_zero() ||
            nb.near_zero() ||
            nc.near_zero()) {

            smooth_shading = false;
            return;
        }

        normal_a = unit_vector(na);
        normal_b = unit_vector(nb);
        normal_c = unit_vector(nc);

        smooth_shading = true;
    }

    bool hit(
        const ray& r,
        interval ray_t,
        hit_record& rec) const override {

        vec3 pvec = cross(r.direction(), edge2);

        double determinant = dot(edge1, pvec);

        if (std::fabs(determinant) < 1e-8)
            return false;

        double inverse_determinant =
            1.0 / determinant;

        vec3 tvec = r.origin() - a;

        double u =
            dot(tvec, pvec) * inverse_determinant;

        if (u < 0.0 || u > 1.0)
            return false;

        vec3 qvec = cross(tvec, edge1);

        double v =
            dot(r.direction(), qvec)
            * inverse_determinant;

        if (v < 0.0 || u + v > 1.0)
            return false;

        double t =
            dot(edge2, qvec)
            * inverse_determinant;

        if (!ray_t.surrounds(t))
            return false;

        // Interpolate texture coordinates.
        vec3 texture_uv =
            (1.0 - u - v) * uv_a +
            u * uv_b +
            v * uv_c;

        rec.u = texture_uv.x();
        rec.v = texture_uv.y();

        rec.t = t;
        rec.p = r.at(t);

        // Calculate the geometric normal.
        vec3 outward_normal =
            unit_vector(cross(edge1, edge2));

        rec.set_face_normal(r, outward_normal);

        // Interpolate vertex normals.
        if (smooth_shading) {

            vec3 interpolated_normal =
                (1.0 - u - v) * normal_a +
                u * normal_b +
                v * normal_c;

            rec.set_shading_normal(
                r,
                interpolated_normal
            );
        }

        rec.mat = mat;

        return true;
    }

    aabb bounding_box() const override {
        return bbox;
    }

private:

    point3 a;

    vec3 edge1;
    vec3 edge2;

    shared_ptr<material> mat;

    vec3 uv_a;
    vec3 uv_b;
    vec3 uv_c;

    // Vertex normals.
    vec3 normal_a;
    vec3 normal_b;
    vec3 normal_c;

    bool smooth_shading = false;

    aabb bbox;
};

#endif