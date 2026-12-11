#ifndef MATERIAL_H
#define MATERIAL_H

#include "rtweekend.h"
#include "hittable.h"
#include "texture.h"
#include "pdf.h"


class scatter_record {
public:

    color attenuation;

    shared_ptr<pdf> pdf_ptr = nullptr;

    bool skip_pdf = false;

    ray skip_pdf_ray;
};


// Base material.
class material {
public:

    virtual ~material() = default;

    virtual color emitted(
        double u,
        double v,
        const point3& p
    ) const {

        return color(0, 0, 0);
    }

    virtual bool scatter(
        const ray& r_in,
        const hit_record& rec,
        scatter_record& srec
    ) const {

        return false;
    }

    virtual double scattering_pdf(
        const ray& r_in,
        const hit_record& rec,
        const ray& scattered
    ) const {

        return 0.0;
    }
};


// Diffuse material.
class lambertian : public material {
public:

    lambertian(const color& albedo)
        : tex(make_shared<solid_color>(albedo)) {}

    lambertian(shared_ptr<texture> tex)
        : tex(tex) {}

    bool scatter(
        const ray& r_in,
        const hit_record& rec,
        scatter_record& srec
    ) const override {

        srec.attenuation =
            tex->value(rec.u, rec.v, rec.p);

        srec.pdf_ptr =
            make_shared<cosine_pdf>(rec.normal);

        srec.skip_pdf = false;

        return true;
    }

    double scattering_pdf(
        const ray& r_in,
        const hit_record& rec,
        const ray& scattered
    ) const override {

        if (scattered.direction().near_zero())
            return 0.0;

        vec3 direction =
            unit_vector(scattered.direction());

        // Do not scatter beneath the actual surface.
        if (dot(direction, rec.geometric_normal) <= 0)
            return 0.0;

        double cos_theta =
            dot(rec.normal, direction);

        return std::fmax(
            0.0,
            cos_theta / pi
        );
    }

private:

    shared_ptr<texture> tex;
};


// Reflective material.
class metal : public material {
public:

    metal(const color& albedo, double fuzz)
        : albedo(albedo),
          fuzz(interval(0, 1).clamp(fuzz)) {}

    bool scatter(
        const ray& r_in,
        const hit_record& rec,
        scatter_record& srec
    ) const override {

        vec3 reflected = reflect(
            r_in.direction(),
            rec.normal
        );

        reflected =
            unit_vector(reflected)
            + fuzz * random_unit_vector();

        srec.attenuation = albedo;

        srec.pdf_ptr = nullptr;

        srec.skip_pdf = true;

        srec.skip_pdf_ray = ray(
            rec.p,
            reflected,
            r_in.time()
        );

        return
            dot(reflected, rec.normal) > 0
            &&
            dot(reflected, rec.geometric_normal) > 0;
    }

private:

    color albedo;

    double fuzz;
};


// Transparent material.
class dielectric : public material {
public:

    dielectric(double refraction_index)
        : refraction_index(refraction_index) {}

    bool scatter(
        const ray& r_in,
        const hit_record& rec,
        scatter_record& srec
    ) const override {

        srec.attenuation = color(1.0, 1.0, 1.0);

        srec.pdf_ptr = nullptr;

        srec.skip_pdf = true;

        double ri =
            rec.front_face
            ? 1.0 / refraction_index
            : refraction_index;

        vec3 unit_direction =
            unit_vector(r_in.direction());

        // Preserve your geometric-normal handling.
        const vec3& n = rec.geometric_normal;

        double cos_theta = std::fmin(
            dot(-1.0 * unit_direction, n),
            1.0
        );

        double sin_theta = std::sqrt(
            std::fmax(
                0.0,
                1.0 - cos_theta * cos_theta
            )
        );

        bool cannot_refract =
            ri * sin_theta > 1.0;

        vec3 direction;

        if (cannot_refract ||
            reflectance(cos_theta, ri) > random_double()) {

            direction = reflect(
                unit_direction,
                n
            );
        }

        else {

            direction = refract(
                unit_direction,
                n,
                ri
            );
        }

        srec.skip_pdf_ray = ray(
            rec.p,
            direction,
            r_in.time()
        );

        return true;
    }

private:

    double refraction_index;

    static double reflectance(
        double cosine,
        double refraction_index) {

        double r0 =
            (1.0 - refraction_index) /
            (1.0 + refraction_index);

        r0 = r0 * r0;

        return r0 +
            (1.0 - r0) *
            std::pow(1.0 - cosine, 5);
    }
};


// Emissive material.
class diffuse_light : public material {
public:

    diffuse_light(shared_ptr<texture> tex)
        : tex(tex) {}

    diffuse_light(const color& emit)
        : tex(make_shared<solid_color>(emit)) {}

    color emitted(
        double u,
        double v,
        const point3& p
    ) const override {

        return tex->value(u, v, p);
    }

private:

    shared_ptr<texture> tex;
};


// Volumetric scattering material.
class isotropic : public material {
public:

    isotropic(const color& albedo)
        : tex(make_shared<solid_color>(albedo)) {}

    isotropic(shared_ptr<texture> tex)
        : tex(tex) {}

    bool scatter(
        const ray& r_in,
        const hit_record& rec,
        scatter_record& srec
    ) const override {

        srec.attenuation =
            tex->value(rec.u, rec.v, rec.p);

        srec.pdf_ptr =
            make_shared<sphere_pdf>();

        srec.skip_pdf = false;

        return true;
    }

    double scattering_pdf(
        const ray& r_in,
        const hit_record& rec,
        const ray& scattered
    ) const override {

        return 1.0 / (4.0 * pi);
    }

private:

    shared_ptr<texture> tex;
};

#endif