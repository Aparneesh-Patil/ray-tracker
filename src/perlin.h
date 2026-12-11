#ifndef PERLIN_H
#define PERLIN_H

#include "rtweekend.h"
#include "vec3.h"

class perlin {
public:
    perlin() {
        // Generate random gradient vectors.
        for (int i = 0; i < point_count; i++) {
            randvec[i] = random_unit_vector();
        }

        // Generate permutation tables.
        perlin_generate_perm(perm_x);
        perlin_generate_perm(perm_y);
        perlin_generate_perm(perm_z);
    }

    double noise(const point3& p) const {
        // Fractional coordinates inside the lattice cell.
        double u = p.x() - std::floor(p.x());
        double v = p.y() - std::floor(p.y());
        double w = p.z() - std::floor(p.z());

        // Integer coordinates of the lattice cell.
        int i = static_cast<int>(std::floor(p.x()));
        int j = static_cast<int>(std::floor(p.y()));
        int k = static_cast<int>(std::floor(p.z()));

        vec3 c[2][2][2];

        // Retrieve the gradients at all eight corners.
        for (int di = 0; di < 2; di++) {
            for (int dj = 0; dj < 2; dj++) {
                for (int dk = 0; dk < 2; dk++) {
                    c[di][dj][dk] = randvec[perm_x[(i + di) & 255] ^ perm_y[(j + dj) & 255] ^ perm_z[(k + dk) & 255]
                    ];
                }
            }
        }

        return perlin_interp(c, u, v, w);
    }

    double turb(const point3& p, int depth = 7) const {
        double accum = 0.0;
        point3 temp_p = p;
        double weight = 1.0;

        for (int i = 0; i < depth; i++) {
            accum += weight * noise(temp_p);

            weight *= 0.5;
            temp_p *= 2;
        }

        return std::fabs(accum);
    }

private:
    static const int point_count = 256;

    vec3 randvec[point_count];

    int perm_x[point_count];
    int perm_y[point_count];
    int perm_z[point_count];

    static void perlin_generate_perm(int* p) {
        for (int i = 0; i < point_count; i++) {
            p[i] = i;
        }

        permute(p, point_count);
    }

    static void permute(int* p, int n) {
        for (int i = n - 1; i > 0; i--) {
            int target = random_int(0, i);

            int temp = p[i];
            p[i] = p[target];
            p[target] = temp;
        }
    }

    static double perlin_interp(
        const vec3 c[2][2][2],
        double u,
        double v,
        double w) {

        // Hermite smoothing.
        double uu = u * u * (3 - 2 * u);
        double vv = v * v * (3 - 2 * v);
        double ww = w * w * (3 - 2 * w);

        double accum = 0.0;

        for (int i = 0; i < 2; i++) {
            for (int j = 0; j < 2; j++) {
                for (int k = 0; k < 2; k++) {
                    vec3 weight_v(u - i, v - j, w - k);
                    accum += (i * uu + (1 - i) * (1 - uu)) * (j * vv + (1 - j) * (1 - vv)) * (k * ww + (1 - k) * (1 - ww)) * dot(c[i][j][k], weight_v);
                }
            }
        }

        return accum;
    }
};

#endif