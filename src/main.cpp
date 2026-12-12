#include "rtweekend.h"

#include "camera.h"
#include "quad.h"
#include "sphere.h"
#include "bvh.h"
#include "material.h"
#include "mesh.h"
#include "triangle.h"
#include "texture.h"
#include "constant_medium.h"
#include <cmath>

#include <string>

// Construct a flat annulus from triangles, in an inclined orbital plane.
void add_ring(hittable_list& world, const point3& center,
              double inner, double outer, shared_ptr<material> mat) {
    const vec3 a = unit_vector(vec3(0.84, 0, 0.54));
    const vec3 b = unit_vector(cross(a, vec3(0.30, 0.75, -0.55)));
    const int segments = 96;
    hittable_list ring;
    for (int i = 0; i < segments; ++i) {
        double t0 = 2 * pi * i / segments;
        double t1 = 2 * pi * (i + 1) / segments;
        vec3 d0 = std::cos(t0) * a + std::sin(t0) * b;
        vec3 d1 = std::cos(t1) * a + std::sin(t1) * b;
        point3 p0 = center + inner * d0;
        point3 p1 = center + outer * d0;
        point3 p2 = center + outer * d1;
        point3 p3 = center + inner * d1;
        ring.add(make_shared<triangle>(p0, p1, p2, mat));
        ring.add(make_shared<triangle>(p0, p2, p3, mat));
    }
    world.add(make_shared<bvh_node>(ring));
}

// Generate a fluted column once, then reuse its BVH for every instance.
shared_ptr<hittable> make_column(shared_ptr<material> stone,
                                 shared_ptr<material> trim) {
    hittable_list mesh;
    mesh.add(box(point3(-0.72,0,-0.72), point3(0.72,0.25,0.72), trim));
    mesh.add(box(point3(-0.58,0.25,-0.58), point3(0.58,0.48,0.58), stone));
    const int N = 120;
    for (int i=0; i<N; ++i) {
        double u0=double(i)/N, u1=double(i+1)/N;
        auto vertex = [](double u, double y, double radius) {
            double t=2*pi*u;
            double r=radius*(1.0+0.075*std::cos(12*t));
            return point3(r*std::cos(t), y, r*std::sin(t));
        };
        point3 a=vertex(u0,0.48,0.49), b=vertex(u1,0.48,0.49);
        point3 c=vertex(u1,9.0,0.40), d=vertex(u0,9.0,0.40);
        mesh.add(make_shared<triangle>(a,c,b,stone,vec3(u0,0,0),vec3(u1,1,0),vec3(u1,0,0)));
        mesh.add(make_shared<triangle>(a,d,c,stone,vec3(u0,0,0),vec3(u0,1,0),vec3(u1,1,0)));
    }
    mesh.add(box(point3(-0.58,9.0,-0.58),point3(0.58,9.25,0.58),stone));
    mesh.add(box(point3(-0.72,9.25,-0.72),point3(0.72,9.55,0.72),trim));
    return make_shared<bvh_node>(mesh);
}

// A textured circular inlay, just above the floor to avoid overlapping faces.
void add_platform(hittable_list& world, shared_ptr<material> mat) {
    hittable_list disk;
    const double radius=7.0, y=0.015;
    const int N=128;
    for (int i=0;i<N;++i) {
        double a=2*pi*i/N, b=2*pi*(i+1)/N;
        point3 p(radius*std::cos(a),y,radius*std::sin(a));
        point3 q(radius*std::cos(b),y,radius*std::sin(b));
        auto uv=[radius](const point3& v) {
            return vec3(0.5+v.x()/(2*radius),0.5+v.z()/(2*radius),0);
        };
        disk.add(make_shared<triangle>(point3(0,y,0),q,p,mat,
                     vec3(0.5,0.5,0),uv(q),uv(p)));
    }
    world.add(make_shared<bvh_node>(disk));
}

int main(int argc, char* argv[]) {

    hittable_list world;
    hittable_list lights;

    // ========================================
    // MATERIALS
    // ========================================

    auto slate = make_shared<lambertian>(
        color(0.12, 0.14, 0.18)
    );

    auto marble_texture =
        make_shared<noise_texture>(3.0);

    auto marble = make_shared<lambertian>(
        marble_texture
    );

    auto brass = make_shared<metal>(
        color(0.95, 0.80, 0.45),
        0.15
    );

    auto star_material = make_shared<diffuse_light>(
        color(5.0, 12.0, 25.0)
    );

    // ========================================
    // FOUNDATION
    // ========================================

    world.add(make_shared<quad>(
        point3(-100, 0, 100),
        vec3(200, 0, 0),
        vec3(0, 0, -200),
        slate
    ));

    world.add(box(
        point3(-2.1, 0, -2.1),
        point3(2.1, 0.30, 2.1),
        marble
    ));

    world.add(box(
        point3(-1.65, 0.30, -1.65),
        point3(1.65, 1.10, 1.65),
        marble
    ));

    world.add(box(
        point3(-1.95, 1.10, -1.95),
        point3(1.95, 1.40, 1.95),
        marble
    ));

    // ========================================
    // CENTRAL STAR
    // ========================================

    auto star = make_shared<sphere>(
        point3(0, 5.9, 0),
        1.0,
        star_material
    );

    world.add(star);
    lights.add(star);

    // STAGE 6: PARTICIPATING MEDIUM
    // Invisible spherical boundary; only the medium is added to world.
    const double mist_density = argc > 4 ? std::stod(argv[4]) : 0.45;
    if (!std::isfinite(mist_density) || mist_density < 0) {
        std::cerr << "Mist density must be finite and nonnegative.\n";
        return 1;
    }
    if (mist_density > 0) {
        auto mist_boundary = make_shared<sphere>(
            point3(0, 5.9, 0), 1.85, make_shared<dielectric>(1.5)
        );
        world.add(make_shared<constant_medium>(
            mist_boundary, mist_density, color(0.55, 0.75, 0.95)
        ));
    }
    std::clog << "Mist density: " << mist_density << '\n';

    // ========================================
    // ARMILLARY SPHERE MODEL
    // ========================================

    // Armillary sphere by KRei, CC BY 4.0.
    // https://sketchfab.com/3d-models/armillary-sphere-534e240ac6b0412cb526dd2b14bf8909
    // Converted from glTF to OBJ, centered, scaled, and assigned brass.
    hittable_list armillary_triangles = load_obj(
        "../models/armillary.obj",
        brass,
        true
    );

    shared_ptr<hittable> armillary =
        make_shared<bvh_node>(armillary_triangles);

    // Model bottom is approximately -3.61634 in local space.
    // Place its base on the pedestal (y = 1.40).
    world.add(make_shared<translate>(
        armillary,
        vec3(0, 5.01634, 0)
    ));

    // ========================================
    // STAGE 4: PLANETS AND SATELLITES
    // ========================================

    // Use the existing Earth image.
    const char* earth_path = "../textures/earthmap.jpg";
    auto earth = make_shared<lambertian>(make_shared<image_texture>(earth_path));
    world.add(make_shared<sphere>(point3(4.2, 5.5, 2.0), 0.85, earth));

    auto saturn = make_shared<lambertian>(make_shared<image_texture>("../textures/saturnmap.jpg"));
    point3 saturn_center(-4.4, 4.8, -2.3);
    world.add(make_shared<sphere>(saturn_center, 0.65, saturn));
    auto ring_gold = make_shared<lambertian>(color(0.70, 0.52, 0.29));
    auto ring_dark = make_shared<lambertian>(color(0.36, 0.24, 0.12));
    add_ring(world, saturn_center, 0.82, 1.02, ring_gold);
    add_ring(world, saturn_center, 1.06, 1.25, ring_dark);
    add_ring(world, saturn_center, 1.28, 1.40, ring_gold);

    auto gas_giant = make_shared<lambertian>(make_shared<image_texture>("../textures/jupitermap.jpg"));
    world.add(make_shared<sphere>(point3(3.7, 2.6, 2.0), 1.10, gas_giant));

    auto glass = make_shared<dielectric>(1.5);
    world.add(make_shared<sphere>(point3(-3.7, 7.1, -1.8), 0.60, glass));

    auto silver = make_shared<metal>(color(0.85, 0.88, 0.95), 0.08);
    // The ray's time selects a position between the two endpoints.
    world.add(make_shared<sphere>(point3(5.1, 6.6, 2.7),
                                  point3(5.4, 6.6, 2.9), 0.23, silver));

    // STAGE 5: OBSERVATORY ARCHITECTURE
    auto stone = make_shared<lambertian>(
        make_shared<image_texture>("../textures/observatory_stone.png"));
    auto trim = make_shared<lambertian>(color(0.46,0.36,0.22));
    auto inlay = make_shared<lambertian>(
        make_shared<image_texture>("../textures/celestial_floor.png"));
    add_platform(world, inlay);
    auto column = make_column(stone, trim);
    // Rear semicircle relative to the camera: no foreground columns.
    const vec3 right = unit_vector(vec3(17,0,11));
    const vec3 back = unit_vector(vec3(-11,0,17));
    for (double angle : {-75.0,-45.0,-15.0,15.0,45.0,75.0}) {
        double t=degrees_to_radians(angle);
        vec3 offset=10.5*(std::sin(t)*right+std::cos(t)*back);
        world.add(make_shared<translate>(column,offset));
    }

    // ========================================
    // SCENE LIGHTING
    // ========================================

    auto key_light_material =
        make_shared<diffuse_light>(
            color(14.0, 11.2, 8.4)
        );

    auto key = make_shared<quad>(
        point3(-5, 12, -4),
        vec3(4, 0, 0),
        vec3(0, 0, 4),
        key_light_material
    );

    world.add(key);
    lights.add(key);

    auto fill_light_material =
        make_shared<diffuse_light>(
            color(5.0, 7.0, 10.0)
        );

    auto fill = make_shared<quad>(
        point3(13, 8, -3),
        vec3(0, 4, 0),
        vec3(0, 0, 5),
        fill_light_material
    );

    world.add(fill);
    lights.add(fill);

    // ========================================
    // BVH ACCELERATION
    // ========================================

    world = hittable_list(
        make_shared<bvh_node>(world)
    );

    // ========================================
    // CAMERA
    // ========================================

    camera cam;

    cam.aspect_ratio = 16.0 / 9.0;

    cam.image_width =
        argc > 3 ? std::stoi(argv[3]) : 700;

    cam.samples_per_pixel =
        argc > 2 ? std::stoi(argv[2]) : 100;

    cam.max_depth = 50;

    cam.lookfrom = point3(11, 6, -17);
    cam.lookat = point3(0, 4.5, 0);
    cam.vup = vec3(0, 1, 0);

    cam.vfov = 32;

    cam.focus_dist =
        (cam.lookfrom - cam.lookat).length();

    // STAGE 7: finite-aperture camera.
    cam.defocus_angle = argc > 7 ? std::stod(argv[7]) : 0.20;

    cam.background = color(
        0.008, 0.012, 0.025
    );

    // ========================================
    // RENDERING CONFIGURATION
    // ========================================

    cam.num_threads =
        argc > 1 ? std::stoi(argv[1]) : 0;

    cam.render_seed = 4720;

    cam.importance_sampling = true;

    // STAGE 8: choose fixed or adaptive sampling (argument 10).
    const std::string mode = argc > 10 ? argv[10] : "adaptive";
    if (mode != "adaptive" && mode != "fixed") {
        std::cerr << "Sampling mode must be adaptive or fixed.\n";
        return 1;
    }
    cam.adaptive_sampling = (mode == "adaptive");
    cam.min_samples = 128;
    cam.adaptive_check_interval = 32;
    cam.relative_tolerance = 0.03;
    cam.absolute_tolerance = 0.002;
    cam.required_consecutive_checks = 3;
    if (argc > 11 && std::string(argv[11]) != "none")
        cam.sample_heatmap_filename = argv[11];
    if (argc > 12) cam.relative_tolerance = std::stod(argv[12]);

    cam.tone_mapping_enabled = true;

    // STAGE 7: HDR environment and exposure.
    const std::string hdr_path = argc > 5 ? argv[5] :
        "../textures/galaxy.hdr";
    cam.environment_strength = argc > 6 ? std::stod(argv[6]) : 1.5;
    cam.exposure = argc > 8 ? std::stod(argv[8]) : 0.25;

    if (!std::isfinite(cam.environment_strength) || cam.environment_strength < 0 ||
        !std::isfinite(cam.defocus_angle) || cam.defocus_angle < 0 || cam.defocus_angle >= 180 ||
        !std::isfinite(cam.exposure)) {
        std::cerr << "Invalid HDR or camera settings.\n";
        return 1;
    }
    if (hdr_path != "none") {
        cam.environment = make_shared<hdr_texture>(hdr_path.c_str());
    }
    // Optional linear HDR framebuffer output (PFM).
    if (argc > 9 && std::string(argv[9]) != "none")
        cam.hdr_output_filename = argv[9];
    std::clog << "HDR environment: " << hdr_path << '\n'
              << "Environment strength: " << cam.environment_strength << '\n'
              << "Defocus angle: " << cam.defocus_angle << '\n'
              << "Exposure: " << cam.exposure << '\n';

    std::clog << "Celestial Orrery - Stage 8\n";
    std::clog << "Registered light sources: "
              << lights.objects.size()
              << '\n';

    std::clog << "Sampling mode: " << mode << '\n'
              << "Relative tolerance: " << cam.relative_tolerance << '\n';
    cam.render(world, lights);
}
