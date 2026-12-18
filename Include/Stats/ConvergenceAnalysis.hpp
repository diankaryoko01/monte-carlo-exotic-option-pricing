#pragma once

#include "../Apps/ExoticAnalyticPricer.hpp"
#include "../Apps/ExoticMCPricer.hpp"
#include "../Apps/ExoticOption.hpp"
#include "../Utils/MarketData.hpp"

#include <cstddef>
#include <string>
#include <vector>

class ConvergenceAnalysis
{
public:
    // Control how many repeated runs we do and what good enough means
    // when we later summarise convergence speed
    struct AnalysisSettings
    {
        std::size_t Replications = 5;
        double ErrorTolerance = 0.01;
        double SignificantFigureTarget = 2.0;
        double StdErrorTarget = 0.01;
        double CIWidthTarget = 0.05;
        double CoverageTarget = 0.95;
        double SpotBumpRelative = 0.01;
        double VolatilityBumpAbsolute = 0.01;
    };

    // Small wrapper that lets us attach a readable label to an option scenario
    struct NamedOption
    {
        std::string Label;
        ExoticOption Option;
    };

    // Stability / stress-testing case that allows both the option and the market inputs to vary
    struct StressScenario
    {
        std::string ScenarioLabel;
        NamedOption OptionCase;
        MarketData MarketDataOverride;
    };

    // One aggregated row of analysis output for a single option, method, (paths, dates) point
    // Each row is built from several replications rather than one Monte Carlo run, so it can
    // store more robust statistics such as RMSE, empirical coverage, and runtime efficiency
    struct AnalysisRow
    {
        std::string ScenarioLabel;
        std::string OptionLabel;
        std::string MethodLabel;
        ExoticMCPricer::VarianceReductionType VarianceReduction;
        ExoticMCPricer::PricingEngineType EngineType;
        ExoticMCPricer::RandomGeneratorType GeneratorType;
        std::size_t Paths;
        std::size_t Dates;
        std::size_t Replications;

        // Price accuracy metrics relative to the analytic benchmark
        double BenchmarkPrice;
        double MeanEstimate;
        double MeanAbsoluteError;
        double RelativeError;
        double Bias;
        double BiasSquared;
        double RMSE;
        double EstimateVariance;
        double EstimateStdDev;

        // Confidence interval diagnostics built from repeated MC runs
        double MeanStandardError;
        double MeanCIWidth;
        double CICoverageRate;

        // Runtime-aware efficiency metrics
        double MeanRuntimeSeconds;
        double EfficiencyVarianceTime;
        double EfficiencySE2Time;
        double MeanSignificantFigures;

        // Finite-difference Greeks compared with benchmark Greeks
        double BenchmarkDelta;
        double MeanDeltaEstimate;
        double DeltaAbsoluteError;
        double BenchmarkVega;
        double MeanVegaEstimate;
        double VegaAbsoluteError;

        // Convenience flags used by the speed-summary stage
        bool MeetsErrorTolerance;
        bool MeetsSignificantFigureTarget;
        bool MeetsStdErrorTarget;
        bool MeetsCIWidthTarget;
        bool MeetsCoverageTarget;
    };

    // Summary metrics used to compare how quickly each method reaches target accuracy
    // how many paths needed before method was good enough
    struct SpeedSummary
    {
        std::string ScenarioLabel;
        std::string OptionLabel;
        std::string MethodLabel;
        double ErrorTolerance;
        double SignificantFigureTarget;
        double StdErrorTarget;
        double CIWidthTarget;
        double CoverageTarget;

        bool ReachedErrorTolerance;
        bool ReachedSignificantFigures;
        bool ReachedStdErrorTarget;
        bool ReachedCIWidthTarget;
        bool ReachedCoverageTarget;

        std::size_t FirstPathsAtErrorTolerance;
        std::size_t FirstDatesAtErrorTolerance;
        std::size_t FirstPathsAtSignificantFigures;
        std::size_t FirstDatesAtSignificantFigures;
        std::size_t FirstPathsAtStdErrorTarget;
        std::size_t FirstDatesAtStdErrorTarget;
        std::size_t FirstPathsAtCIWidthTarget;
        std::size_t FirstDatesAtCIWidthTarget;
        std::size_t FirstPathsAtCoverageTarget;
        std::size_t FirstDatesAtCoverageTarget;

        double BestRMSE;
        double BestMeanAbsoluteError;
        double BestCoverageRate;
        double BestEfficiencyVarianceTime;
        double BestEfficiencySE2Time;
        double FinalMeanEstimate;
        double FinalBenchmark;
        double ErrorConvergenceSlope;
        double StdErrorConvergenceSlope;
    };

    explicit ConvergenceAnalysis(const MarketData& marketData);
    explicit ConvergenceAnalysis(const MarketData& marketData,
                                 AnalysisSettings settings);

    std::vector<AnalysisRow> CompareVarianceReductionsPerOption(
        const NamedOption& optionCase,
        const std::vector<std::size_t>& pathGrid,
        const std::vector<std::size_t>& dateGrid,
        const std::vector<ExoticMCPricer::VarianceReductionType>& varianceReductions,
        ExoticMCPricer::RandomGeneratorType generatorType = ExoticMCPricer::RandomGeneratorType::MersenneTwister,
        ExoticMCPricer::PricingEngineType engineType = ExoticMCPricer::PricingEngineType::ExoticBS) const;

    std::vector<AnalysisRow> CompareOptionTypes(
        const std::vector<NamedOption>& optionCases,
        const std::vector<std::size_t>& pathGrid,
        const std::vector<std::size_t>& dateGrid,
        ExoticMCPricer::VarianceReductionType varianceReduction,
        ExoticMCPricer::RandomGeneratorType generatorType = ExoticMCPricer::RandomGeneratorType::MersenneTwister,
        ExoticMCPricer::PricingEngineType engineType = ExoticMCPricer::PricingEngineType::ExoticBS) const;

    std::vector<AnalysisRow> CompareOptionTypesUnderNaiveMonteCarlo(
        const std::vector<NamedOption>& optionCases,
        const std::vector<std::size_t>& pathGrid,
        const std::vector<std::size_t>& dateGrid,
        ExoticMCPricer::RandomGeneratorType generatorType = ExoticMCPricer::RandomGeneratorType::MersenneTwister,
        ExoticMCPricer::PricingEngineType engineType = ExoticMCPricer::PricingEngineType::ExoticBS) const;

    std::vector<AnalysisRow> CompareEnginesPerOption(
        const NamedOption& optionCase,
        const std::vector<std::size_t>& pathGrid,
        const std::vector<std::size_t>& dateGrid,
        const std::vector<ExoticMCPricer::PricingEngineType>& engineTypes,
        ExoticMCPricer::VarianceReductionType varianceReduction = ExoticMCPricer::VarianceReductionType::None,
        ExoticMCPricer::RandomGeneratorType generatorType = ExoticMCPricer::RandomGeneratorType::MersenneTwister) const;

    std::vector<AnalysisRow> CompareStressScenarios(
        const std::vector<StressScenario>& scenarios,
        const std::vector<std::size_t>& pathGrid,
        const std::vector<std::size_t>& dateGrid,
        ExoticMCPricer::VarianceReductionType varianceReduction,
        ExoticMCPricer::RandomGeneratorType generatorType = ExoticMCPricer::RandomGeneratorType::MersenneTwister,
        ExoticMCPricer::PricingEngineType engineType = ExoticMCPricer::PricingEngineType::ExoticBS) const;

    std::vector<SpeedSummary> SummariseConvergenceSpeed(
        const std::vector<AnalysisRow>& analysisRows) const;

    static void SaveRowsToCSV(const std::string& filename,
                              const std::vector<AnalysisRow>& rows);

    static void SaveSpeedSummaryToCSV(const std::string& filename,
                                      const std::vector<SpeedSummary>& summaries);

    static double ComputeSignificantFigures(double estimate, double benchmark);
    static std::string ToString(ExoticOption::ProductType productType);
    static std::string ToString(ExoticMCPricer::VarianceReductionType varianceReduction);
    static std::string ToString(ExoticMCPricer::PricingEngineType engineType);
    static std::string ToString(ExoticMCPricer::RandomGeneratorType generatorType);

private:
    // Raw results from one Monte Carlo replication at a fixed grid point
    struct ReplicationStats
    {
        double Estimate;
        double StandardError;
        double CILower;
        double CIUpper;
        double RuntimeSeconds;
        double DeltaEstimate;
        double VegaEstimate;
    };

    // Core worker that loops over the paths x dates grid for one scenario and method choice
    std::vector<AnalysisRow> RunScenarioGrid(
        const NamedOption& optionCase,
        const MarketData& marketData,
        const std::string& scenarioLabel,
        const std::vector<std::size_t>& pathGrid,
        const std::vector<std::size_t>& dateGrid,
        ExoticMCPricer::VarianceReductionType varianceReduction,
        ExoticMCPricer::RandomGeneratorType generatorType,
        ExoticMCPricer::PricingEngineType engineType) const;

    // Rebuild the option with a new monitoring grid so we can study time-discretisation effects
    ExoticOption RebuildOptionForDates(const ExoticOption& option,
                                       std::size_t dates) const;

    // Execute one replicated Monte Carlo pricing experiment and also estimate delta/vega
    // using central finite differences
    ReplicationStats RunReplication(
        const ExoticOption& option,
        const MarketData& marketData,
        std::size_t paths,
        std::size_t dates,
        std::size_t replicationIndex,
        ExoticMCPricer::VarianceReductionType varianceReduction,
        ExoticMCPricer::RandomGeneratorType generatorType,
        ExoticMCPricer::PricingEngineType engineType) const;

    // Benchmark Greeks are approximated from the analytic pricer using finite differences
    double ComputeBenchmarkDelta(const ExoticOption& option,
                                 const MarketData& marketData) const;

    double ComputeBenchmarkVega(const ExoticOption& option,
                                const MarketData& marketData) const;

    static double ComputeRelativeError(double absoluteError, double benchmark);
    static double ComputeSampleVariance(const std::vector<double>& values, double mean);
    static double ComputeMean(const std::vector<double>& values);
    static double ComputeMeanAbsoluteError(const std::vector<double>& values, double benchmark);
    static double ComputeRMSE(const std::vector<double>& values, double benchmark);
    static double ComputeSlopeFromLogLogPairs(const std::vector<double>& xValues,
                                              const std::vector<double>& yValues);
    static std::vector<AnalysisRow> SortRows(const std::vector<AnalysisRow>& rows);

    MarketData MarketData_;
    AnalysisSettings Settings_;
};
