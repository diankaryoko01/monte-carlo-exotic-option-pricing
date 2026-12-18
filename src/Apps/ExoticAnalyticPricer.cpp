#include "../../Include/Apps/ExoticAnalyticPricer.hpp"

#include "../../Include/Products/AnalyticSolution/AnalyticSolution.hpp"
#include "../../Include/Products/AnalyticSolution/AnalyticSolutionArithmeticAsian.hpp"
#include "../../Include/Products/AnalyticSolution/AnalyticSolutionGeometricAsian.hpp"
#include "../../Include/Products/AnalyticSolution/AnalyticSolutionBarrier.hpp"
#include "../../Include/Products/AnalyticSolution/AnalyticSolutionLookback.hpp"

#include <stdexcept>

// PricAnalyticSolution
//
//  User-facing analytic benchmark pricer
//  The ProductType is stored in ExoticOption an determines which analytic pricer is contructed
//
//  This was to help keep main.cpp and call for analysis simple

double ExoticAnalyticPricer::PriceAnalyticSolution(const ExoticOption &TheOption,
                                                   const MarketData &TheMarketData)

{
    const ExoticOption::OptionInfo TheOptionInfo = TheOption.GetOptionInfo();

    // Select AnalyticSolution based on interal ProductType held in TheOptionInfo
    switch (TheOptionInfo.Type)
    {
    case ExoticOption::ProductType::ArithmeticAsian:
    {
        AnalyticSolutionArithmeticAsian AnalyticSolutionPricer;
        return AnalyticSolutionPricer.PriceOption(TheOption, TheMarketData);
    }

    case ExoticOption::ProductType::GeometricAsian:
    {
        AnalyticSolutionGeometricAsian AnalyticSolutionPricer;
        return AnalyticSolutionPricer.PriceOption(TheOption, TheMarketData);
    }

    case ExoticOption::ProductType::Barrier:
    {
        AnalyticSolutionBarrier AnalyticSolutionPricer;
        return AnalyticSolutionPricer.PriceOption(TheOption, TheMarketData);
    }

    case ExoticOption::ProductType::Lookback:
    {
        AnalyticSolutionLookback AnalyticSolutionPricer;
        return AnalyticSolutionPricer.PriceOption(TheOption, TheMarketData);
    }

    default:
    {
        throw std::runtime_error("Invalid option type for analytical pricing selected.");
    }
    }
}