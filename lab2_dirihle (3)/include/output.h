#ifndef DIRIHLE_OUTPUT_H
#define DIRIHLE_OUTPUT_H

#include "solver.h"

bool grid_write_csv(const char *path, const Grid *grid);
void print_result(const Config *cfg, const SolveResult *result, double seconds);

#endif
