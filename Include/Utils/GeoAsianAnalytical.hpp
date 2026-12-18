#pragma once

#include <cmath>

// Closed-form price for a discretely monitored geometric-average Asian option under the Black-Scholes model.
// To be used as a control variate for ArithmeticAsian (usually approx ~.99 correlation, used in Kelly 2024)

inline double geoAsianAnalytical(double S0,
                                  double K,
                                  double r,
                                  double d,
                                  double sigma,
                                  double T,
                                  unsigned int n,
                                  bool isCall)
{
    double nn = static_cast<double>(n);

    // Mean and variance
    double m  = std::log(S0) + (r - d - 0.5 * sigma * sigma) * T * (nn + 1.0) / (2.0 * nn);
    double v2 = sigma * sigma * T * (nn + 1.0) * (2.0 * nn + 1.0) / (6.0 * nn * nn);
    double v  = std::sqrt(v2);

    // d1, d2
    double d1 = (m + v2 - std::log(K)) / v;
    double d2 = d1 - v;

    // Standard normal CDF
    auto N = [](double x) { return 0.5 * std::erfc(-x / std::sqrt(2.0)); };

    // mean of lognormal
    double forward = std::exp(m + 0.5 * v2);
    double df      = std::exp(-r * T);

    if (isCall)
        return df * (forward * N(d1) - K * N(d2));
    else
        return df * (K * N(-d2) - forward * N(-d1));
}
