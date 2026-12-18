#pragma once

#include "../Apps/ExoticOption.hpp"
#include "../Utils/MarketData.hpp"

class ExoticAnalyticPricer

{
public:
    // Prices TheOption via benchmark AnalyticSolution given its Type
    static double PriceAnalyticSolution(const ExoticOption &TheOption,
                                        const MarketData &TheMarketData);
};