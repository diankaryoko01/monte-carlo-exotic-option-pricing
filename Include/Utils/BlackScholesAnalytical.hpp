#pragma once

// closed-form European vanilla option price
// to be used as a control vatiate for barrier and lookback

#include <cmath>
#include <algorithm>

inline double blackScholesAnalytical(double S0, double K, double r,
                                     double d,
                                     double sigma, double T, bool isCall)
{
    if (T <= 0.0 || sigma <= 0.0 || S0 <= 0.0 || K <= 0.0)
    {
        double intrinsic = isCall ? S0 - K * std::exp(-r * T)
                                  : K * std::exp(-r * T) - S0;
        return std::max(intrinsic, 0.0);
    }

    double sqrtT = std::sqrt(T);
    double d1     = (std::log(S0 / K) + (r - d + 0.5 * sigma * sigma) * T) / (sigma * sqrtT);
    double d2    = d1 - sigma * sqrtT;

    // Standard normal CDF
    auto N = [](double x) { return 0.5 * std::erfc(-x / std::sqrt(2.0)); };

    double Sd = S0 * std::exp(-d * T);   // dividend-adjusted spot
    double Ke = K  * std::exp(-r * T);

    if (isCall)
        return  Sd * N(d1) - Ke * std::exp(-r * T) * N(d2);
    else
        return  Ke  * std::exp(-r * T) * N(-d2) - Sd * N(-d1);
}
