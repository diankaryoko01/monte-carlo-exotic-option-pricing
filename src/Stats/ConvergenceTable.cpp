#include "../../Include/Stats/ConvergenceTable.hpp"

#include <cmath>
#include <limits>

namespace
{
    constexpr double confidenceZValue = 1.96;
    constexpr std::size_t initialCheckpoint = 100;
}

ConvergenceTable::ConvergenceTable(const StatisticsMC& inner, double tolerance)
    : InnerGatherer(inner.clone()),
      PathsDone(0),
      NextCheckpoint(initialCheckpoint),
      Tolerance(tolerance),
      Converged(false),
      RunningSum(0.0),
      RunningSumSq(0.0),
      RunningSumCube(0.0),
      RunningSumQuad(0.0),
      RunningMin(std::numeric_limits<double>::max()),
      RunningMax(std::numeric_limits<double>::lowest())
{
}

ConvergenceTable::ConvergenceTable(const ConvergenceTable& original)
    : InnerGatherer(original.InnerGatherer->clone()),
      ResultsSoFar(original.ResultsSoFar),
      PathsDone(original.PathsDone),
      NextCheckpoint(original.NextCheckpoint),
      Tolerance(original.Tolerance),
      Converged(original.Converged),
      RunningSum(original.RunningSum),
      RunningSumSq(original.RunningSumSq),
      RunningSumCube(original.RunningSumCube),
      RunningSumQuad(original.RunningSumQuad),
      RunningMin(original.RunningMin),
      RunningMax(original.RunningMax),
      LogPaths(original.LogPaths),
      LogErrors(original.LogErrors)
{
}

StatisticsMC* ConvergenceTable::clone() const
{
    return new ConvergenceTable(*this);
}

void ConvergenceTable::DumpOneResult(double result)
{
    if (Converged)
    {
        return;
    }

    InnerGatherer->DumpOneResult(result);
    ++PathsDone;

    RunningSum += result;
    RunningSumSq += result * result;
    RunningSumCube += result * result * result;
    RunningSumQuad += result * result * result * result;

    if (result < RunningMin)
    {
        RunningMin = result;
    }

    if (result > RunningMax)
    {
        RunningMax = result;
    }

    if (PathsDone >= NextCheckpoint)
    {
        StoreCheckpoint();
        const std::size_t nextValue = static_cast<std::size_t>(std::ceil(static_cast<double>(NextCheckpoint) * 1.5));
        NextCheckpoint = (nextValue > NextCheckpoint) ? nextValue : NextCheckpoint + 1;
    }
}

std::vector<std::vector<double>> ConvergenceTable::GetResultsSoFar() const
{
    std::vector<std::vector<double>> results = ResultsSoFar;

    if (PathsDone == 0)
    {
        return results;
    }

    if (results.empty() || static_cast<std::size_t>(results.back()[0]) != PathsDone)
    {
        results.push_back(MakeSnapshotRow(true));
    }

    return results;
}

bool ConvergenceTable::HasConverged() const
{
    return Converged;
}

std::vector<double> ConvergenceTable::MakeSnapshotRow(bool includeCurrentPointInSlope) const
{
    const std::vector<std::vector<double>> innerResults = InnerGatherer->GetResultsSoFar();

    if (innerResults.empty() || innerResults[0].size() < 2 || PathsDone == 0)
    {
        return {};
    }

    const double mean = innerResults[0][0];
    const double variance = innerResults[0][1];
    const double stdDev = std::sqrt(variance);
    const double stdError = stdDev / std::sqrt(static_cast<double>(PathsDone));
    const double ciLower = mean - confidenceZValue * stdError;
    const double ciUpper = mean + confidenceZValue * stdError;

    double skewness = 0.0;
    double kurtosis = 0.0;

    if (stdDev > 0.0)
    {
        const double meanSquare = mean * mean;
        const double m3 = RunningSumCube / PathsDone - 3.0 * mean * (RunningSumSq / PathsDone) + 2.0 * meanSquare * mean;
        const double m4 = RunningSumQuad / PathsDone
                        - 4.0 * mean * (RunningSumCube / PathsDone)
                        + 6.0 * meanSquare * (RunningSumSq / PathsDone)
                        - 3.0 * meanSquare * meanSquare;

        skewness = m3 / std::pow(stdDev, 3);
        kurtosis = m4 / std::pow(stdDev, 4);
    }

    std::vector<double> slopePaths = LogPaths;
    std::vector<double> slopeErrors = LogErrors;

    if (includeCurrentPointInSlope && stdError > 0.0)
    {
        const double logPathsValue = std::log(static_cast<double>(PathsDone));

        if (slopePaths.empty() || slopePaths.back() != logPathsValue)
        {
            slopePaths.push_back(logPathsValue);
            slopeErrors.push_back(std::log(stdError));
        }
    }

    const double slope = ComputeSlope(slopePaths, slopeErrors);

    return {
        static_cast<double>(PathsDone),
        mean,
        variance,
        stdDev,
        stdError,
        ciLower,
        ciUpper,
        RunningMin,
        RunningMax,
        skewness,
        kurtosis,
        slope
    };
}

double ConvergenceTable::ComputeSlope(const std::vector<double>& logPathPoints,
                                      const std::vector<double>& logErrorPoints) const
{
    if (logPathPoints.size() < 2 || logPathPoints.size() != logErrorPoints.size())
    {
        return 0.0;
    }

    double sumX = 0.0;
    double sumY = 0.0;
    double sumXY = 0.0;
    double sumX2 = 0.0;

    for (std::size_t i = 0; i < logPathPoints.size(); ++i)
    {
        sumX += logPathPoints[i];
        sumY += logErrorPoints[i];
        sumXY += logPathPoints[i] * logErrorPoints[i];
        sumX2 += logPathPoints[i] * logPathPoints[i];
    }

    const double n = static_cast<double>(logPathPoints.size());
    const double denominator = n * sumX2 - sumX * sumX;

    if (denominator == 0.0)
    {
        return 0.0;
    }

    return (n * sumXY - sumX * sumY) / denominator;
}

void ConvergenceTable::StoreCheckpoint()
{
    const std::vector<double> snapshot = MakeSnapshotRow(false);

    if (snapshot.empty())
    {
        return;
    }

    ResultsSoFar.push_back(snapshot);

    const double stdError = snapshot[4];
    if (stdError > 0.0)
    {
        LogPaths.push_back(std::log(static_cast<double>(PathsDone)));
        LogErrors.push_back(std::log(stdError));
    }

    if (Tolerance > 0.0 && stdError < Tolerance)
    {
        Converged = true;
    }
}
