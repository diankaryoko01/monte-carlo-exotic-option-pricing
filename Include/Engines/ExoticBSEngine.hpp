
// # Engine Hierarchy

// - BASE CLASS: ExoticEngine.hpp + ExoticEngine.cpp
// - ExoticBSEngine
// - SUBCLASS: ExoticBSEngine.hpp + ExoticBSEngine.cpp

// Generates GBM paths under Black-Scholes.

// DoSimulation() owns the MC loop
// GetOnePath() has subclasses fill in the stochastic process
// precomp all discount factots from PossibleCashFlowTimes() so discounting is array search

// CONSTRUCTOR INPUTS:
// - const Wrapper<PathDependent>& TheProduct_,
// - const Parameters& Rr_, the interest rate for discounting
// - const Parameters& D_, dividend yield
// - const Parameters& Vov_, volatility
// - const Wrapper<RanddomBase>& TheGenerator_, the random number generator for the GBM paths
// - double Spot_, S_0

// DATA MEMBERS:
// - Wrapper<RandomBase> TheGenerator (private)
// - vector Drifts (private)
// - vector StandardDeviations (private)
// - double LogSpot (private)
// - unsigned long NumberOfTimes (private)
// - MJArray Variates (private)

// METHODS:
// - GetOnePath(SpotValues) fill spot values using GBM formula

// RELATIONSHIPS:
// - ExoticBSEngine holds RandomBase: via Wrapper<RandomBase> calls GetGaussians for each path
// - ExoticBSEngine inherits ExoticEngine, via Wrapper<RandomBase>, calls GetGaussians for each path

#pragma once

#include "ExoticEngine.hpp"
#include "../RNG/RandomBase.hpp"
#include "../Utils/Wrapper.hpp"
#include "../Utils/Parameters.hpp"
#include <vector>
// TODO
// 1. Write the constructor — get times from TheProduct, pre-compute Drifts[] and
//    StandardDeviations[] using integrals of r, d, vol; store LogSpot = log(Spot)
// 2. Implement GetOnePath() — call TheGenerator->GetGaussians(Variates), then loop:
//    LogSpot += Drifts[j] + StandardDeviations[j] * Variates[j]; SpotValues[j] = exp(LogSpot)

///////////////////////////////////////////////////////////////////////////////////////////////////

class ExoticBSEngine : public ExoticEngine
{
public:
    ExoticBSEngine(const Wrapper<PathDependent> &TheProduct_,
                   const Parameters &r_,
                   const Parameters &d_,
                   const Parameters &vol_,
                   const Wrapper<RandomBase> &TheGenerator_,
                   double Spot_);

    virtual void GetOnePath(std::vector<double> &SpotValues);
    virtual ~ExoticBSEngine() {}

private:
    Wrapper<RandomBase> TheGenerator;
    unsigned long NumberOfTimes;
    double LogSpot;
    std::vector<double> Drifts;
    std::vector<double> StandardDeviations;
    std::vector<double> Variates;
};