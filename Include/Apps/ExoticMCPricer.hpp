#pragma once

#include "../Apps/ExoticOption.hpp"
#include "../Utils/MarketData.hpp"

class ExoticMCPricer
{
public:
    // Random number generators that can be used for the Monte Carlo simulations

    enum class RandomGeneratorType
    {
        MersenneTwister,
        ParkMiller,
        HaltonQMC
    };

    // Variance reduction methodology that can be used for the Monte Carlo simulation

    enum class VarianceReductionType
    {
        None,
        AntiThetic,
        MomentMatching,
        Stratified

    };

    // Pricing Engines

    enum class PricingEngineType
    {
        ExoticBS,
        ControlVariate
    };

    // Monte Carlo Setting

    // User inputs for the MC simulations

    struct SimParams

    {
        unsigned int NumberOfDates;
        unsigned int NumberOfPaths;
        RandomGeneratorType GeneratorType;
        VarianceReductionType VRType;
        PricingEngineType EngineType;
        unsigned int StratifiedNumberOfStrata = 64;
        unsigned int StratifiedDimensionality = NumberOfPaths;
        double ControlVariateCoeff = 1.0;
        unsigned long Seed = 1;
    };

    // MonteCarloResults
    //
    // Named summary statistics to be used by the MC engine rather than
    // Using indices from the output from a vector within a vector

    struct MCResults

    {
        double Mean;
        double Variance;
        double StandardDeviation;
        double StandardError;
        double ConfidenceIntervalLower;
        double ConfidenceIntervalUpper;
        double Min;
        double Max;
        double CoefficientOfVariation;
        double Skewness;
        double Kurtosis;
    };

    // Prices TheOption via MC simulation and PathDependent Option subclasses
    static MCResults PriceMCSimulation(const ExoticOption &TheOption,
                                       const MarketData &TheMarketData,
                                       const SimParams &TheSimParams);

    // Prices TheOption via benchmark AnalyticSolution  Option subclasses
    static double PriceAnalyticSolution(const ExoticOption &TheOption,
                                        const MarketData &TheMarketData);

    // Prints MC Simulation Results to terminal
    static void PrintMCResults(const MCResults &Results);
};
