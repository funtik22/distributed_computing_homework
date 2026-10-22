#ifndef PHYSICS_H
#define PHYSICS_H

#include "vec3.h"

Vec3 pair_force(double m_q, Vec3 r_q, double m_k, Vec3 r_k);

void euler_step(Vec3 *pos, Vec3 *vel, Vec3 force, double mass, double dt);

#endif
