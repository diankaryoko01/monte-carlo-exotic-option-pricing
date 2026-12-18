// ExoticBSEngine generates one Black-Scholes stock-price path
// using Gaussian random numbers from the RNG

#include "../../Include/Engines/ExoticBSEngine.hpp"
#include <cmath>

ExoticBSEngine::ExoticBSEngine(const Wrapper<PathDependent> &TheProduct_,
                               const Parameters &r_,
                               const Parameters &d_,
                               const Parameters &vol_,
                               const Wrapper<RandomBase> &TheGenerator_,
                               double Spot_)
    : ExoticEngine(TheProduct_, r_), // first build the base ExoticEngine part
      TheGenerator(TheGenerator_)    // store the RNG
{
    // Get the times at which the product wants to observe the stock price
    std::vector<double> Times = TheProduct_->GetLookAtTimes();

    // Number of monitoring times
    NumberOfTimes = Times.size();

    // Tell the RNG how many Gaussian numbers we need for each path
    TheGenerator->ResetDimensionality(NumberOfTimes);

    // Resize all vectors we will use later
    Drifts.resize(NumberOfTimes);
    StandardDeviations.resize(NumberOfTimes);
    Variates.resize(NumberOfTimes);

    // Just for safety check: if there are no monitoring times, just store log(Spot) and stop
    if (NumberOfTimes == 0)
    {
        LogSpot = std::log(Spot_);
        return;
    }

    // For the first time step: use interval [0, Times[0]]
    double Variance = vol_.IntegralSquare(0.0, Times[0]);

    // Drift for the first step under Black-Scholes:
    // integral of r - integral of d - 1/2 * variance
    Drifts[0] = r_.Integral(0.0, Times[0]) - d_.Integral(0.0, Times[0]) - 0.5 * Variance;

    // Standard deviation for the first step
    StandardDeviations[0] = std::sqrt(Variance);

    // For later time steps: use intervals [Times[j-1], Times[j]]
    for (unsigned long j = 1; j < NumberOfTimes; ++j)
    {
        double ThisVariance = vol_.IntegralSquare(Times[j - 1], Times[j]);

        Drifts[j] = r_.Integral(Times[j - 1], Times[j]) - d_.Integral(Times[j - 1], Times[j]) - 0.5 * ThisVariance;

        StandardDeviations[j] = std::sqrt(ThisVariance);
    }

    // Store the initial stock price in log form
    // We simulate the path in log-space, then exponentiate back to price
    LogSpot = std::log(Spot_);
}

void ExoticBSEngine::GetOnePath(std::vector<double> &SpotValues)
{
    // Ask the RNG for one full set of Gaussian random numbers
    TheGenerator->GetGaussians(Variates);

    // Start from log(S0)
    double CurrentLogSpot = LogSpot;

    // Build the path one step at a time
    for (unsigned long j = 0; j < NumberOfTimes; ++j)
    {
        // Black-Scholes log-price update:
        // log(S_new) = log(S_old) + drift + stddev * Gaussian
        CurrentLogSpot += Drifts[j];
        CurrentLogSpot += StandardDeviations[j] * Variates[j];

        // Convert back from log-price to actual stock price
        SpotValues[j] = std::exp(CurrentLogSpot);
    }
}