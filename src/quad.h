#ifndef QUAD_H
#define QUAD_H

#include "hittable.h"
#include "hittable_list.h"

class quad : public hittable {
    public:
        quad(const point3& Q, const vec3& u, const vec3& v, shared_ptr<material> mat) : Q(Q), u(u), v(v), mat(mat) {

            vec3 n = cross(u, v);
            area = n.length();
            normal = unit_vector(n);
            D = dot(normal, Q);
            w = n / dot(n, n);

            set_bounding_box();
        }

        void set_bounding_box() {
            aabb bbox_diagonal1 = aabb(Q, Q + u + v);
            aabb bbox_diagonal2 = aabb(Q + u, Q + v);

            bbox = aabb(bbox_diagonal1, bbox_diagonal2);
        }

        aabb bounding_box() const override {
            return bbox;
        }

        bool hit(const ray& r, interval ray_t, hit_record& rec) const override {

            // Check whether the ray is parallel to the plane.
            double denom = dot(normal, r.direction());

            if (std::fabs(denom) < 1e-8)
                return false;

            // Calculate the ray-plane intersection.
            double t = (D - dot(normal, r.origin())) / denom;

            if (!ray_t.surrounds(t))
                return false;

            // Calculate the intersection point.
            point3 intersection = r.at(t);

            // Calculate the planar coordinates.
            vec3 planar_hitpt_vector = intersection - Q;

            double alpha = dot(w, cross(planar_hitpt_vector, v));
            double beta = dot(w, cross(u, planar_hitpt_vector));

            // Check whether the intersection is inside the quad.
            if (!is_interior(alpha, beta, rec))
                return false;

            // Populate the hit record.
            rec.t = t;
            rec.p = intersection;
            rec.mat = mat;
            rec.set_face_normal(r, normal);

            return true;
        }

        bool is_interior(double a, double b, hit_record& rec) const {
            interval unit_interval(0, 1);
            if (!unit_interval.contains(a) || !unit_interval.contains(b))
                return false;

            rec.u = a;
            rec.v = b;

            return true;
        }

        double pdf_value(const point3& origin, const vec3& direction, double time = 0.0) const override {
            if (direction.near_zero() || area <= 0)
                return 0.0;

            hit_record rec;

            if (!hit(ray(origin, direction, time), interval(0.001, infinity), rec))
                return 0.0;

            double distance_squared = rec.t * rec.t * direction.length_squared();
            double cosine = std::fabs(dot(unit_vector(direction), rec.geometric_normal));

            if (cosine <= 0)
                return 0.0;

            return distance_squared / (cosine * area);
        }

        vec3 random(const point3& origin, double time = 0.0) const override {
            point3 random_point = Q + random_double() * u + random_double() * v;
            return random_point - origin;
        }

    private:
        point3 Q;
        vec3 u, v;
        vec3 w;
        shared_ptr<material> mat;

        aabb bbox;
        vec3 normal;
        double D;
        double area;
};

inline shared_ptr<hittable_list> box(const point3& a, const point3& b, shared_ptr<material> mat) {

    auto sides = make_shared<hittable_list>();

    // Find the minimum and maximum corners.
    point3 min(std::fmin(a.x(), b.x()), std::fmin(a.y(), b.y()), std::fmin(a.z(), b.z()));

    point3 max(std::fmax(a.x(), b.x()), std::fmax(a.y(), b.y()), std::fmax(a.z(), b.z()));

    vec3 dx(max.x() - min.x(), 0, 0);
    vec3 dy(0, max.y() - min.y(), 0);
    vec3 dz(0, 0, max.z() - min.z());

    // Front
    sides->add(make_shared<quad>(point3(min.x(), min.y(), max.z()), dx, dy, mat));

    // Right
    sides->add(make_shared<quad>(point3(max.x(), min.y(), max.z()), -1.0 * dz, dy, mat));

    // Back
    sides->add(make_shared<quad>(point3(max.x(), min.y(), min.z()), -1.0 * dx, dy, mat));

    // Left
    sides->add(make_shared<quad>(point3(min.x(), min.y(), min.z()), dz, dy, mat));

    // Top
    sides->add(make_shared<quad>(point3(min.x(), max.y(), max.z()), dx, -1.0 * dz, mat));

    // Bottom
    sides->add(make_shared<quad>(point3(min.x(), min.y(), min.z()), dx, dz, mat));

    return sides;
}

#endif