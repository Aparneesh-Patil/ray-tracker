#ifndef SPHERE_H
#define SPHERE_H

#include "hittable.h"
#include "vec3.h"
#include "onb.h"

class sphere : public hittable {
    public:
        // Stationary sphere
        sphere(const point3& static_center, double radius, shared_ptr<material> mat) : center(static_center, vec3(0, 0, 0)), radius(std::fmax(0, radius)), mat(mat) {
            vec3 extent(
                this->radius,
                this->radius,
                this->radius
            );

            bbox = aabb(
                static_center - extent,
                static_center + extent
            );
        }

        // Moving sphere
        sphere(const point3& center1, const point3& center2, double radius, shared_ptr<material> mat) : center(center1, center2 - center1), radius(std::fmax(0, radius)), mat(mat) {
            vec3 extent(
                this->radius,
                this->radius,
                this->radius
            );

            // Bounding box at time = 0.
            aabb box1(
                center1 - extent,
                center1 + extent
            );

            // Bounding box at time = 1.
            aabb box2(
                center2 - extent,
                center2 + extent
            );

            // Bounding box encompassing the entire movement.
            bbox = aabb(box1, box2);
        }

        bool hit(const ray& r, interval ray_t, hit_record& rec) const override {

            // Calculate the sphere's position at the ray's time.
            point3 current_center = center.at(r.time());

            vec3 oc = current_center - r.origin();

            double a = r.direction().length_squared();
            double h = dot(r.direction(), oc);
            double c = oc.length_squared() - radius * radius;

            double discriminant = h * h - a * c;

            if (discriminant < 0)
                return false;

            double sqrtd = std::sqrt(discriminant);

            // Find the nearest valid intersection.
            double root = (h - sqrtd) / a;

            if (!ray_t.surrounds(root)) {
                root = (h + sqrtd) / a;

                if (!ray_t.surrounds(root))
                    return false;
            }

            rec.t = root;
            rec.p = r.at(rec.t);

            // Use the sphere's current center.
            vec3 outward_normal =
                (rec.p - current_center) / radius;

            rec.set_face_normal(r, outward_normal);

            get_sphere_uv(outward_normal, rec.u, rec.v);

            rec.mat = mat;

            return true;
        }

        aabb bounding_box() const override {
            return bbox;
        }

        double pdf_value(const point3& origin, const vec3& direction, double time = 0.0) const override {
            if (radius <= 0 || direction.near_zero())
                return 0.0;

            point3 current_center = center.at(time);
            double distance_squared = (current_center - origin).length_squared();

            // If inside the sphere, sample all directions.
            if (distance_squared < radius * radius)
                return 1.0 / (4.0 * pi);

            hit_record rec;

            if (!hit(ray(origin, direction, time), interval(0.001, infinity),rec))
                return 0.0;
                
            double ratio = radius * radius / distance_squared;
            double cos_theta_max = std::sqrt(std::fmax(0.0, 1.0 - ratio));

            // Numerically stable solid-angle calculation.
            double solid_angle = 2.0 * pi * ratio / (1.0 + cos_theta_max);

            if (solid_angle <= 0)
                return 0.0;

            return 1.0 / solid_angle;
        }

        vec3 random(const point3& origin,double time = 0.0) const override {
            point3 current_center = center.at(time);
            vec3 direction = current_center - origin;

            double distance_squared = direction.length_squared();

            if (radius <= 0 || distance_squared < radius * radius)
                return random_unit_vector();
            
            onb uvw(direction);

            return uvw.transform(random_to_sphere(radius, distance_squared));
        }

    private:
        ray center;
        double radius;
        shared_ptr<material> mat;
        aabb bbox;

        static void get_sphere_uv(const point3& p, double& u, double& v) {

            double y = interval(-1, 1).clamp(p.y());
            double theta = std::acos(-y);
            double phi = std::atan2(-p.z(), p.x()) + pi;

            u = phi / (2 * pi);
            v = theta / pi;
        }

        static vec3 random_to_sphere(double radius, double distance_squared) {
            double r1 = random_double();
            double r2 = random_double();
            double cos_theta_max = std::sqrt(std::fmax(0.0, 1.0 - radius * radius / distance_squared));
            double z = 1.0 + r2 * (cos_theta_max - 1.0);

            double phi = 2.0 * pi * r1;
            double sin_theta = std::sqrt(std::fmax(0.0, 1.0 - z * z));
            double x = std::cos(phi) * sin_theta;

            double y = std::sin(phi) * sin_theta;

            return vec3(x, y, z);
        }
};

#endif