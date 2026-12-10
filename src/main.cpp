#include "rtweekend.h"

#include "camera.h"
#include "hittable_list.h"
#include "material.h"
#include "sphere.h"
#include "triangle.h"
#include "texture.h"

int main() {
    hittable_list world;

    auto image = make_shared<image_texture>(
        "../textures/earthmap.jpg"
    );

    auto textured = make_shared<lambertian>(image);

    // Textured sphere on the left.
    world.add(make_shared<sphere>(
        point3(-1.1, 0.8, 0),
        0.8,
        textured
    ));

    // Textured triangle on the right.
    world.add(make_shared<triangle>(
        point3(0.2, 0, 0),
        point3(2.0, 0, 0),
        point3(1.1, 1.8, 0),
        textured,
        vec3(0, 0, 0),
        vec3(1, 0, 0),
        vec3(0.5, 1, 0)
    ));

    camera cam;

    cam.aspect_ratio = 16.0 / 9.0;
    cam.image_width = 320;
    cam.samples_per_pixel = 20;
    cam.max_depth = 10;

    cam.vfov = 40;
    cam.lookfrom = point3(0, 1, 6);
    cam.lookat = point3(0, 0.9, 0);
    cam.vup = vec3(0, 1, 0);

    cam.defocus_angle = 0;
    cam.focus_dist = (cam.lookfrom - cam.lookat).length();

    cam.render(world);
}