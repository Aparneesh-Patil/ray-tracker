#include "rtweekend.h"

#include "camera.h"
#include "hittable_list.h"
#include "material.h"
#include "sphere.h"
#include "triangle.h"

int main() {
    hittable_list world;

    auto ground = make_shared<lambertian>(color(0.45, 0.45, 0.45));
    auto red = make_shared<lambertian>(color(0.8, 0.12, 0.08));
    auto silver = make_shared<metal>(color(0.8, 0.85, 0.9), 0.05);
    auto glass = make_shared<dielectric>(1.5);

    // Ground
    world.add(make_shared<sphere>(
        point3(0, -1000, 0), 1000, ground
    ));

    // Main subject: red triangle
    world.add(make_shared<triangle>(
        point3(-0.9, 0, -1),
        point3( 0.9, 0, -1),
        point3( 0.0, 1.8, -1),
        red
    ));

    // Reflective sphere to the left
    world.add(make_shared<sphere>(
        point3(-1.35, 0.5, 0), 0.5, silver
    ));

    // Glass sphere to the right
    world.add(make_shared<sphere>(
        point3(1.25, 0.5, 0), 0.5, glass
    ));

    camera cam;

    // Small, inexpensive preview
    cam.aspect_ratio = 16.0 / 9.0;
    cam.image_width = 320;
    cam.samples_per_pixel = 20;
    cam.max_depth = 10;

    cam.vfov = 40;
    cam.lookfrom = point3(0, 1.4, 5);
    cam.lookat = point3(0, 0.8, -0.5);
    cam.vup = vec3(0, 1, 0);

    // Mild depth of field
    cam.defocus_angle = 0.5;
    cam.focus_dist = (cam.lookfrom - cam.lookat).length();

    cam.render(world);
}