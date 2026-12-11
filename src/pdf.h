#ifndef PDF_H
#define PDF_H

#include "rtweekend.h"
#include "onb.h"
#include "hittable.h"

class pdf {
public:

    virtual ~pdf() = default;

    virtual double value(
        const vec3& direction
    ) const = 0;

    virtual vec3 generate() const = 0;
};


// Uniform spherical distribution.
class sphere_pdf : public pdf {
public:

    double value(
        const vec3& direction
    ) const override {

        return 1.0 / (4.0 * pi);
    }

    vec3 generate() const override {

        return random_unit_vector();
    }
};


// Cosine-weighted hemisphere distribution.
class cosine_pdf : public pdf {
public:

    cosine_pdf(const vec3& normal)
        : uvw(normal) {}

    double value(
        const vec3& direction
    ) const override {

        if (direction.near_zero())
            return 0.0;

        double cosine_theta = dot(
            unit_vector(direction),
            uvw.w()
        );

        return std::fmax(
            0.0,
            cosine_theta / pi
        );
    }

    vec3 generate() const override {

        return uvw.transform(
            random_cosine_direction()
        );
    }

private:

    onb uvw;
};


// Distribution targeting a hittable object.
class hittable_pdf : public pdf {
public:

    hittable_pdf(
        const hittable& objects,
        const point3& origin,
        double time = 0.0
    )
        : objects(objects),
          origin(origin),
          time(time) {}

    double value(
        const vec3& direction
    ) const override {

        return objects.pdf_value(
            origin,
            direction,
            time
        );
    }

    vec3 generate() const override {

        return objects.random(
            origin,
            time
        );
    }

private:

    const hittable& objects;

    point3 origin;

    double time;
};


// Mixture of two probability distributions.
class mixture_pdf : public pdf {
public:

    mixture_pdf(
        shared_ptr<pdf> p0,
        shared_ptr<pdf> p1
    ) {

        distributions[0] = p0;
        distributions[1] = p1;
    }

    double value(
        const vec3& direction
    ) const override {

        return
            0.5 * distributions[0]->value(direction)
            +
            0.5 * distributions[1]->value(direction);
    }

    vec3 generate() const override {

        if (random_double() < 0.5)
            return distributions[0]->generate();

        return distributions[1]->generate();
    }

private:

    shared_ptr<pdf> distributions[2];
};

#endif