#include "mandelbrot.h"

static const unsigned MAX_ITER = 1000;
static const double ESCAPE_RADIUS_SQ = 4.0;

static bool in_main_cardioid(double re, double im)
{
    const double dx = re - 0.25;
    const double q = dx * dx + im * im;
    return q * (q + dx) <= 0.25 * im * im;
}

static bool in_period2_bulb(double re, double im)
{
    const double dx = re + 1.0;
    return dx * dx + im * im <= 0.0625;
}

bool mandelbrot_contains(double re, double im)
{
    if (in_main_cardioid(re, im) || in_period2_bulb(re, im)) {
        return true;
    }
    double z_re = 0.0;
    double z_im = 0.0;
    for (unsigned iter = 0; iter < MAX_ITER; ++iter) {
        const double re_sq = z_re * z_re;
        const double im_sq = z_im * z_im;
        if (re_sq + im_sq > ESCAPE_RADIUS_SQ) {
            return false;
        }
        z_im = 2.0 * z_re * z_im + im;
        z_re = re_sq - im_sq + re;
    }
    return z_re * z_re + z_im * z_im <= ESCAPE_RADIUS_SQ;
}
