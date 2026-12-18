#pragma once

#include "StatisticsMC.hpp"
#include <memory>
#include <vector>

class ConvergenceTable : public StatisticsMC
{
public:
    explicit ConvergenceTable(const StatisticsMC& inner, double tolerance = 0.0);
    ConvergenceTable(const ConvergenceTable& original);

    virtual StatisticsMC* clone() const override;
    virtual void DumpOneResult(double result) override;
    virtual std::vector<std::vector<double>> GetResultsSoFar() const override;

    bool HasConverged() const;

private:
    std::vector<double> MakeSnapshotRow(bool includeCurrentPointInSlope) const;
    double ComputeSlope(const std::vector<double>& logPathPoints,
                        const std::vector<double>& logErrorPoints) const;
    void StoreCheckpoint();

    std::unique_ptr<StatisticsMC> InnerGatherer;
    std::vector<std::vector<double>> ResultsSoFar;

    std::size_t PathsDone;
    std::size_t NextCheckpoint;

    double Tolerance;
    bool Converged;

    double RunningSum;
    double RunningSumSq;
    double RunningSumCube;
    double RunningSumQuad;
    double RunningMin;
    double RunningMax;

    std::vector<double> LogPaths;
    std::vector<double> LogErrors;
};
