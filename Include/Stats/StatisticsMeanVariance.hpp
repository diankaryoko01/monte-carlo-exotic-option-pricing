// # Statistics Hierarchy

// - BASE CLASS: StatisticsMC.hpp
// - SUBCLASS: StatisticsMeanVariance.hpp + StatisticsMeanVariance.cpp
// - DECORATOR (implement later): ConvergenceTable.hpp + ConvergenceTable.cpp + anything from csv export files from individual assignment

// Core gatherer
// If following Joshi (see ch5 + ch 7), use Welford's method to get mean and variance in one pass
// Get SE = \sigma / \sqrt{N} and the 95% SE
// feel free to add more stats if you want, but at this stage idk what is informative, can add later

// DATA MEMBERS:
// double RunningSum (private) \sum PV
// double RunningSumSq (private) \sum PV^2
// unsigned int PathsDone (private) N

// METHODS:
// - DumpOneResult(double value), runningsum+=value, runningsumsq+=value^2, pathsdone++
// - GetResultsSoFar(), pure virtual, to be implemented by called for each path, returns [mean, varuiance, SE, CI_low, CI_high] (welcome to add more stats if you want)

// RELATIONSHIPS:
// - StatisticsMeanVariance inherits StatisticsMC

#pragma once

#include "StatisticsMC.hpp"
#include <vector>

// TODO
// 1. Write a default constructor — initialise all members to 0
// 2. Implement DumpOneResult() — RunningSum_ += value, RunningSumSq_ += value*value, PathsDone_++
// 3. Implement GetResultsSoFar() — compute and return [mean, variance, SE, CI_low, CI_high]

// TODO: Full explaination of class

class StatisticsMeanVariance : public StatisticsMC
{
public:
    StatisticsMeanVariance();

    virtual StatisticsMC *clone() const override;

    virtual void DumpOneResult(double result) override;

    virtual std::vector<std::vector<double>> GetResultsSoFar() const override;

private:
    double RunningSum;
    double RunningSumSq;
    double RunningSumCube;
    double RunningSumQuad;

    double Min;
    double Max;

    // TODO: unsigned int vs. unsigned long vs. size T.
    unsigned int PathsDone;
};