#ifndef CONSTANT_MEDIUM_H
#define CONSTANT_MEDIUM_H

#include "hittable.h"
#include "material.h"
#include "texture.h"

#include <cmath>
#include <stdexcept>
#include <limits>

class constant_medium : public hittable {
public:

    // Medium with a procedural or image-based texture.
    constant_medium(shared_ptr<hittable> boundary, double density, shared_ptr<texture> tex) : boundary(boundary), neg_inv_density(get_neg_inv_density(density)), phase_function(make_shared<isotropic>(tex)) {}

    // Medium with a constant color.
    constant_medium(shared_ptr<hittable> boundary, double density, const color& albedo) : boundary(boundary), neg_inv_density(get_neg_inv_density(density)), phase_function(make_shared<isotropic>(albedo)) {}

    bool hit(const ray& r, interval ray_t, hit_record& rec) const override {

        hit_record rec1, rec2;

        // Find the first intersection with the boundary.
        if (!boundary->hit(r, interval::universe, rec1))
            return false;

        // Find the second intersection with the boundary.
        if (!boundary->hit(
                r,
                interval(rec1.t + 0.0001, infinity),
                rec2))
            return false;

        // Restrict the intersections to the valid ray interval.
        if (rec1.t < ray_t.min)
            rec1.t = ray_t.min;

        if (rec2.t > ray_t.max)
            rec2.t = ray_t.max;

        // Handle rays that originate inside the medium.
        if (rec1.t < 0)
            rec1.t = 0;

        if (rec1.t >= rec2.t)
            return false;

        // Calculate the actual distance through the medium.
        double ray_length = r.direction().length();

        if (ray_length <= 0)
            return false;

        double distance_inside_boundary =
            (rec2.t - rec1.t) * ray_length;

        // Avoid evaluating log(0).
        double random_value = std::fmax(
            random_double(),
            std::numeric_limits<double>::min()
        );

        // Randomly sample the scattering distance.
        double hit_distance =
            neg_inv_density * std::log(random_value);

        // The ray exits before scattering.
        if (hit_distance >= distance_inside_boundary)
            return false;

        // Calculate the scattering point.
        rec.t = rec1.t + hit_distance / ray_length;

        rec.p = r.at(rec.t);

        // Volumes have no physical surface normal.
        rec.normal = vec3(1, 0, 0);
        rec.geometric_normal = rec.normal;

        rec.front_face = true;

        // Initialize texture coordinates.
        rec.u = 0.0;
        rec.v = 0.0;

        // Use isotropic scattering.
        rec.mat = phase_function;

        return true;
    }

    aabb bounding_box() const override {
        return boundary->bounding_box();
    }

private:

    shared_ptr<hittable> boundary;

    double neg_inv_density;

    shared_ptr<material> phase_function;

    static double get_neg_inv_density(double density) {

        if (!std::isfinite(density) || density <= 0)
            throw std::invalid_argument(
                "Medium density must be finite and positive"
            );

        return -1.0 / density;
    }
};

#endif