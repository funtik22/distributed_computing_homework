#include <stdio.h>
#include <stdlib.h>

#include "cli.h"
#include "csv_writer.h"
#include "parallel_search.h"
#include "point.h"
#include "timer.h"

static const char OUTPUT_PATH[] = "mandelbrot.csv";

int main(int argc, char *argv[])
{
    Config cfg;
    if (!cli_parse(argc, argv, &cfg)) {
        cli_print_usage(argc > 0 ? argv[0] : "program");
        return EXIT_FAILURE;
    }

    PointBuffer points;
    double compute_start, compute_end, io_start, io_end;

    GET_TIME(compute_start);
    const bool found = parallel_search(cfg.npoints, cfg.nthreads, &points);
    GET_TIME(compute_end);
    if (!found) {
        return EXIT_FAILURE;
    }

    GET_TIME(io_start);
    const bool written = csv_write_points(OUTPUT_PATH, &points);
    GET_TIME(io_end);
    point_buffer_free(&points);
    if (!written) {
        return EXIT_FAILURE;
    }

    fprintf(stderr, "threads=%u points=%zu compute_time=%.6f io_time=%.6f\n",
            cfg.nthreads, cfg.npoints, compute_end - compute_start, io_end - io_start);
    return EXIT_SUCCESS;
}
