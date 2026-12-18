// # Statistics Hierarchy

// - BASE CLASS: StatisticsMC.hpp
// - SUBCLASS: StatisticsMeanVariance.hpp + StatisticsMeanVariance.cpp
// - DECORATOR (implement later): ConvergenceTable.hpp + ConvergenceTable.cpp + anything from csv export files from individual assignment

// Interface for stats gathetrers
// Call once per DoSimulation

// METHODS:
// - DumpOneResult(double value), pure virtual, to be implemented by called for eachpath
// - GetResultsSoFar(), pure virtual, to be implemented by called for each path, returns [mean, varuiance, SE, CI_low, CI_high] (welcome to add more stats if you want)

// RELATIONSHIPS:
// - ExoticEngine uses StatisticsMC : passed into DoSimulation() to get DumpOneResult() for each path
// - ConvergenceTable decorates StatisticsMC: exports results
// - StatisticsMeanVariance inherits StatisticsMC

#pragma once

#include <vector>

// TODO
// 1. Declare DumpOneResult(double value) as pure virtual
// 2. Declare GetResultsSoFar() as pure virtual returning std::vector<std::vector<double>>
// 3. Declare a virtual destructor

// TODO

// COMPLETE RIP OF JOSHI BOOK

class StatisticsMC
{
public:
    StatisticsMC() {}

    virtual StatisticsMC *clone() const = 0;

    virtual void DumpOneResult(double result) = 0;

    virtual std::vector<std::vector<double>> GetResultsSoFar() const = 0;

    virtual ~StatisticsMC() {}
};