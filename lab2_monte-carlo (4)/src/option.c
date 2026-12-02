#include <math.h>

#include <omp.h>

#include "option.h"

typedef struct {
    double spot;
    double strike;
    double drift;
    double width;
    double discount;
} PayoffModel;

static double normal_cdf(double z)
{
    return 0.5 * erfc(-z * 0.70710678118654752440);
}

static double normal_quantile(double u)
{
    if (u < 0.02425 || u > 0.97575) {
        const double q = sqrt(-2.0 * log(fmin(u, 1.0 - u)));
        const double numerator =
            (((((-7.784894002430293e-3 * q - 3.223964580411365e-1) * q
                - 2.400758277161838) * q - 2.549732539343734) * q
                + 4.374664141464968) * q + 2.938163982698783);
        const double denominator =
            ((((7.784695709041462e-3 * q + 3.224671290700398e-1) * q
                + 2.445134137142996) * q + 3.754408661907416) * q
                + 1.0);
        const double lower = numerator / denominator;
        return u < 0.5 ? lower : -lower;
    }

    const double q = u - 0.5;
    const double x = q * q;
    const double numerator =
        (((((-3.969683028665376e1 * x + 2.209460984245205e2) * x
            - 2.759285104469687e2) * x + 1.383577518672690e2) * x
            - 3.066479806614716e1) * x + 2.506628277459239);
    const double denominator =
        (((((-5.447609879822406e1 * x + 1.615858368580409e2) * x
            - 1.556989798598866e2) * x + 6.680131188771972e1) * x
            - 1.328068155288572e1) * x + 1.0);
    return q * numerator / denominator;
}

static PayoffModel payoff_model(const Option *option)
{
    const double rate_time = option->rate * option->maturity;
    const double width = option->sigma * sqrt(option->maturity);
    return (PayoffModel){
        option->s0, option->strike, rate_time - 0.5 * width * width,
        width, exp(-rate_time)
    };
}

static double sum_range(const PayoffModel *model, GeneratorKind kind,
                        uint64_t seed, uint64_t begin, uint64_t count)
{
    Generator generator = generator_at(kind, seed, begin);
    double sum = 0.0;
    for (uint64_t i = 0; i < count; ++i) {
        const double z = normal_quantile(generator_next(&generator));
        const double terminal = model->spot * exp(model->drift + model->width * z);
        const double payoff = terminal - model->strike;
        sum += payoff < 0.0 ? 0.0 : payoff;
    }
    return sum;
}

double black_scholes_call(const Option *option)
{
    const double rate_time = option->rate * option->maturity;
    const double width = option->sigma * sqrt(option->maturity);
    const double log_moneyness = log(option->s0) - log(option->strike);
    const double d1 = (log_moneyness + rate_time) / width + 0.5 * width;
    const double d2 = d1 - width;
    return option->s0 * normal_cdf(d1)
        - option->strike * exp(-rate_time) * normal_cdf(d2);
}

double option_price_seq(const Option *option, GeneratorKind kind,
                        uint64_t seed, uint64_t npoints)
{
    const PayoffModel model = payoff_model(option);
    const double sum_payoffs = sum_range(&model, kind, seed, 0, npoints);
    return model.discount * (sum_payoffs / (double)npoints);
}

double option_price_parallel(const Option *option, GeneratorKind kind,
                             uint64_t seed, uint64_t npoints,
                             int nthreads, int *actual_threads)
{
    const PayoffModel model = payoff_model(option);
    double sum_payoffs = 0.0;

    #pragma omp parallel num_threads(nthreads) default(none) \
        shared(model, kind, seed, npoints, actual_threads) reduction(+:sum_payoffs)
    {
        const uint64_t p = (uint64_t)omp_get_num_threads();
        const uint64_t id = (uint64_t)omp_get_thread_num();
        const uint64_t block = npoints / p;
        const uint64_t extra = npoints % p;
        const uint64_t begin = id * block + (id < extra ? id : extra);
        const uint64_t count = block + (id < extra);

        if (id == 0) {
            *actual_threads = (int)p;
        }
        if (count != 0) {
            sum_payoffs += sum_range(&model, kind, seed, begin, count);
        }
    }

    return model.discount * (sum_payoffs / (double)npoints);
}
