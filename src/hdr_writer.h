#ifndef HDR_WRITER_H
#define HDR_WRITER_H

#include "color.h"

#include <fstream>
#include <vector>
#include <string>
#include <stdexcept>
#include <cstdint>

inline void write_hdr_image(
    const std::string& filename,
    const std::vector<color>& framebuffer,
    int width,
    int height) {

    if (width <= 0 || height <= 0 ||
        framebuffer.size() !=
            static_cast<std::size_t>(width) * height) {

        throw std::runtime_error(
            "Invalid HDR framebuffer dimensions"
        );
    }

    std::ofstream output(
        filename,
        std::ios::binary
    );

    if (!output) {
        throw std::runtime_error(
            "Could not create HDR file: " + filename
        );
    }

    static_assert(
        sizeof(float) == 4,
        "PFM requires 32-bit floats"
    );

    // Determine machine byte order.
    std::uint16_t endian_test = 1;

    bool little_endian =
        *reinterpret_cast<unsigned char*>(
            &endian_test
        ) == 1;

    // PFM header.
    output << "PF\n";

    output << width << " "
           << height << "\n";

    output << (little_endian ? "-1.0\n" : "1.0\n");

    // PFM stores rows from bottom to top.
    for (int j = height - 1; j >= 0; j--) {

        for (int i = 0; i < width; i++) {

            const color& pixel =
                framebuffer[
                    static_cast<std::size_t>(j)
                    * width + i
                ];

            float rgb[3] = {
                static_cast<float>(pixel.x()),
                static_cast<float>(pixel.y()),
                static_cast<float>(pixel.z())
            };

            output.write(
                reinterpret_cast<const char*>(rgb),
                sizeof(rgb)
            );
        }
    }

    output.close();

    if (!output) {
        throw std::runtime_error(
            "Failed writing HDR image: " + filename
        );
    }

    std::clog << "Saved HDR image: "
              << filename << '\n';
}

#endif