#include <iostream>

#include "../Include/Apps/ExoticAnalyticPricer.hpp"
#include "../Include/Apps/ExoticMCPricer.hpp"
#include "../Include/Apps/ExoticOption.hpp"
#include "../Include/Utils/MarketData.hpp"

int main()
{
     // 1a. Enter Option Inputs (set here for ease of switching between different option
    // types quickly for the same parameters).

    bool IsCall = true;
    double Strike = 110.0;
    double Barrier = 95.0; // for Barrier Option
    double Rebate = 3.0;   // for Barrier Option
    double Expiry = 0.5;

    // 1b. Bundle Market Inputs

    double Spot = 100.0;
    double InterestRate = 0.05;
    double DividendYield = 0.02;
    double Volatility = 0.20;

    MarketData TheMarketData{
        90.0,          // Spot
        InterestRate,  // InterestRate
        DividendYield, // DividendYield
        Volatility     // Volatility
    };

    // 1c. Bundle SimParams for MC Simulations
    //     (insert RandomGeneratorType and PricingEngineType directly into TheSimParams)

    unsigned int NumberOfDates = 52;
    unsigned int NumberOfPaths = 100000;

    ExoticMCPricer::SimParams TheSimParams{
        TheSimParams.NumberOfDates = NumberOfDates,                                        // NumberOfDates,
        TheSimParams.NumberOfPaths = NumberOfPaths,                                        // NumberOfPaths
        TheSimParams.GeneratorType = ExoticMCPricer::RandomGeneratorType::MersenneTwister, // RNG Type: MersenneTwister, Park Miller
        TheSimParams.VRType = ExoticMCPricer::VarianceReductionType::MomentMatching,       // VRType: None, AntiThetic, MomentMatching, Stratified
        TheSimParams.EngineType = ExoticMCPricer::PricingEngineType::ExoticBS,             // EngineType: ExoticBS (MC Sim.), ControlVariate
        // TheSimParams.ControlVariateCoeff = 1.0,                                         // Control variate coefficient input (not required - default = 1.0 already)
        // TheSimParams.StratifiedNumberOfStrata = 64,                                     // Stratified Sampling strata number  input (not required - default = 64)
        // TheSimParams.StratifiedDimensionality = NumberOfPaths                           // Stratified Sampling dimensionality  input (not required - default = NumberOfPaths)

    };

   // 1d. Generate Option Type (Uncomment the option type you want to use)

    // ExoticOption TheOption = ExoticOption::CreateArithmeticAsian(Strike,
    //                                                              Expiry,
    //                                                              NumberOfDates,
    //                                                              IsCall);

    ExoticOption TheOption = ExoticOption::CreateGeometricAsian(Strike,
                                                                Expiry,
                                                                NumberOfDates,
                                                                IsCall);

    // ExoticOption TheOption = ExoticOption::CreateBarrier(Strike,
    //                                                      Expiry,
    //                                                      NumberOfDates,
    //                                                      IsCall,
    //                                                      Barrier,
    //                                                      Rebate);

    // ExoticOption TheOption = ExoticOption::CreateLookback(Strike,
    //                                                         Expiry,
    //                                                         NumberOfDates,
    //                                                         IsCall);

    // 3. PriceMCSimulation

    ExoticMCPricer::MCResults MCResults = ExoticMCPricer::PriceMCSimulation(TheOption, TheMarketData, TheSimParams);

    // 4. Print MC Results

    // ExoticMCPricer::PrintMCResults(MCResults);

    // 5. Get the Analytical Benchmark Results

    double BenchmarkPrice = ExoticAnalyticPricer::PriceAnalyticSolution(TheOption, TheMarketData);

    // 6. Compare MC Results versus BenchmarkPrice

    std::cout << "The MC Option Price is..." << MCResults.Mean << std::endl;

    std::cout << "The true Option Price is..." << BenchmarkPrice << std::endl;

    std::cout << " MC 1.96 * Standard error is..." << 1.96 * MCResults.StandardError << std::endl;

    return 0;
}
