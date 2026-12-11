#ifndef CAMERA_H
#define CAMERA_H

#include <iostream>
#include <limits>
#include "hittable.h"
#include "hittable_list.h"
#include "color.h"
#include "material.h"

#include <thread>
#include <vector>
#include <atomic>
#include <chrono>
#include <algorithm>
#include "hdr_writer.h"
#include <string>
#include "pdf.h"
#include "sampling_stats.h"
#include <fstream>
#include <cstdint>
#include <stdexcept>

class camera {
  public:
    double aspect_ratio = 16.0 / 9.0;
    int image_width = 400;
    int samples_per_pixel = 10;
    int max_depth = 10; // to prevent infinite recursion
    double vfov = 90;
    point3 lookfrom = point3(0,0,0);   
    point3 lookat   = point3(0,0,-1);  
    vec3   vup      = vec3(0,1,0); 
    double defocus_angle = 0;
    double focus_dist = 10;
    color background = color(0, 0, 0);
    int num_threads = 0;
    unsigned int render_seed = 4720;
    shared_ptr<texture> environment = nullptr;
    double environment_strength = 1.0;
    double exposure = 0.0;
    bool tone_mapping_enabled = false;
    std::string hdr_output_filename = "";
    bool importance_sampling = true;

    // Adaptive sampling configuration.
    bool adaptive_sampling = false;
    int min_samples = 64;
    int adaptive_check_interval = 16;
    double relative_tolerance = 0.05;
    double absolute_tolerance = 0.002;
    int required_consecutive_checks = 2;
    std::string sample_heatmap_filename = "";

    // public camera methods
    void render(
    const hittable_list& world,
    const hittable_list& lights = hittable_list()
) {

    // Validate sampling parameters.
    if (samples_per_pixel <= 0)
        throw std::invalid_argument(
            "Samples per pixel must be positive"
        );

    if (adaptive_sampling) {

        if (min_samples < 2 ||
            adaptive_check_interval <= 0 ||
            required_consecutive_checks <= 0 ||
            !std::isfinite(relative_tolerance) ||
            !std::isfinite(absolute_tolerance) ||
            relative_tolerance < 0 ||
            absolute_tolerance < 0) {

            throw std::invalid_argument(
                "Invalid adaptive sampling configuration"
            );
        }
    }

    initialize();

    // Determine thread count.
    int thread_count = num_threads;

    if (thread_count <= 0) {

        thread_count = static_cast<int>(
            std::thread::hardware_concurrency()
        );
    }

    thread_count = std::max(
        1,
        thread_count
    );

    thread_count = std::min(
        thread_count,
        image_height
    );

    // Total number of pixels.
    std::size_t pixel_count =
        static_cast<std::size_t>(image_width)
        * image_height;

    // Store the final floating-point colors.
    std::vector<color> framebuffer(
        pixel_count
    );

    // Store the number of samples used by each pixel.
    std::vector<int> sample_counts(
        pixel_count,
        0
    );

    // Dynamic row scheduling.
    std::atomic<int> next_row(0);

    // Rendering timer.
    auto start =
        std::chrono::steady_clock::now();

    std::clog << "Rendering with "
              << thread_count
              << " thread(s)\n";

    std::clog << "Adaptive sampling: "
              << (adaptive_sampling ? "ON" : "OFF")
              << '\n';

    std::clog << "Maximum samples per pixel: "
              << samples_per_pixel
              << '\n';

    // Worker function.
    auto worker = [&]() {

        while (true) {

            int j = next_row.fetch_add(
                1,
                std::memory_order_relaxed
            );

            if (j >= image_height)
                break;

            // Render every pixel in the assigned row.
            for (int i = 0; i < image_width; i++) {

                std::size_t index =
                    static_cast<std::size_t>(j)
                    * image_width + i;

                // Give each pixel a deterministic random seed.
                seed_random(
                    pixel_seed(index)
                );

                color pixel_color(0, 0, 0);

                pixel_sampling_stats stats;

                int samples_used = 0;

                int consecutive_checks = 0;

                // Generate samples for this pixel.
                for (int sample = 0;
                     sample < samples_per_pixel;
                     sample++) {

                    ray r = get_ray(i, j);

                    // Preserve importance sampling.
                    color sample_color = ray_color(
                        r,
                        max_depth,
                        world,
                        lights
                    );

                    // Accumulate linear HDR color.
                    pixel_color += sample_color;

                    ++samples_used;

                    // Fixed sampling uses the full sample count.
                    if (!adaptive_sampling)
                        continue;

                    // Update per-pixel variance estimates.
                    stats.add(sample_color);

                    // Do not stop before the minimum sample count.
                    if (samples_used < min_samples)
                        continue;

                    // Only check convergence periodically.
                    if (samples_used % adaptive_check_interval != 0)
                        continue;

                    // Check all three color channels.
                    bool converged = stats.converged(
                        relative_tolerance,
                        absolute_tolerance
                    );

                    if (converged) {

                        ++consecutive_checks;
                    }

                    else {

                        consecutive_checks = 0;
                    }

                    // Stop when sufficiently stable.
                    if (consecutive_checks >=
                        required_consecutive_checks) {

                        break;
                    }
                }

                // Average using the ACTUAL sample count.
                framebuffer[index] =
                    pixel_color /
                    static_cast<double>(samples_used);

                // Save the actual number of samples used.
                sample_counts[index] =
                    samples_used;
            }
        }
    };

    // Launch worker threads.
    std::vector<std::thread> workers;

    workers.reserve(thread_count);

    for (int i = 0; i < thread_count; i++) {

        workers.emplace_back(worker);
    }

    // Wait for all rendering to finish.
    for (auto& thread : workers) {

        thread.join();
    }

    // Stop the timer.
    auto end =
        std::chrono::steady_clock::now();

    double elapsed =
        std::chrono::duration<double>(
            end - start
        ).count();

    std::clog << "Rendering completed in "
              << elapsed
              << " seconds\n";

    // Calculate adaptive sampling statistics.
    std::uint64_t total_samples = 0;

    std::uint64_t converged_pixels = 0;

    int minimum_used = samples_per_pixel;

    int maximum_used = 0;

    for (int count : sample_counts) {

        total_samples += count;

        minimum_used = std::min(
            minimum_used,
            count
        );

        maximum_used = std::max(
            maximum_used,
            count
        );

        if (count < samples_per_pixel)
            ++converged_pixels;
    }

    std::uint64_t full_sample_count =
        static_cast<std::uint64_t>(pixel_count)
        * samples_per_pixel;

    double average_samples =
        static_cast<double>(total_samples)
        / pixel_count;

    double samples_saved =
        100.0 *
        (1.0 -
            static_cast<double>(total_samples)
            / full_sample_count);

    std::clog << "\n--- Sampling Statistics ---\n";

    std::clog << "Total pixels: "
              << pixel_count << '\n';

    std::clog << "Total samples: "
              << total_samples << '\n';

    std::clog << "Fixed sampling budget: "
              << full_sample_count << '\n';

    std::clog << "Average samples per pixel: "
              << average_samples << '\n';

    std::clog << "Minimum samples used: "
              << minimum_used << '\n';

    std::clog << "Maximum samples used: "
              << maximum_used << '\n';

    std::clog << "Pixels stopped early: "
              << converged_pixels << '\n';

    std::clog << "Samples saved: "
              << samples_saved << "%\n";

    // Save the original HDR framebuffer.
    if (!hdr_output_filename.empty()) {

        write_hdr_image(
            hdr_output_filename,
            framebuffer,
            image_width,
            image_height
        );
    }

    // Save the sample-count heatmap.
    if (!sample_heatmap_filename.empty()) {

        write_sample_heatmap(
            sample_heatmap_filename,
            sample_counts
        );
    }

    // Write the PPM header.
    std::cout << "P3\n"
              << image_width << ' '
              << image_height
              << "\n255\n";

    // Write the final image.
    for (const color& pixel : framebuffer) {

        color output_color = pixel;

        if (tone_mapping_enabled) {

            output_color = tone_map(
                pixel,
                exposure
            );
        }

        write_color(
            std::cout,
            output_color
        );
    }
}

  private:
    int    image_height;   
    double pixel_samples_scale;
    point3 center;         
    point3 upper_left_pixel_loc;    
    vec3   pixel_delta_u;  
    vec3   pixel_delta_v; 
    vec3   u, v, w;
    vec3   defocus_disk_u;       
    vec3   defocus_disk_v;             

    // private camera methods
    void initialize() {
        image_height = int(image_width / aspect_ratio);
        image_height = (image_height < 1) ? 1 : image_height;
        pixel_samples_scale = 1.0 / samples_per_pixel;
        
        center = lookfrom;

        double theta = degrees_to_radians(vfov);
        double h = std::tan(theta/2);
        double viewport_height = 2 * h * focus_dist;
        double viewport_width = viewport_height * (double(image_width)/image_height);

        w = unit_vector(lookfrom - lookat);
        u = unit_vector(cross(vup, w));
        v = cross(w, u);

        vec3 viewport_u = viewport_width * u;    
        vec3 viewport_v = viewport_height * -1 * v;  

        pixel_delta_u = viewport_u / image_width;
        pixel_delta_v = viewport_v / image_height;

        vec3 viewport_upper_left = center - (focus_dist * w) - viewport_u/2 - viewport_v/2;
        upper_left_pixel_loc = viewport_upper_left + 0.5 * (pixel_delta_u + pixel_delta_v);

        auto defocus_radius = focus_dist * std::tan(degrees_to_radians(defocus_angle / 2));
        defocus_disk_u = u * defocus_radius;
        defocus_disk_v = v * defocus_radius;
    }

    ray get_ray(int i, int j) const {
        auto offset = sample_square();

        auto pixel_sample = upper_left_pixel_loc + ((i + offset.x()) * pixel_delta_u) + ((j + offset.y()) * pixel_delta_v);

        auto ray_origin = (defocus_angle <= 0) ? center : defocus_disk_sample();

        auto ray_direction = pixel_sample - ray_origin;

        // Sample a random time during the exposure.
        auto ray_time = random_double();

        return ray(ray_origin, ray_direction, ray_time);
    }

    vec3 sample_square() const {
        // Returns the vector to a random point in the [-.5,-.5]-[+.5,+.5] unit square.
        return vec3(random_double() - 0.5, random_double() - 0.5, 0);
    }

    point3 defocus_disk_sample() const {
        // Returns a random point in the camera defocus disk.
        auto p = random_in_unit_disk();
        return center + (p.x() * defocus_disk_u) + (p.y() * defocus_disk_v);
    }

    color ray_color(const ray& r, int depth, const hittable& world, const hittable_list& lights) const {
        // Stop when the bounce limit is reached.
        if (depth <= 0)
            return color(0, 0, 0);

        hit_record rec;

        // Preserve HDR environment lighting.
        if (!world.hit(r, interval(0.001, infinity),rec))
            return sample_environment(r);   

        scatter_record srec;
        color color_from_emission = rec.mat->emitted(rec.u, rec.v, rec.p);

        // Emissive materials do not scatter.
        if (!rec.mat->scatter(r, rec, srec))
            return color_from_emission;

        // Handle metal and dielectric separately.
        if (srec.skip_pdf) {
            return color_from_emission + srec.attenuation * ray_color(srec.skip_pdf_ray, depth - 1, world, lights);
        }

        if (!srec.pdf_ptr)
            return color_from_emission;

        // Start with the material's sampling distribution.
        shared_ptr<pdf> sampling_pdf = srec.pdf_ptr;

        // Combine material sampling and light sampling.
        if (importance_sampling && !lights.objects.empty()) {

            auto light_pdf =
                make_shared<hittable_pdf>(
                    lights,
                    rec.p,
                    r.time()
                );

            sampling_pdf =
                make_shared<mixture_pdf>(
                    light_pdf,
                    srec.pdf_ptr
                );
        }

        // Generate a new scattering direction.
        vec3 direction = sampling_pdf->generate();

        if (direction.near_zero())
            return color_from_emission;

        ray scattered(rec.p, unit_vector(direction), r.time());

        // Evaluate the complete sampling PDF.
        double pdf_value = sampling_pdf->value(scattered.direction());

        // Avoid invalid probability densities.
        if (pdf_value <= 0.0 ||
            !std::isfinite(pdf_value))
            return color_from_emission;

        // Evaluate the material's scattering density.
        double scattering_pdf = rec.mat->scattering_pdf(r, rec, scattered);

        if (scattering_pdf <= 0.0 ||
            !std::isfinite(scattering_pdf))
            return color_from_emission;

        // Recursively calculate incoming illumination.
        color sample_color = ray_color(scattered, depth - 1, world, lights);

        // Monte Carlo PDF weighting.
        color color_from_scatter = srec.attenuation * scattering_pdf * sample_color / pdf_value;

        return color_from_emission + color_from_scatter;
    }
    
    color sample_environment(const ray& r) const {
        // Preserve the original background behavior.
        if (!environment)
            return background;

        vec3 direction = unit_vector(r.direction());
        double y = interval(-1, 1).clamp(direction.y());

        // Convert the direction to spherical coordinates.
        double theta = std::acos(-y);
        double phi = std::atan2(-direction.z(), direction.x()) + pi;

        // Convert spherical coordinates to UV coordinates.
        double u = phi / (2.0 * pi);
        double v = theta / pi;

        return environment_strength * environment->value(u, v, direction);
    }

    unsigned int pixel_seed(std::size_t index) const {
        std::uint64_t x = static_cast<std::uint64_t>(render_seed) + static_cast<std::uint64_t>(index) * 0x9e3779b97f4a7c15ULL;

        x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
        x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
        x = x ^ (x >> 31);

        return static_cast<unsigned int>(x ^ (x >> 32));
    }

    void write_sample_heatmap(const std::string& filename, const std::vector<int>& sample_counts) const {
        std::ofstream output(filename);

        if (!output) {
            throw std::runtime_error("Could not create sample heatmap: " + filename);
        }

        output << "P3\n" << image_width << ' ' << image_height << "\n255\n";
        int lower_bound = std::min(min_samples, samples_per_pixel);

        double sample_range = std::max(1, samples_per_pixel - lower_bound);

        for (int count : sample_counts) {
            double t;

            if (count >= samples_per_pixel) {
                t = 1.0;
            } else {
                t = (count - lower_bound) / sample_range;
            }

            t = interval(0.0, 1.0).clamp(t);
            double r;
            double g;
            double b;

            // Blue to cyan.
            if (t < 0.25) {
                r = 0.0;
                g = 4.0 * t;
                b = 1.0;
            } else if (t < 0.5) {
                r = 0.0;
                g = 1.0;
                b = 1.0 - 4.0 * (t - 0.25);
            } else if (t < 0.75) {
                r = 4.0 * (t - 0.5);
                g = 1.0;
                b = 0.0;
            } else {
                r = 1.0;
                g = 1.0 - 4.0 * (t - 0.75);
                b = 0.0;
            }

            // Write heatmap colors directly.
            // No gamma correction or tone mapping.
            output << static_cast<int>(255 * r) << ' ' << static_cast<int>(255 * g) << ' ' << static_cast<int>(255 * b) << '\n';
        }

        output.close();

        if (!output) {
            throw std::runtime_error("Failed writing sample heatmap: " + filename);
        }

        std::clog << "Saved sample heatmap: " << filename << '\n';
    }
};

#endif