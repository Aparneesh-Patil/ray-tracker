#ifndef TEXTURE_H
#define TEXTURE_H

#include "color.h"
#include "interval.h"
#include "rtw_stb_image.h"
#include "perlin.h"

class texture {
public:
    virtual ~texture() = default;

    virtual color value(
        double u,
        double v,
        const point3& p
    ) const = 0;
};

class solid_color : public texture {
    public:
        solid_color(const color& albedo) : albedo(albedo) {}

        solid_color(double r, double g, double b) : solid_color(color(r, g, b)) {}

        color value(double u, double v, const point3& p) const override {
            return albedo;
        }

    private:
        color albedo;
};

class image_texture : public texture {
    public:
        image_texture(const char* filename) : image(filename) {}

        color value(double u, double v, const point3& p) const override {
            // Cyan means the image could not be loaded.
            if (image.height() <= 0)
                return color(0, 1, 1);

            u = interval(0, 1).clamp(u);
            v = 1.0 - interval(0, 1).clamp(v);

            int i = int(u * image.width());
            int j = int(v * image.height());

            const unsigned char* pixel = image.pixel_data(i, j);

            const double scale = 1.0 / 255.0;

            return color(scale * pixel[0], scale * pixel[1], scale * pixel[2]);
        }

    private:
        rtw_image image;
};

class noise_texture : public texture {
    public:
        noise_texture(double scale) : scale(scale) {}

        color value(double u, double v,const point3& p) const override {
            return color(0.5, 0.5, 0.5) * (1 + std::sin(scale * p.z() + 10 * noise.turb(p, 7)));
        }

    private:
        perlin noise;
        double scale;
};

class hdr_texture : public texture {
    public:

        hdr_texture(const char* filename)
            : image(filename) {}

        color value(
            double u,
            double v,
            const point3& p) const override {

            // Wrap horizontal coordinates.
            u = u - std::floor(u);

            // Clamp and flip vertical coordinates.
            v = 1.0 - interval(0, 1).clamp(v);

            int i = static_cast<int>(
                u * image.width()
            );

            int j = static_cast<int>(
                v * image.height()
            );

            const float* pixel =
                image.pixel_data(i, j);

            // Return the original HDR values.
            return color(
                pixel[0],
                pixel[1],
                pixel[2]
            );
        }

    private:
        hdr_image image;
};

#endif