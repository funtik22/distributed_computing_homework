#ifndef LAB2_OPTION_OUTPUT_H
#define LAB2_OPTION_OUTPUT_H

#include "cli.h"

void print_result(const Config *cfg, int threads, double analytical,
                  double estimate, double elapsed);

#endif
