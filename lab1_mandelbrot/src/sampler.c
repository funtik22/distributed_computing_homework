#include "sampler.h"

#include <math.h>

static const double SAMPLER_X_MIN = -2.0;
static const double SAMPLER_X_MAX = 0.5;
static const double SAMPLER_Y_MIN = -1.25;
static const double SAMPLER_Y_MAX = 1.25;

static const double R2_PHI2 = 1.32471795724474602596;
static const double R2_SEED = 0.5;

static double frac(double t)
{
    return t - floor(t);
}

Point sampler_candidate(uint64_t k)
{
    const double a1 = 1.0 / R2_PHI2;
    const double a2 = 1.0 / (R2_PHI2 * R2_PHI2);
    const double u = frac(R2_SEED + (double)k * a1);
    const double v = frac(R2_SEED + (double)k * a2);
    const Point p = {
        .x = SAMPLER_X_MIN + u * (SAMPLER_X_MAX - SAMPLER_X_MIN),
        .y = SAMPLER_Y_MIN + v * (SAMPLER_Y_MAX - SAMPLER_Y_MIN),
    };
    return p;
}
