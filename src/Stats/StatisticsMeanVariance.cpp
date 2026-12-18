#include "../../Include/Stats/StatisticsMeanVariance.hpp"
#include <cmath>
#include <limits>

StatisticsMeanVariance::StatisticsMeanVariance()
    : RunningSum(0.0),
      RunningSumSq(0.0),
      RunningSumCube(0.0),
      RunningSumQuad(0.0),
      Min(std::numeric_limits<double>::max()),
      Max(std::numeric_limits<double>::lowest()),
      PathsDone(0)
{
}

StatisticsMC *StatisticsMeanVariance::clone() const
{
    return new StatisticsMeanVariance(*this);
}

void StatisticsMeanVariance::DumpOneResult(double result)
{
    ++PathsDone;

    RunningSum += result;
    RunningSumSq += result * result;
    RunningSumCube += result * result * result;
    RunningSumQuad += result * result * result * result;

    if (result < Min)
    {
        Min = result;
    }

    if (result > Max)
    {
        Max = result;
    }
}

std::vector<std::vector<double>> StatisticsMeanVariance::GetResultsSoFar() const
{
    std::vector<std::vector<double>> Results(1);

    if (PathsDone == 0)
    {
        return Results;
    }

    //

    double mean = RunningSum / PathsDone;

    double variance = 0.0;

    if (PathsDone > 1)
    {
        variance = (RunningSumSq - RunningSum * RunningSum / PathsDone) / (PathsDone - 1);
    }

    double stdDev = std::sqrt(variance);
    double stdError = stdDev / std::sqrt(PathsDone);

    double ciLower = mean - 1.96 * stdError;
    double ciUpper = mean + 1.96 * stdError;

    double coeffVar = 0.0;
    if (mean != 0.0)
    {
        coeffVar = stdDev / mean;
    }

    double skewness = 0.0;
    double kurtosis = 0.0;

    if (variance > 0.0)
    {
        double m3 = (RunningSumCube / PathsDone) - 3 * mean * (RunningSumSq / PathsDone) + 2 * mean * mean * mean;

        double m4 = (RunningSumQuad / PathsDone) - 4 * mean * (RunningSumCube / PathsDone) + 6 * mean * mean * (RunningSumSq / PathsDone) - 3 * mean * mean * mean * mean;

        skewness = m3 / std::pow(stdDev, 3);
        kurtosis = m4 / std::pow(stdDev, 4);
    }

    Results[0].push_back(mean);
    Results[0].push_back(variance);
    Results[0].push_back(stdDev);
    Results[0].push_back(stdError);
    Results[0].push_back(ciLower);
    Results[0].push_back(ciUpper);
    Results[0].push_back(Min);
    Results[0].push_back(Max);
    Results[0].push_back(coeffVar);
    Results[0].push_back(skewness);
    Results[0].push_back(kurtosis);

    return Results;
};
