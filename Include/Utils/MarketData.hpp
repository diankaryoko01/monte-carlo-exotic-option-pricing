#pragma once

// MarketData
//
// Shared struct containing all market inputs required for pricing

struct MarketData
{
    double Spot;
    double InterestRate;
    double DividendYield;
    double Volatility;

    MarketData(double Spot_ = 0.0,
               double InterestRate_ = 0.0,
               double DividendYield_ = 0.0,
               double Volatility_ = 0.0)
        : Spot(Spot_),
          InterestRate(InterestRate_),
          DividendYield(DividendYield_),
          Volatility(Volatility_) {}
};
