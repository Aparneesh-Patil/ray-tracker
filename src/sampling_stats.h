#ifndef SAMPLING_STATS_H
#define SAMPLING_STATS_H

#include "rtweekend.h"
#include <cmath>

class sampling_stats {
public:

    // Add a new sample using Welford's algorithm.
    void add(double sample) {

        ++count;

        double delta = sample - mean;

        mean += delta / count;

        double delta2 = sample - mean;

        m2 += delta * delta2;
    }

    int sample_count() const {
        return count;
    }

    double get_mean() const {
        return mean;
    }

    // Calculate the sample variance.
    double variance() const {

        if (count < 2)
            return infinity;

        return std::fmax(
            0.0,
            m2 / (count - 1)
        );
    }

    // Calculate the standard error of the mean.
    double standard_error() const {

        if (count < 2)
            return infinity;

        return std::sqrt(
            variance() / count
        );
    }

    // Approximate 95% confidence interval half-width.
    double confidence_interval() const {

        return 1.96 * standard_error();
    }

    // Determine whether enough samples have been collected.
    bool converged(
        double relative_tolerance,
        double absolute_tolerance
    ) const {

        if (count < 2)
            return false;

        double threshold =
            absolute_tolerance
            + relative_tolerance * std::fabs(mean);

        double error = confidence_interval();

        return std::isfinite(error)
            && error <= threshold;
    }

private:

    int count = 0;

    double mean = 0.0;

    double m2 = 0.0;
};


// Track the three color channels independently.
class pixel_sampling_stats {
public:

    void add(const color& sample) {

        red.add(sample.x());

        green.add(sample.y());

        blue.add(sample.z());
    }

    bool converged(
        double relative_tolerance,
        double absolute_tolerance
    ) const {

        return red.converged(
                   relative_tolerance,
                   absolute_tolerance
               )
            && green.converged(
                   relative_tolerance,
                   absolute_tolerance
               )
            && blue.converged(
                   relative_tolerance,
                   absolute_tolerance
               );
    }

private:

    sampling_stats red;

    sampling_stats green;

    sampling_stats blue;
};

#endif