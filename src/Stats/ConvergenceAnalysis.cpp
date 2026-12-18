#include "../../Include/Stats/ConvergenceAnalysis.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <fstream>
#include <limits>
#include <map>
#include <numeric>
#include <tuple>
#include <utility>

namespace
{
// Used where a summary statistic cannot be estimated reliably, for example if
// there are not enough grid points to fit a log-log convergence slope
constexpr double kNaN = std::numeric_limits<double>::quiet_NaN();
}

ConvergenceAnalysis::ConvergenceAnalysis(const MarketData& marketData)
    : ConvergenceAnalysis(marketData, AnalysisSettings{}) {}

ConvergenceAnalysis::ConvergenceAnalysis(const MarketData& marketData, AnalysisSettings settings)
    : MarketData_(marketData), Settings_(settings) {}

std::vector<ConvergenceAnalysis::AnalysisRow> ConvergenceAnalysis::CompareVarianceReductionsPerOption(
    const NamedOption& optionCase,
    const std::vector<std::size_t>& pathGrid,
    const std::vector<std::size_t>& dateGrid,
    const std::vector<ExoticMCPricer::VarianceReductionType>& varianceReductions,
    ExoticMCPricer::RandomGeneratorType generatorType,
    ExoticMCPricer::PricingEngineType engineType) const
{
    std::vector<AnalysisRow> rows;
    for (const ExoticMCPricer::VarianceReductionType varianceReduction : varianceReductions)
    {
        const std::vector<AnalysisRow> scenarioRows = RunScenarioGrid(
            optionCase, MarketData_, "BaseCase", pathGrid, dateGrid, varianceReduction, generatorType, engineType);
        rows.insert(rows.end(), scenarioRows.begin(), scenarioRows.end());
    }
    return SortRows(rows);
}

std::vector<ConvergenceAnalysis::AnalysisRow> ConvergenceAnalysis::CompareOptionTypes(
    const std::vector<NamedOption>& optionCases,
    const std::vector<std::size_t>& pathGrid,
    const std::vector<std::size_t>& dateGrid,
    ExoticMCPricer::VarianceReductionType varianceReduction,
    ExoticMCPricer::RandomGeneratorType generatorType,
    ExoticMCPricer::PricingEngineType engineType) const
{
    std::vector<AnalysisRow> rows;
    for (const NamedOption& optionCase : optionCases)
    {
        const std::vector<AnalysisRow> scenarioRows = RunScenarioGrid(
            optionCase, MarketData_, "BaseCase", pathGrid, dateGrid, varianceReduction, generatorType, engineType);
        rows.insert(rows.end(), scenarioRows.begin(), scenarioRows.end());
    }
    return SortRows(rows);
}

std::vector<ConvergenceAnalysis::AnalysisRow> ConvergenceAnalysis::CompareOptionTypesUnderNaiveMonteCarlo(
    const std::vector<NamedOption>& optionCases,
    const std::vector<std::size_t>& pathGrid,
    const std::vector<std::size_t>& dateGrid,
    ExoticMCPricer::RandomGeneratorType generatorType,
    ExoticMCPricer::PricingEngineType engineType) const
{
    return CompareOptionTypes(optionCases, pathGrid, dateGrid, ExoticMCPricer::VarianceReductionType::None, generatorType, engineType);
}

std::vector<ConvergenceAnalysis::AnalysisRow> ConvergenceAnalysis::CompareEnginesPerOption(
    const NamedOption& optionCase,
    const std::vector<std::size_t>& pathGrid,
    const std::vector<std::size_t>& dateGrid,
    const std::vector<ExoticMCPricer::PricingEngineType>& engineTypes,
    ExoticMCPricer::VarianceReductionType varianceReduction,
    ExoticMCPricer::RandomGeneratorType generatorType) const
{
    std::vector<AnalysisRow> rows;
    for (const ExoticMCPricer::PricingEngineType engineType : engineTypes)
    {
        std::vector<AnalysisRow> scenarioRows = RunScenarioGrid(
            optionCase, MarketData_, "BaseCase", pathGrid, dateGrid, varianceReduction, generatorType, engineType);
        for (AnalysisRow& row : scenarioRows)
            row.MethodLabel = ToString(engineType);
        rows.insert(rows.end(), scenarioRows.begin(), scenarioRows.end());
    }
    return SortRows(rows);
}

std::vector<ConvergenceAnalysis::AnalysisRow> ConvergenceAnalysis::CompareStressScenarios(
    const std::vector<StressScenario>& scenarios,
    const std::vector<std::size_t>& pathGrid,
    const std::vector<std::size_t>& dateGrid,
    ExoticMCPricer::VarianceReductionType varianceReduction,
    ExoticMCPricer::RandomGeneratorType generatorType,
    ExoticMCPricer::PricingEngineType engineType) const
{
    std::vector<AnalysisRow> rows;
    for (const StressScenario& scenario : scenarios)
    {
        const std::vector<AnalysisRow> scenarioRows = RunScenarioGrid(
            scenario.OptionCase, scenario.MarketDataOverride, scenario.ScenarioLabel, pathGrid, dateGrid, varianceReduction, generatorType, engineType);
        rows.insert(rows.end(), scenarioRows.begin(), scenarioRows.end());
    }
    return SortRows(rows);
}

std::vector<ConvergenceAnalysis::SpeedSummary> ConvergenceAnalysis::SummariseConvergenceSpeed(
    const std::vector<AnalysisRow>& analysisRows) const
{
    // Group rows by scenario / option / method so each summary compares like with like
    std::map<std::tuple<std::string, std::string, std::string>, std::vector<AnalysisRow>> groupedRows;
    for (const AnalysisRow& row : analysisRows)
        groupedRows[{row.ScenarioLabel, row.OptionLabel, row.MethodLabel}].push_back(row);

    std::vector<SpeedSummary> summaries;
    for (auto& groupedEntry : groupedRows)
    {
        std::vector<AnalysisRow>& rows = groupedEntry.second;
        // Sort so the "first paths/dates that meet a target" really are the earliest ones
        std::sort(rows.begin(), rows.end(), [](const AnalysisRow& left, const AnalysisRow& right)
        {
            if (left.Paths != right.Paths)
                return left.Paths < right.Paths;
            return left.Dates < right.Dates;
        });

        SpeedSummary summary{};
        summary.ScenarioLabel = std::get<0>(groupedEntry.first);
        summary.OptionLabel = std::get<1>(groupedEntry.first);
        summary.MethodLabel = std::get<2>(groupedEntry.first);
        summary.ErrorTolerance = Settings_.ErrorTolerance;
        summary.SignificantFigureTarget = Settings_.SignificantFigureTarget;
        summary.StdErrorTarget = Settings_.StdErrorTarget;
        summary.CIWidthTarget = Settings_.CIWidthTarget;
        summary.CoverageTarget = Settings_.CoverageTarget;
        summary.BestRMSE = std::numeric_limits<double>::infinity();
        summary.BestMeanAbsoluteError = std::numeric_limits<double>::infinity();
        summary.BestCoverageRate = 0.0;
        summary.BestEfficiencyVarianceTime = std::numeric_limits<double>::infinity();
        summary.BestEfficiencySE2Time = std::numeric_limits<double>::infinity();

        const std::size_t maxDates = std::max_element(rows.begin(), rows.end(), [](const AnalysisRow& left, const AnalysisRow& right)
        {
            return left.Dates < right.Dates;
        })->Dates;

        // These vectors hold the log-log data used to estimate empirical convergence rates
        std::vector<double> errorSlopeX;
        std::vector<double> errorSlopeY;
        std::vector<double> stdErrorSlopeX;
        std::vector<double> stdErrorSlopeY;

        for (const AnalysisRow& row : rows)
        {
            summary.BestRMSE = std::min(summary.BestRMSE, row.RMSE);
            summary.BestMeanAbsoluteError = std::min(summary.BestMeanAbsoluteError, row.MeanAbsoluteError);
            summary.BestCoverageRate = std::max(summary.BestCoverageRate, row.CICoverageRate);
            summary.BestEfficiencyVarianceTime = std::min(summary.BestEfficiencyVarianceTime, row.EfficiencyVarianceTime);
            summary.BestEfficiencySE2Time = std::min(summary.BestEfficiencySE2Time, row.EfficiencySE2Time);

            if (!summary.ReachedErrorTolerance && row.MeetsErrorTolerance)
            {
                summary.ReachedErrorTolerance = true;
                summary.FirstPathsAtErrorTolerance = row.Paths;
                summary.FirstDatesAtErrorTolerance = row.Dates;
            }
            if (!summary.ReachedSignificantFigures && row.MeetsSignificantFigureTarget)
            {
                summary.ReachedSignificantFigures = true;
                summary.FirstPathsAtSignificantFigures = row.Paths;
                summary.FirstDatesAtSignificantFigures = row.Dates;
            }
            if (!summary.ReachedStdErrorTarget && row.MeetsStdErrorTarget)
            {
                summary.ReachedStdErrorTarget = true;
                summary.FirstPathsAtStdErrorTarget = row.Paths;
                summary.FirstDatesAtStdErrorTarget = row.Dates;
            }
            if (!summary.ReachedCIWidthTarget && row.MeetsCIWidthTarget)
            {
                summary.ReachedCIWidthTarget = true;
                summary.FirstPathsAtCIWidthTarget = row.Paths;
                summary.FirstDatesAtCIWidthTarget = row.Dates;
            }
            if (!summary.ReachedCoverageTarget && row.MeetsCoverageTarget)
            {
                summary.ReachedCoverageTarget = true;
                summary.FirstPathsAtCoverageTarget = row.Paths;
                summary.FirstDatesAtCoverageTarget = row.Dates;
            }

            if (row.Dates == maxDates && row.Paths > 0)
            {
                if (row.RMSE > 0.0)
                {
                    errorSlopeX.push_back(std::log(static_cast<double>(row.Paths)));
                    errorSlopeY.push_back(std::log(row.RMSE));
                }
                if (row.MeanStandardError > 0.0)
                {
                    stdErrorSlopeX.push_back(std::log(static_cast<double>(row.Paths)));
                    stdErrorSlopeY.push_back(std::log(row.MeanStandardError));
                }
            }
        }

        const AnalysisRow& finalRow = rows.back();
        summary.FinalMeanEstimate = finalRow.MeanEstimate;
        summary.FinalBenchmark = finalRow.BenchmarkPrice;
        summary.ErrorConvergenceSlope = ComputeSlopeFromLogLogPairs(errorSlopeX, errorSlopeY);
        summary.StdErrorConvergenceSlope = ComputeSlopeFromLogLogPairs(stdErrorSlopeX, stdErrorSlopeY);
        summaries.push_back(summary);
    }

    std::sort(summaries.begin(), summaries.end(), [](const SpeedSummary& left, const SpeedSummary& right)
    {
        if (left.ScenarioLabel != right.ScenarioLabel)
            return left.ScenarioLabel < right.ScenarioLabel;
        if (left.OptionLabel != right.OptionLabel)
            return left.OptionLabel < right.OptionLabel;
        return left.MethodLabel < right.MethodLabel;
    });
    return summaries;
}

void ConvergenceAnalysis::SaveRowsToCSV(const std::string& filename, const std::vector<AnalysisRow>& rows)
{
    std::ofstream file(filename);
    file << "ScenarioLabel,OptionLabel,MethodLabel,VarianceReduction,EngineType,GeneratorType,Paths,Dates,Replications,BenchmarkPrice,MeanEstimate,MeanAbsoluteError,RelativeError,Bias,BiasSquared,RMSE,EstimateVariance,EstimateStdDev,MeanStandardError,MeanCIWidth,CICoverageRate,MeanRuntimeSeconds,EfficiencyVarianceTime,EfficiencySE2Time,MeanSignificantFigures,BenchmarkDelta,MeanDeltaEstimate,DeltaAbsoluteError,BenchmarkVega,MeanVegaEstimate,VegaAbsoluteError,MeetsErrorTolerance,MeetsSignificantFigureTarget,MeetsStdErrorTarget,MeetsCIWidthTarget,MeetsCoverageTarget\n";
    for (const AnalysisRow& row : rows)
    {
        file << row.ScenarioLabel << "," << row.OptionLabel << "," << row.MethodLabel << ","
             << ToString(row.VarianceReduction) << "," << ToString(row.EngineType) << "," << ToString(row.GeneratorType) << ","
             << row.Paths << "," << row.Dates << "," << row.Replications << "," << row.BenchmarkPrice << ","
             << row.MeanEstimate << "," << row.MeanAbsoluteError << "," << row.RelativeError << "," << row.Bias << ","
             << row.BiasSquared << "," << row.RMSE << "," << row.EstimateVariance << "," << row.EstimateStdDev << ","
             << row.MeanStandardError << "," << row.MeanCIWidth << "," << row.CICoverageRate << "," << row.MeanRuntimeSeconds << ","
             << row.EfficiencyVarianceTime << "," << row.EfficiencySE2Time << "," << row.MeanSignificantFigures << ","
             << row.BenchmarkDelta << "," << row.MeanDeltaEstimate << "," << row.DeltaAbsoluteError << ","
             << row.BenchmarkVega << "," << row.MeanVegaEstimate << "," << row.VegaAbsoluteError << ","
             << row.MeetsErrorTolerance << "," << row.MeetsSignificantFigureTarget << "," << row.MeetsStdErrorTarget << ","
             << row.MeetsCIWidthTarget << "," << row.MeetsCoverageTarget << "\n";
    }
}

void ConvergenceAnalysis::SaveSpeedSummaryToCSV(const std::string& filename, const std::vector<SpeedSummary>& summaries)
{
    std::ofstream file(filename);
    file << "ScenarioLabel,OptionLabel,MethodLabel,ErrorTolerance,SignificantFigureTarget,StdErrorTarget,CIWidthTarget,CoverageTarget,ReachedErrorTolerance,ReachedSignificantFigures,ReachedStdErrorTarget,ReachedCIWidthTarget,ReachedCoverageTarget,FirstPathsAtErrorTolerance,FirstDatesAtErrorTolerance,FirstPathsAtSignificantFigures,FirstDatesAtSignificantFigures,FirstPathsAtStdErrorTarget,FirstDatesAtStdErrorTarget,FirstPathsAtCIWidthTarget,FirstDatesAtCIWidthTarget,FirstPathsAtCoverageTarget,FirstDatesAtCoverageTarget,BestRMSE,BestMeanAbsoluteError,BestCoverageRate,BestEfficiencyVarianceTime,BestEfficiencySE2Time,FinalMeanEstimate,FinalBenchmark,ErrorConvergenceSlope,StdErrorConvergenceSlope\n";
    for (const SpeedSummary& summary : summaries)
    {
        file << summary.ScenarioLabel << "," << summary.OptionLabel << "," << summary.MethodLabel << ","
             << summary.ErrorTolerance << "," << summary.SignificantFigureTarget << "," << summary.StdErrorTarget << ","
             << summary.CIWidthTarget << "," << summary.CoverageTarget << "," << summary.ReachedErrorTolerance << ","
             << summary.ReachedSignificantFigures << "," << summary.ReachedStdErrorTarget << "," << summary.ReachedCIWidthTarget << ","
             << summary.ReachedCoverageTarget << "," << summary.FirstPathsAtErrorTolerance << "," << summary.FirstDatesAtErrorTolerance << ","
             << summary.FirstPathsAtSignificantFigures << "," << summary.FirstDatesAtSignificantFigures << ","
             << summary.FirstPathsAtStdErrorTarget << "," << summary.FirstDatesAtStdErrorTarget << ","
             << summary.FirstPathsAtCIWidthTarget << "," << summary.FirstDatesAtCIWidthTarget << ","
             << summary.FirstPathsAtCoverageTarget << "," << summary.FirstDatesAtCoverageTarget << ","
             << summary.BestRMSE << "," << summary.BestMeanAbsoluteError << "," << summary.BestCoverageRate << ","
             << summary.BestEfficiencyVarianceTime << "," << summary.BestEfficiencySE2Time << ","
             << summary.FinalMeanEstimate << "," << summary.FinalBenchmark << "," << summary.ErrorConvergenceSlope << ","
             << summary.StdErrorConvergenceSlope << "\n";
    }
}

double ConvergenceAnalysis::ComputeSignificantFigures(double estimate, double benchmark)
{
    const double absoluteError = std::fabs(estimate - benchmark);
    if (absoluteError == 0.0)
        return std::numeric_limits<double>::infinity();
    if (std::fabs(benchmark) > 1e-12)
        return std::max(0.0, -std::log10(absoluteError / std::fabs(benchmark)));
    return std::max(0.0, -std::log10(absoluteError));
}

std::string ConvergenceAnalysis::ToString(ExoticOption::ProductType productType)
{
    switch (productType)
    {
    case ExoticOption::ProductType::ArithmeticAsian: return "ArithmeticAsian";
    case ExoticOption::ProductType::GeometricAsian: return "GeometricAsian";
    case ExoticOption::ProductType::Barrier: return "Barrier";
    case ExoticOption::ProductType::Lookback: return "Lookback";
    default: return "UnknownOptionType";
    }
}

std::string ConvergenceAnalysis::ToString(ExoticMCPricer::VarianceReductionType varianceReduction)
{
    switch (varianceReduction)
    {
    case ExoticMCPricer::VarianceReductionType::None: return "NaiveMonteCarlo";
    case ExoticMCPricer::VarianceReductionType::AntiThetic: return "AntiThetic";
    case ExoticMCPricer::VarianceReductionType::MomentMatching: return "MomentMatching";
    case ExoticMCPricer::VarianceReductionType::Stratified: return "Stratified";
    default: return "UnknownVarianceReduction";
    }
}

std::string ConvergenceAnalysis::ToString(ExoticMCPricer::PricingEngineType engineType)
{
    switch (engineType)
    {
    case ExoticMCPricer::PricingEngineType::ExoticBS: return "ExoticBS";
    case ExoticMCPricer::PricingEngineType::ControlVariate: return "ControlVariate";
    default: return "UnknownEngine";
    }
}

std::string ConvergenceAnalysis::ToString(ExoticMCPricer::RandomGeneratorType generatorType)
{
    switch (generatorType)
    {
    case ExoticMCPricer::RandomGeneratorType::MersenneTwister: return "MersenneTwister";
    case ExoticMCPricer::RandomGeneratorType::ParkMiller: return "ParkMiller";
    case ExoticMCPricer::RandomGeneratorType::HaltonQMC: return "HaltonQMC";
    default: return "UnknownGenerator";
    }
}

std::vector<ConvergenceAnalysis::AnalysisRow> ConvergenceAnalysis::RunScenarioGrid(
    const NamedOption& optionCase,
    const MarketData& marketData,
    const std::string& scenarioLabel,
    const std::vector<std::size_t>& pathGrid,
    const std::vector<std::size_t>& dateGrid,
    ExoticMCPricer::VarianceReductionType varianceReduction,
    ExoticMCPricer::RandomGeneratorType generatorType,
    ExoticMCPricer::PricingEngineType engineType) const
{
    std::vector<AnalysisRow> rows;
    const ExoticOption::OptionInfo optionInfo = optionCase.Option.GetOptionInfo();
    const std::string optionLabel = optionCase.Label.empty() ? ToString(optionInfo.Type) : optionCase.Label;

    std::string methodLabel = ToString(varianceReduction);
    if (varianceReduction == ExoticMCPricer::VarianceReductionType::None)
        methodLabel += "_" + ToString(engineType);

    // Rebuild the option at each dates level so the analysis captures convergence in both
    // the number of simulated paths and the number of monitoring dates
    for (const std::size_t dates : dateGrid)
    {
        const ExoticOption pricedOption = RebuildOptionForDates(optionCase.Option, dates);
        const double benchmarkForDates = ExoticAnalyticPricer::PriceAnalyticSolution(pricedOption, marketData);
        const double benchmarkDelta = ComputeBenchmarkDelta(pricedOption, marketData);
        const double benchmarkVega = ComputeBenchmarkVega(pricedOption, marketData);

        for (const std::size_t paths : pathGrid)
        {
            // Store the repeated-replication outputs so we can compute RMSE, empirical coverage,
            // runtime averages, and the spread of the estimates at this grid point
            std::vector<double> estimates;
            std::vector<double> standardErrors;
            std::vector<double> ciWidths;
            std::vector<double> runtimes;
            std::vector<double> significantFigures;
            std::vector<double> deltas;
            std::vector<double> vegas;
            std::size_t coverageCount = 0;

            estimates.reserve(Settings_.Replications);
            standardErrors.reserve(Settings_.Replications);
            ciWidths.reserve(Settings_.Replications);
            runtimes.reserve(Settings_.Replications);
            significantFigures.reserve(Settings_.Replications);
            deltas.reserve(Settings_.Replications);
            vegas.reserve(Settings_.Replications);

            for (std::size_t replication = 0; replication < Settings_.Replications; ++replication)
            {
                const ReplicationStats replicationStats = RunReplication(
                    pricedOption, marketData, paths, dates, replication, varianceReduction, generatorType, engineType);

                estimates.push_back(replicationStats.Estimate);
                standardErrors.push_back(replicationStats.StandardError);
                ciWidths.push_back(replicationStats.CIUpper - replicationStats.CILower);
                runtimes.push_back(replicationStats.RuntimeSeconds);
                significantFigures.push_back(ComputeSignificantFigures(replicationStats.Estimate, benchmarkForDates));
                deltas.push_back(replicationStats.DeltaEstimate);
                vegas.push_back(replicationStats.VegaEstimate);

                if (benchmarkForDates >= replicationStats.CILower && benchmarkForDates <= replicationStats.CIUpper)
                    ++coverageCount;
            }

            // Aggregate the repeated runs into one summary row for this grid point
            const double meanEstimate = ComputeMean(estimates);
            const double bias = meanEstimate - benchmarkForDates;
            const double estimateVariance = ComputeSampleVariance(estimates, meanEstimate);
            const double meanStdError = ComputeMean(standardErrors);
            const double meanCIWidth = ComputeMean(ciWidths);
            const double meanRuntime = ComputeMean(runtimes);
            const double meanDelta = ComputeMean(deltas);
            const double meanVega = ComputeMean(vegas);

            AnalysisRow row{};
            row.ScenarioLabel = scenarioLabel;
            row.OptionLabel = optionLabel;
            row.MethodLabel = methodLabel;
            row.VarianceReduction = varianceReduction;
            row.EngineType = engineType;
            row.GeneratorType = generatorType;
            row.Paths = paths;
            row.Dates = dates;
            row.Replications = Settings_.Replications;
            row.BenchmarkPrice = benchmarkForDates;
            row.MeanEstimate = meanEstimate;
            row.MeanAbsoluteError = ComputeMeanAbsoluteError(estimates, benchmarkForDates);
            row.RelativeError = ComputeRelativeError(row.MeanAbsoluteError, benchmarkForDates);
            row.Bias = bias;
            row.BiasSquared = bias * bias;
            row.RMSE = ComputeRMSE(estimates, benchmarkForDates);
            row.EstimateVariance = estimateVariance;
            row.EstimateStdDev = std::sqrt(estimateVariance);
            row.MeanStandardError = meanStdError;
            row.MeanCIWidth = meanCIWidth;
            row.CICoverageRate = static_cast<double>(coverageCount) / static_cast<double>(Settings_.Replications);
            row.MeanRuntimeSeconds = meanRuntime;
            row.EfficiencyVarianceTime = estimateVariance * meanRuntime;
            row.EfficiencySE2Time = meanStdError * meanStdError * meanRuntime;
            row.MeanSignificantFigures = ComputeMean(significantFigures);
            row.BenchmarkDelta = benchmarkDelta;
            row.MeanDeltaEstimate = meanDelta;
            row.DeltaAbsoluteError = std::fabs(meanDelta - benchmarkDelta);
            row.BenchmarkVega = benchmarkVega;
            row.MeanVegaEstimate = meanVega;
            row.VegaAbsoluteError = std::fabs(meanVega - benchmarkVega);
            row.MeetsErrorTolerance = row.RMSE <= Settings_.ErrorTolerance;
            row.MeetsSignificantFigureTarget = row.MeanSignificantFigures >= Settings_.SignificantFigureTarget;
            row.MeetsStdErrorTarget = row.MeanStandardError <= Settings_.StdErrorTarget;
            row.MeetsCIWidthTarget = row.MeanCIWidth <= Settings_.CIWidthTarget;
            row.MeetsCoverageTarget = row.CICoverageRate >= Settings_.CoverageTarget;
            rows.push_back(row);
        }
    }

    return rows;
}

ExoticOption ConvergenceAnalysis::RebuildOptionForDates(const ExoticOption& option, std::size_t dates) const
{
    const ExoticOption::OptionInfo optionInfo = option.GetOptionInfo();
    switch (optionInfo.Type)
    {
    case ExoticOption::ProductType::ArithmeticAsian:
        return ExoticOption::CreateArithmeticAsian(optionInfo.Strike, optionInfo.Expiry, static_cast<unsigned int>(dates), optionInfo.IsCall);
    case ExoticOption::ProductType::GeometricAsian:
        return ExoticOption::CreateGeometricAsian(optionInfo.Strike, optionInfo.Expiry, static_cast<unsigned int>(dates), optionInfo.IsCall);
    case ExoticOption::ProductType::Barrier:
        return ExoticOption::CreateBarrier(optionInfo.Strike, optionInfo.Expiry, static_cast<unsigned int>(dates), optionInfo.IsCall, optionInfo.Barrier, optionInfo.Rebate);
    case ExoticOption::ProductType::Lookback:
        return ExoticOption::CreateLookback(optionInfo.Strike, optionInfo.Expiry, static_cast<unsigned int>(dates), optionInfo.IsCall);
    default:
        return option;
    }
}

ConvergenceAnalysis::ReplicationStats ConvergenceAnalysis::RunReplication(
    const ExoticOption& option,
    const MarketData& marketData,
    std::size_t paths,
    std::size_t dates,
    std::size_t replicationIndex,
    ExoticMCPricer::VarianceReductionType varianceReduction,
    ExoticMCPricer::RandomGeneratorType generatorType,
    ExoticMCPricer::PricingEngineType engineType) const
{
    const unsigned long seed = static_cast<unsigned long>(97 + replicationIndex * 104729 + paths * 31 + dates * 17);

    // Use a deterministic but changing seed so replications are independent enough for analysis
    // while still being reproducible from one run of the program to the next
    ExoticMCPricer::SimParams simParams{};
    simParams.NumberOfDates = static_cast<unsigned int>(dates);
    simParams.NumberOfPaths = static_cast<unsigned int>(paths);
    simParams.GeneratorType = generatorType;
    simParams.VRType = varianceReduction;
    simParams.EngineType = engineType;
    simParams.StratifiedDimensionality = static_cast<unsigned int>(paths);
    simParams.StratifiedNumberOfStrata = static_cast<unsigned int>(std::max<std::size_t>(2, std::min<std::size_t>(paths, 64)));
    simParams.ControlVariateCoeff = 1.0;
    simParams.Seed = seed;

    const auto startTime = std::chrono::steady_clock::now();
    const ExoticMCPricer::MCResults baseResult = ExoticMCPricer::PriceMCSimulation(option, marketData, simParams);
    const auto endTime = std::chrono::steady_clock::now();

    // Central finite differences are used for delta and vega estimates so the same replication
    // can contribute both price-convergence and Greek-convergence diagnostics
    const double spotBump = std::max(1e-6, marketData.Spot * Settings_.SpotBumpRelative);
    const double volBump = std::max(1e-6, Settings_.VolatilityBumpAbsolute);

    MarketData spotUp = marketData;
    MarketData spotDown = marketData;
    MarketData volUp = marketData;
    MarketData volDown = marketData;
    spotUp.Spot += spotBump;
    spotDown.Spot = std::max(1e-6, spotDown.Spot - spotBump);
    volUp.Volatility += volBump;
    volDown.Volatility = std::max(1e-6, volDown.Volatility - volBump);

    const ExoticMCPricer::MCResults spotUpResult = ExoticMCPricer::PriceMCSimulation(option, spotUp, simParams);
    const ExoticMCPricer::MCResults spotDownResult = ExoticMCPricer::PriceMCSimulation(option, spotDown, simParams);
    const ExoticMCPricer::MCResults volUpResult = ExoticMCPricer::PriceMCSimulation(option, volUp, simParams);
    const ExoticMCPricer::MCResults volDownResult = ExoticMCPricer::PriceMCSimulation(option, volDown, simParams);

    ReplicationStats stats{};
    stats.Estimate = baseResult.Mean;
    stats.StandardError = baseResult.StandardError;
    stats.CILower = baseResult.ConfidenceIntervalLower;
    stats.CIUpper = baseResult.ConfidenceIntervalUpper;
    stats.RuntimeSeconds = std::chrono::duration<double>(endTime - startTime).count();
    stats.DeltaEstimate = (spotUpResult.Mean - spotDownResult.Mean) / (spotUp.Spot - spotDown.Spot);
    stats.VegaEstimate = (volUpResult.Mean - volDownResult.Mean) / (volUp.Volatility - volDown.Volatility);
    return stats;
}

double ConvergenceAnalysis::ComputeBenchmarkDelta(const ExoticOption& option, const MarketData& marketData) const
{
    // Benchmark Greeks are not exposed directly by the analytic pricers, so we estimate them
    // consistently using the same central-difference idea as the Monte Carlo Greeks
    const double bump = std::max(1e-6, marketData.Spot * Settings_.SpotBumpRelative);
    MarketData upMarket = marketData;
    MarketData downMarket = marketData;
    upMarket.Spot += bump;
    downMarket.Spot = std::max(1e-6, downMarket.Spot - bump);
    const double upPrice = ExoticAnalyticPricer::PriceAnalyticSolution(option, upMarket);
    const double downPrice = ExoticAnalyticPricer::PriceAnalyticSolution(option, downMarket);
    return (upPrice - downPrice) / (upMarket.Spot - downMarket.Spot);
}

double ConvergenceAnalysis::ComputeBenchmarkVega(const ExoticOption& option, const MarketData& marketData) const
{
    const double bump = std::max(1e-6, Settings_.VolatilityBumpAbsolute);
    MarketData upMarket = marketData;
    MarketData downMarket = marketData;
    upMarket.Volatility += bump;
    downMarket.Volatility = std::max(1e-6, downMarket.Volatility - bump);
    const double upPrice = ExoticAnalyticPricer::PriceAnalyticSolution(option, upMarket);
    const double downPrice = ExoticAnalyticPricer::PriceAnalyticSolution(option, downMarket);
    return (upPrice - downPrice) / (upMarket.Volatility - downMarket.Volatility);
}

double ConvergenceAnalysis::ComputeRelativeError(double absoluteError, double benchmark)
{
    if (std::fabs(benchmark) <= 1e-12)
        return absoluteError;
    return absoluteError / std::fabs(benchmark);
}

double ConvergenceAnalysis::ComputeSampleVariance(const std::vector<double>& values, double mean)
{
    // Sample variance across replications captures method stability at a fixed grid point
    if (values.size() < 2)
        return 0.0;
    double accumulator = 0.0;
    for (const double value : values)
    {
        const double diff = value - mean;
        accumulator += diff * diff;
    }
    return accumulator / static_cast<double>(values.size() - 1);
}

double ConvergenceAnalysis::ComputeMean(const std::vector<double>& values)
{
    if (values.empty())
        return 0.0;
    return std::accumulate(values.begin(), values.end(), 0.0) / static_cast<double>(values.size());
}

double ConvergenceAnalysis::ComputeMeanAbsoluteError(const std::vector<double>& values, double benchmark)
{
    if (values.empty())
        return 0.0;
    double accumulator = 0.0;
    for (const double value : values)
        accumulator += std::fabs(value - benchmark);
    return accumulator / static_cast<double>(values.size());
}

double ConvergenceAnalysis::ComputeRMSE(const std::vector<double>& values, double benchmark)
{
    if (values.empty())
        return 0.0;
    double accumulator = 0.0;
    for (const double value : values)
    {
        const double diff = value - benchmark;
        accumulator += diff * diff;
    }
    return std::sqrt(accumulator / static_cast<double>(values.size()));
}

double ConvergenceAnalysis::ComputeSlopeFromLogLogPairs(const std::vector<double>& xValues, const std::vector<double>& yValues)
{
    // OLS slope for log(metric) against log(paths)
    // For plain Monte Carlo, the standard-error slope should be close to -0.5.
    if (xValues.size() < 2 || xValues.size() != yValues.size())
        return kNaN;
    const double meanX = ComputeMean(xValues);
    const double meanY = ComputeMean(yValues);
    double numerator = 0.0;
    double denominator = 0.0;
    for (std::size_t i = 0; i < xValues.size(); ++i)
    {
        numerator += (xValues[i] - meanX) * (yValues[i] - meanY);
        denominator += (xValues[i] - meanX) * (xValues[i] - meanX);
    }
    if (denominator == 0.0)
        return kNaN;
    return numerator / denominator;
}

std::vector<ConvergenceAnalysis::AnalysisRow> ConvergenceAnalysis::SortRows(const std::vector<AnalysisRow>& rows)
{
    std::vector<AnalysisRow> sortedRows = rows;
    std::sort(sortedRows.begin(), sortedRows.end(), [](const AnalysisRow& left, const AnalysisRow& right)
    {
        if (left.ScenarioLabel != right.ScenarioLabel)
            return left.ScenarioLabel < right.ScenarioLabel;
        if (left.OptionLabel != right.OptionLabel)
            return left.OptionLabel < right.OptionLabel;
        if (left.MethodLabel != right.MethodLabel)
            return left.MethodLabel < right.MethodLabel;
        if (left.Dates != right.Dates)
            return left.Dates < right.Dates;
        return left.Paths < right.Paths;
    });
    return sortedRows;
}
