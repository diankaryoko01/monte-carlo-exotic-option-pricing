#include "../../Include/Apps/ExoticMCPricer.hpp"

#include "../../Include/Utils/Parameters.hpp"

#include "../../Include/RNG/RandomMersenneTwister.hpp"
#include "../../Include/RNG/RandomParkMiller.hpp"
#include "../../Include/RNG/RandomHalton.hpp"

#include "../../Include/RNG/VarianceReduction/AntiThetic.hpp"
#include "../../Include/RNG/VarianceReduction/MomentMatching.hpp"
#include "../../Include/RNG/VarianceReduction/Stratified.hpp"

#include "../../Include/Engines/ExoticBSEngine.hpp"
#include "../../Include/Engines/ControlVariateEngine.hpp"

#include "../../Include/Stats/StatisticsMeanVariance.hpp"

#include "../../Include/Products/AnalyticSolution/AnalyticSolution.hpp"
#include "../../Include/Products/AnalyticSolution/AnalyticSolutionArithmeticAsian.hpp"
#include "../../Include/Products/AnalyticSolution/AnalyticSolutionGeometricAsian.hpp"
#include "../../Include/Products/AnalyticSolution/AnalyticSolutionBarrier.hpp"
#include "../../Include/Products/AnalyticSolution/AnalyticSolutionLookback.hpp"

#include <iostream>
#include <stdexcept>



// Naming conventions need to be consistent across the project
// PriceMCSimulation
//
//  User-facing Monte Carlo pricing routine
//  The user provides the option contract, market data and simulation parameters
//
//  The routine then:
//
//  1. Builds the interval PathDependent product from ExoticOption
//  2. Build constant model parameters objects used by the engine
//  3. Construct the requested Random Number Generator.
//  4. Select and incoporate the Variation Reduction technique (if any)
//  5. Construct the statistics gatherer.
//  6. Selects the requested pricing engine and runs the MC Simulation
//  7. Returns the MC Simulation results in a named MCResults struct (easier to call that the indices from before)

ExoticMCPricer::MCResults ExoticMCPricer::PriceMCSimulation(const ExoticOption &TheOption,
                                                            const MarketData &TheMarketData,
                                                            const SimParams &TheSimParams)

{

    // 1. Builds the interval PathDependent product from ExoticOption

    const Wrapper<PathDependent> TheOptionContract = TheOption.CreateProduct();

    // 2. Build constant model parameters objects used by the engine

    // Set constant parameters interest rate = r, dividend yield = d, and volatility = sigma

    ParametersConstant rParam(TheMarketData.InterestRate);
    ParametersConstant dParam(TheMarketData.DividendYield);
    ParametersConstant volParam(TheMarketData.Volatility);

    // Store as general parameters objects to be used by the engine

    Parameters interestRate(rParam);
    Parameters dividendYield(dParam);
    Parameters volatility(volParam);

    // 3 . Construct the requested Random Number Generator.
    //
    // The generator produces one variate per period when
    // simulating a single path, so its dimensionality mathces
    // the number of observation times.

    Wrapper<RandomBase> TheGenerator;

    switch (TheSimParams.GeneratorType)
    {
    case RandomGeneratorType::MersenneTwister:
    {
        TheGenerator = Wrapper<RandomBase>(
            RandomMersenneTwister(TheSimParams.NumberOfDates, TheSimParams.Seed));
        break;
    }

    case RandomGeneratorType::ParkMiller:
    {
        TheGenerator = Wrapper<RandomBase>(
            RandomParkMiller(TheSimParams.NumberOfDates, TheSimParams.Seed));
        break;
    }

    case RandomGeneratorType::HaltonQMC:
    {
        TheGenerator = Wrapper<RandomBase>(
            RandomHalton(TheSimParams.NumberOfDates, TheSimParams.Seed));
        break;
    }

    default:
    {
        throw std::runtime_error("Invalid generator type selected");
    }
    }

    //  4. Select and incoporate the Variation Reduction technique (if any)

    switch (TheSimParams.VRType)
    {
    case VarianceReductionType::None:
    {
        break;
    }

    case VarianceReductionType::AntiThetic:
    {
        TheGenerator = AntiThetic(TheGenerator);
        break;
    }

    case VarianceReductionType::MomentMatching:
    {
        TheGenerator = Wrapper<RandomBase>(MomentMatching(TheGenerator, TheSimParams.NumberOfPaths));
        break;
    }

    case VarianceReductionType::Stratified:
    {
        TheGenerator = StratifiedSampling(TheSimParams.StratifiedDimensionality,
                                          TheSimParams.StratifiedNumberOfStrata);
        break;
    }

    default:
    {
        throw std::runtime_error("Invalid generator type selected");
    }
    }

    // 5. Construct statistics gatherer
    StatisticsMeanVariance TheGatherer;

    // 6. Selects the requested pricing engine and runs the MC Simulation

    switch (TheSimParams.EngineType)

    {
    case PricingEngineType::ExoticBS:
    {
        ExoticBSEngine TheEngine(TheOptionContract,
                                 interestRate,
                                 dividendYield,
                                 volatility,
                                 TheGenerator,
                                 TheMarketData.Spot);

        TheEngine.DoSimulation(TheGatherer, TheSimParams.NumberOfPaths);
        break;
    }

    case PricingEngineType::ControlVariate:
    {

        const ExoticOption::OptionInfo TheOptionInfo = TheOption.GetOptionInfo();

        // Set to c = 1.0
        ControlVariateEngine TheEngine(TheOptionContract,
                                       interestRate,
                                       dividendYield,
                                       volatility,
                                       TheGenerator,
                                       TheMarketData.Spot,
                                       TheOptionInfo.Strike,
                                       TheOptionInfo.Expiry,
                                       TheOptionInfo.IsCall,
                                       TheSimParams.ControlVariateCoeff);

        TheEngine.DoSimulation(TheGatherer, TheSimParams.NumberOfPaths);
        break;
    }

    default:
    {
        throw std::runtime_error("Invalid engine type selected.");
    }
    }

    // 7. Returns the MC Simulation results in a named MCResults struct

    // convert the exiting statistics output into a named MCResults struct

    const std::vector<std::vector<double>> OutputResults = TheGatherer.GetResultsSoFar();

    if (OutputResults.empty() || OutputResults[0].empty())
    {
        throw std::runtime_error("No simulation results available.");
    }

    return MCResults{
        OutputResults[0][0], // Mean
        OutputResults[0][1], // Variance
        OutputResults[0][2], // StandardDeviation
        OutputResults[0][3], // StandardError
        OutputResults[0][4], // ConfidenceIntervalLower
        OutputResults[0][5], // ConfidenceIntervalUpper
        OutputResults[0][6], // Min
        OutputResults[0][7], // Max
        OutputResults[0][8], // CoefficientOfVariation
        OutputResults[0][9], // Skewness
        OutputResults[0][10] // Kurtosis
    };
}

void ExoticMCPricer::PrintMCResults(const MCResults &MCResults)
{
    std::cout << "Pricer Results:" << std::endl;
    std::cout << "Mean: " << MCResults.Mean << std::endl;
    std::cout << "Variance: " << MCResults.Variance << std::endl;
    std::cout << "Std Dev: " << MCResults.StandardDeviation << std::endl;
    std::cout << "Std Error: " << MCResults.StandardError << std::endl;
    std::cout << "CI Lower: " << MCResults.ConfidenceIntervalLower << std::endl;
    std::cout << "CI Upper: " << MCResults.ConfidenceIntervalUpper << std::endl;
    std::cout << "Min: " << MCResults.Min << std::endl;
    std::cout << "Max: " << MCResults.Max << std::endl;
    std::cout << "Coeff Var: " << MCResults.CoefficientOfVariation << std::endl;
    std::cout << "Skewness: " << MCResults.Skewness << std::endl;
    std::cout << "Kurtosis: " << MCResults.Kurtosis << std::endl;
}
