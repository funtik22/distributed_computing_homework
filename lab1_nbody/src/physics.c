#include "physics.h"

#include <math.h>

static const double G = 6.67430e-11;
static const double SOFTENING_SQ = 1e-12;

Vec3 pair_force(double m_q, Vec3 r_q, double m_k, Vec3 r_k)
{
    const Vec3 diff = vec3_sub(r_k, r_q);
    const double dist_sq = diff.x * diff.x + diff.y * diff.y + diff.z * diff.z + SOFTENING_SQ;
    const double dist_cube = dist_sq * sqrt(dist_sq);
    const double scale = G * m_q * m_k / dist_cube;
    return vec3_scale(diff, scale);
}

void euler_step(Vec3 *pos, Vec3 *vel, Vec3 force, double mass, double dt)
{
    *pos = vec3_add(*pos, vec3_scale(*vel, dt));
    *vel = vec3_add(*vel, vec3_scale(force, dt / mass));
}
