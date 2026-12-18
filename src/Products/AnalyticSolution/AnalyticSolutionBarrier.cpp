#include "../../../Include/Products/AnalyticSolution/AnalyticSolutionBarrier.hpp"
#include <cmath>
#include <stdexcept>
#include <iostream>

// Standard Down-and-Out Barrier Option - References: Haug - Pricing Option Formulas 2nd edition - 4.17.1
//
// All building blocks A-F are formulas taken straight from the textbook (pages 152-153)
//
// parameter formula references (for ease):
//
// x1 = Ln(S/X)/(sigma * sqrt(T)) + (1+mu)*sqrt(T)
// x2 = Ln(S/H)/(sigma * sqrt(T)) + (1+mu)*sqrt(T)
// y1 = Ln(H^2/(SX))/(sigma * sqrt(T)) + (1+mu)*sqrt(T)
// y2 = Ln(H/S)/(sigma * sqrt(T)) + (1+mu)*sqrt(T)
// z = Ln(H/S)/(sigma * sqrt(T)) + lambda*sqrt(T)
// mu = (b - 0.5 * sigma ^2)/ sigma ^2
// lambda = sqrt(mu^2 + 2r/ sigma^2)
// b = r - q (cost of carry)
//
// Signs: eta: +1 (down-and-out), phi = 1 (call), -1 (put)
//
////Down-and-out call (S > H):
//
// cdo(X >= H) = A - C + F [eta = 1, phi = 1]
// cdo(X < H) = B - D + F [eta = 1, phi = 1]
//
// Down-and-out put (S > H):
//
// pdo(X >= H) = A - B + C - D + F [eta = 1, phi = -1]
// pdo(X < H) = F [eta = 1, phi = -1]
//
//
// TODO: Condition (add to testing)
// x1 <= x2 <--> Ln(S/X) <=(S/H) <==> X >= H

double AnalyticSolutionBarrier::PriceOption(const ExoticOption &TheOption,
                                            const MarketData &TheMarketData) const

{
    const ExoticOption::OptionInfo TheOptionInfo = GetOptionInfo(TheOption);

    // Input Validation Check
    if (TheOptionInfo.Type != ExoticOption::ProductType::Barrier)
    {
        std::cerr << "AnalyticSolutionAsianBarrier: Option must be Barrier." << std::endl;
        throw std::invalid_argument("AnalyticSolutionBarrier: Option must be Barrier.");
    }
    if (TheMarketData.Spot < TheOptionInfo.Barrier)
    {
        std::cerr << "AnalyticalSolutionBarrier: Spot must be strictly equal to or above the Barrier (Down-and-out requires Spot >= Barrier at inception)." << std::endl;
        throw std::invalid_argument("AnalyticalSolutionBarrier: Spot must be equal to or above the Barrier (Down-and-out requires Spot >= Barrier at inception).");
    }
    if (TheOptionInfo.Strike <= 0.0 || TheOptionInfo.Barrier <= 0.0 || TheOptionInfo.Expiry <= 0.0 || TheMarketData.Spot <= 0.0 || TheMarketData.Volatility <= 0.0)
    {
        std::cerr << "AnalyticalSolutionBarrier: Spot, Strike, Barrier, Volatility and Expiry must be > 0." << std::endl;
        throw std::invalid_argument("AnalyticalSolutionBarrier: Spot, Strike, Barrier, Volatility and Expiry must be > 0.");
    }

    if (TheOptionInfo.Rebate < 0.0)
    {
        std::cerr << "AnalyticalSolutionBarrier: Rebate must be >= 0." << std::endl;
        throw std::invalid_argument("AnalyticalSolutionBarrier: Rebate must be >= 0.");
    }

    // discrete monitoring makes discrete barrier options more valuable than continuous monitoring ones
    // The MC coverges to discrete price regardless of paths. THe BGK shift corrects continuous formula
    // So that it will be broadly inline whith what MC simulation is trying to compute.

    double BarrierH;

    if (TheOptionInfo.NumberOfDates > 0)
    {
        const double dt = TheOptionInfo.Expiry / static_cast<double>(TheOptionInfo.NumberOfDates);
        BarrierH = BGKShift(TheOptionInfo.Barrier, TheMarketData.Volatility, dt, -1);
    }

    else
    {
        BarrierH = TheOptionInfo.Barrier;
    }

    // Build all MRR parameters then returns Call function or Put function

    const MRRParams MRRParams = BuildParams(TheMarketData.Spot, TheOptionInfo.Strike, BarrierH, TheOptionInfo.Rebate,
                                            TheMarketData.InterestRate, TheMarketData.DividendYield,
                                            TheMarketData.Volatility, TheOptionInfo.Expiry, TheOptionInfo.IsCall);

    if (TheOptionInfo.IsCall)
    {
        return DownAndOutCall(MRRParams);
    }
    else
    {
        return DownAndOutPut(MRRParams);
    }
}

// MMR building blocks A-F
// Haug 4.17.1 - Pricing Option Formulas - page 152

// A = phi * discountStock * N(phi x_1) - phi * discountedStrike * N(phi x_1 - sigma * sqrt(T))

double AnalyticSolutionBarrier::FactorA(const MRRParams &p)
{
    return p.phi * p.discountSpot * NormalCDF(p.phi * p.x1) - p.phi * p.discountStrike * NormalCDF(p.phi * p.x1 - p.phi * p.svt);
}

// B = phi * discountStock * N(phi x_2) - phi * discountedStrike * N(phi x_2 - sigma * sqrt(T))

double AnalyticSolutionBarrier::FactorB(const MRRParams &p)
{
    return p.phi * p.discountSpot * NormalCDF(p.phi * p.x2) - p.phi * p.discountStrike * NormalCDF(p.phi * p.x2 - p.phi * p.svt);
}

//  C = phi * discountStock * SpotWeight * N(eta y_1) - phi * discountedStrike * StrikeWeight * N(eta y_1 - sigma * sqrt(T))

double AnalyticSolutionBarrier::FactorC(const MRRParams &p)
{
    return p.phi * p.discountSpot * p.SpotWeight * NormalCDF(p.eta * p.y1) - p.phi * p.discountStrike * p.StrikeWeight * NormalCDF(p.eta * p.y1 - p.eta * p.svt);
}

//  D = phi * discountStock * SpotWeight * N(eta y_2) - phi * discountedStrike * StrikeWeight * N(eta y_2 - sigma * sqrt(T))

double AnalyticSolutionBarrier::FactorD(const MRRParams &p)
{
    return p.phi * p.discountSpot * p.SpotWeight * NormalCDF(p.eta * p.y2) - p.phi * p.discountStrike * p.StrikeWeight * NormalCDF(p.eta * p.y2 - p.eta * p.svt);
}

// E = discountStrike * [N(eta * x_2 - eta *svt) - StrikeWeight * N(eta * y2 - eta * svt)]

double AnalyticSolutionBarrier::FactorE(const MRRParams &p)
{
    return p.discountStrike * (NormalCDF(p.eta * p.x2 - p.eta * p.svt) - p.StrikeWeight * NormalCDF(p.eta * p.y2 - p.eta * p.svt));
}

//  F = R [ (H/S) ^(mu + lambda) * N(eta* z) + (H/S)^(mu-lambda)*N(eta *z - 2*eta * lambda * svt)]

// PV of the rebate R paid at the first-passage of time tau_H
//
// No need for explicit discounting as the risk-free rate is imbedded inside lambda
// so (H/S)^(mu +/- lambda) encodes the survival probability and its discounting
//
// The is the continuous monitoring equivalent to the of PathDependentBarrier paying the Rebate at monitoring index time
// i and then the ExoticEngine discounting as exp(-r * t_i)

double AnalyticSolutionBarrier::FactorF(const MRRParams &p)
{
    if (p.R == 0)
        return 0.0;

    const double BarrierSpotRatio = p.H / p.S;

    return p.R * ((std::pow(BarrierSpotRatio, p.mu + p.lambda) * NormalCDF(p.eta * p.z) + std::pow(BarrierSpotRatio, p.mu - p.lambda) * NormalCDF(p.eta * p.z - 2.0 * p.eta * p.lambda * p.svt)));
}

// DownAndOutCall and DownAndOutPut Pricers

// NOTE:
//
// Given condition x_1 <= x_2 <--> X >= H (Strike >= Barrier)
// since x_1 - x_2 = Ln(H/X)/svt, which is <= 0 iff X >= H)

// DownAndOut CALL
//
// cdo(X >= H) = A - C + F [eta = 1, phi = 1]
// cdo(X < H) = B - D [eta = 1, phi = 1]

double AnalyticSolutionBarrier::DownAndOutCall(const MRRParams &MRRParams)
{
    const double F = FactorF(MRRParams);

    if (MRRParams.x1 <= MRRParams.x2) // X >= H
    {
        return FactorA(MRRParams) - FactorC(MRRParams) + F;
    }
    else
    {
        return FactorB(MRRParams) - FactorD(MRRParams) + F; // X < H
    }
}

// DownAndOutPut:
//
// pdo(X >= H) = A - B + C - D + F [eta = 1, phi = -1]
// pdo(X < H) = F [eta = 1, phi = -1]

double AnalyticSolutionBarrier::DownAndOutPut(const MRRParams &MRRParams)
{
    const double F = FactorF(MRRParams); // X >= H

    if (MRRParams.x1 <= MRRParams.x2)
    {
        return FactorA(MRRParams) - FactorB(MRRParams) + FactorC(MRRParams) - FactorD(MRRParams) + F;
    }
    else // X < H
    {
        return F;
    }
}

// Build Params - compute all MRR Scalars from raw input or from AnalyticSolution helper functions

AnalyticSolutionBarrier::MRRParams
AnalyticSolutionBarrier::BuildParams(double S,
                                     double X,
                                     double H,
                                     double R,
                                     double r,
                                     double q,
                                     double sigma,
                                     double T,
                                     bool isCall)
{
    MRRParams p;

    const double b = CostOfCarry(r, q); // cost of carry

    p.mu = BarrierMu(b, sigma);
    p.lambda = BarrierLambda(b, sigma, r);
    p.svt = VolSqrtT(sigma, T);

    p.discountSpot = DiscountSpot(S, q, T);
    p.discountStrike = DiscountStrike(X, r, T);

    p.SpotWeight = std::pow(H / S, 2.0 * (p.mu + 1.0));
    p.StrikeWeight = std::pow(H / S, 2.0 * (p.mu));

    p.x1 = std::log(S / X) / p.svt + (1.0 + p.mu) * p.svt;
    p.x2 = std::log(S / H) / p.svt + (1.0 + p.mu) * p.svt;
    p.y1 = std::log((H * H) / (S * X)) / p.svt + (1.0 + p.mu) * p.svt;
    p.y2 = std::log(H / S) / p.svt + (1.0 + p.mu) * p.svt;
    p.z = std::log(H / S) / p.svt + p.lambda * p.svt;

    p.H = H;
    p.S = S;
    p.R = R;

    p.eta = 1;               // +1 always as down-and-out barrier
    p.phi = isCall ? 1 : -1; // 1 for Call, -1 for Put

    return p;
}

// Scalar helper functions for mu and lambda

double AnalyticSolutionBarrier::BarrierMu(double b, double sigma)
{
    return (b - 0.5 * sigma * sigma) / (sigma * sigma);
}

double AnalyticSolutionBarrier::BarrierLambda(double b, double sigma, double r)
{
    const double mu = BarrierMu(b, sigma);

    return std::sqrt(mu * mu + 2.0 * r / (sigma * sigma));
}

double AnalyticSolutionBarrier::BGKShift(double H, double sigma, double dt, int sign)
{
    static constexpr double BETA = 0.5826; // Taken directly from the book
    return H * std::exp(static_cast<double>(sign) * BETA * sigma * std::sqrt(dt));
}