
// # Engine Hierarchy

// - BASE CLASS: ExoticEngine.hpp + ExoticEngine.cpp
// - ExoticBSEngine
// - SUBCLASS: ExoticBSEngine.hpp + ExoticBSEngine.cpp

// Runs MC sim & handles discounting
// Look at Joshi 7.2 - this is a template pattern

// DoSimulation() owns the MC loop
// GetOnePath() has subclasses fill in the stochastic process
// precomp all discount factots from PossibleCashFlowTimes() so discounting is array search

// CONSTRUCTOR INPUTS:
// - const Wrapper<PathDependent>& TheProduct_, the exotic that is priced
// - const Parameters& r_, the interest rate for discounting

// DATA MEMBERS:
// - Wrapper<PathDependent> TheProduct (private)
// - Parameters r (private)
// - vector Discounts (private)
// - mutable vector<CashFlow> TheCashFlows (private)

// METHODS:
// - GetOnePath(SpotValues) pure virtual, generates a path of spots
// - DoOnePath(SpotValues) discounts & sums cash flows for one path
// - DoSimulation(TheGathererm NumberOfPaths) MC Loop: calls GetOnePath -> DoOnePath -> DumpOneResult

// RELATIONSHIPS:
// - ExoticEngine holds PathDependent : via Wrapper<PathDependent> calls GetLookAtTimes, PossibleCashFlowTimes, CashFlows
// - ExoticEnginge uses StatisticsMC: passed into DOSimulation() for each path
// - ExoticBSEngine inherits ExoticEngine, GetOnePath() ia GBM

#pragma once

#include "../Products/PathDependent.hpp"
#include "../Utils/CashFlow.hpp"
#include "../Utils/Parameters.hpp"
#include "../Utils/Wrapper.hpp"
#include "../Stats/StatisticsMC.hpp"
#include <vector>

// TODO
// 1. Write the constructor taking Wrapper<PathDependent> and Parameters :
//    pre-compute Discounts[] from PossibleCashFlowTimes() and resize TheCashFlows
// 2. Implement DoSimulation() : loop over paths, call GetOnePath → DoOnePath → DumpOneResult
// 3. Implement DoOnePath() : iterate TheCashFlows, sum Amount * Discounts[TimeIndex]
// 4. Declare GetOnePath() as pure virtual

///////////////////////////////////////////////////////////////////////////////////////////////////

class ExoticEngine
{
public:
    ExoticEngine(const Wrapper<PathDependent> &TheProduct_, const Parameters &r_);
    virtual ~ExoticEngine() {}

    virtual void GetOnePath(std::vector<double> &SpotValues) = 0;              // generate one simulated stock-price path and store it in SpotValues
    void DoSimulation(StatisticsMC &TheGatherer, unsigned long NumberOfPaths); // this is the main Monte-Carlo loop
    double DoOnePath(const std::vector<double> &SpotValues) const;             // ask product to generate cash flows from the path

private:
    Wrapper<PathDependent> TheProduct;
    Parameters r;
    std::vector<double> Discounts;
    mutable std::vector<CashFlow> TheseCashFlows;
};