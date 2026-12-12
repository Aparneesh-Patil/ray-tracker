#ifndef RTW_STB_IMAGE_H
#define RTW_STB_IMAGE_H

#define STB_IMAGE_IMPLEMENTATION
#define STBI_FAILURE_USERMSG
#include "../external/stb_image.h"

#include <algorithm>
#include <iostream>
#include <string>
#include <vector>
#include <stdexcept>
#include <memory>

class rtw_image {
    public:
        rtw_image(const char* filename) {
            int channels = 0;

            float* data = stbi_loadf(
                filename,
                &image_width,
                &image_height,
                &channels,
                3
            );

            if (!data) {
                image_width = 0;
                image_height = 0;

                std::cerr << "Could not load texture: " << filename << '\n';
                return;
            }

            std::size_t count =
                static_cast<std::size_t>(image_width)
                * image_height * 3;

            // Release stb memory even if allocating our vector fails.
            try {
                pixels.resize(count);
            }
            catch (...) {
                stbi_image_free(data);
                throw;
            }

            for (std::size_t i = 0; i < count; ++i)
                pixels[i] = float_to_byte(data[i]);

            stbi_image_free(data);

            std::clog << "Loaded texture: " << filename << " (" << image_width << " x " << image_height << ")\n";
        }

        int width() const {
            return image_width;
        }

        int height() const {
            return image_height;
        }

        const unsigned char* pixel_data(int x, int y) const {
            static const unsigned char magenta[] = {255, 0, 255};

            if (pixels.empty())
                return magenta;

            x = std::clamp(x, 0, image_width - 1);
            y = std::clamp(y, 0, image_height - 1);

            std::size_t offset =
                (static_cast<std::size_t>(y) * image_width + x) * 3;

            return pixels.data() + offset;
        }

    private:
        int image_width = 0;
        int image_height = 0;

        std::vector<unsigned char> pixels;

        static unsigned char float_to_byte(float value) {
            if (value <= 0.0f)
                return 0;

            if (value >= 1.0f)
                return 255;

            return static_cast<unsigned char>(256.0f * value);
        }
};

class hdr_image {
    public:
        hdr_image(const char* filename) {
            int channels = 0;

            if (!stbi_is_hdr(filename)) {
                throw std::runtime_error(
                    std::string("Not a valid HDR image: ")
                    + filename
                );
            }

            float* data = stbi_loadf(
                filename,
                &image_width,
                &image_height,
                &channels,
                3
            );

            if (!data) {
                throw std::runtime_error(
                    std::string("Could not load HDR image: ")
                    + filename
                );
            }

            // Automatically release stb_image memory.
            std::unique_ptr<float, decltype(&stbi_image_free)>
                image_data(data, stbi_image_free);

            std::size_t count =
                static_cast<std::size_t>(image_width)
                * image_height * 3;

            // Preserve the original floating-point values.
            pixels.assign(data, data + count);

            std::clog << "Loaded HDR image: " << filename << '\n';
        }

        int width() const {
            return image_width;
        }

        int height() const {
            return image_height;
        }

        const float* pixel_data(int x, int y) const {

            x = std::clamp(x, 0, image_width - 1);
            y = std::clamp(y, 0, image_height - 1);

            std::size_t offset =
                (static_cast<std::size_t>(y)
                * image_width + x) * 3;

            return pixels.data() + offset;
        }

    private:
        int image_width = 0;
        int image_height = 0;

        std::vector<float> pixels;
};

#endif