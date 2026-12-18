#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <string>
#include <vector>

#include "../Include/Apps/ExoticMCPricer.hpp"
#include "../Include/Apps/ExoticOption.hpp"
#include "../Include/Stats/ConvergenceAnalysis.hpp"
#include "../Include/Utils/MarketData.hpp"

int main(int argc, char* argv[])
{
    const std::string outputDir = "convergence_outputs/";
    std::filesystem::create_directories(outputDir);
    const bool fullStudy = argc > 1 && std::string(argv[1]) == "--full";

    // from src/main.cpp makes it easier to run the full study
    const MarketData marketData{
        100.0, // Spot
        0.05,  // InterestRate
        0.02,  // DividendYield
        0.20   // Volatility
    };

    ConvergenceAnalysis::AnalysisSettings analysisSettings;
    analysisSettings.Replications = fullStudy ? 3 : 1;
    analysisSettings.ErrorTolerance = 0.01;
    analysisSettings.SignificantFigureTarget = 2.0;
    analysisSettings.StdErrorTarget = 0.01;
    analysisSettings.CIWidthTarget = 0.05;
    analysisSettings.CoverageTarget = 0.95;

    const ConvergenceAnalysis analysis(marketData, analysisSettings);

    // These are the contracts we compare as the number of paths and monitoring
    // dates increase.
    const std::vector<ConvergenceAnalysis::NamedOption> optionCases = fullStudy
        ? std::vector<ConvergenceAnalysis::NamedOption>{
              {"ArithmeticAsian", ExoticOption::CreateArithmeticAsian(110.0, 0.5, 12, true)},
              {"GeometricAsian", ExoticOption::CreateGeometricAsian(110.0, 0.5, 12, true)},
              {"Barrier", ExoticOption::CreateBarrier(110.0, 0.5, 12, true, 95.0, 3.0)},
              {"Lookback", ExoticOption::CreateLookback(110.0, 0.5, 12, true)}}
        : std::vector<ConvergenceAnalysis::NamedOption>{
              {"ArithmeticAsian", ExoticOption::CreateArithmeticAsian(110.0, 0.5, 12, true)},
              {"Barrier", ExoticOption::CreateBarrier(110.0, 0.5, 12, true, 95.0, 3.0)}};

    const std::vector<std::size_t> pathGrid = fullStudy
        ? std::vector<std::size_t>{1000, 5000, 10000, 25000}
        : std::vector<std::size_t>{1000, 5000};
    const std::vector<std::size_t> dateGrid = fullStudy
        ? std::vector<std::size_t>{12, 24, 52}
        : std::vector<std::size_t>{12, 24};

    const std::vector<ExoticMCPricer::RandomGeneratorType> generators = fullStudy
        ? std::vector<ExoticMCPricer::RandomGeneratorType>{
              ExoticMCPricer::RandomGeneratorType::MersenneTwister,
              ExoticMCPricer::RandomGeneratorType::ParkMiller,
              ExoticMCPricer::RandomGeneratorType::HaltonQMC}
        : std::vector<ExoticMCPricer::RandomGeneratorType>{
              ExoticMCPricer::RandomGeneratorType::MersenneTwister};

    const std::vector<ExoticMCPricer::PricingEngineType> engineTypes = fullStudy
        ? std::vector<ExoticMCPricer::PricingEngineType>{
              ExoticMCPricer::PricingEngineType::ExoticBS,
              ExoticMCPricer::PricingEngineType::ControlVariate}
        : std::vector<ExoticMCPricer::PricingEngineType>{
              ExoticMCPricer::PricingEngineType::ExoticBS};

    const std::vector<ExoticMCPricer::VarianceReductionType> varianceReductionTypes = fullStudy
        ? std::vector<ExoticMCPricer::VarianceReductionType>{
              ExoticMCPricer::VarianceReductionType::None,
              ExoticMCPricer::VarianceReductionType::AntiThetic,
              ExoticMCPricer::VarianceReductionType::MomentMatching,
              ExoticMCPricer::VarianceReductionType::Stratified}
        : std::vector<ExoticMCPricer::VarianceReductionType>{
              ExoticMCPricer::VarianceReductionType::None,
              ExoticMCPricer::VarianceReductionType::AntiThetic};

    const std::vector<ConvergenceAnalysis::StressScenario> stressScenarios = fullStudy
        ? std::vector<ConvergenceAnalysis::StressScenario>{
              {"HighVolatility", {"ArithmeticAsian", ExoticOption::CreateArithmeticAsian(110.0, 0.5, 12, true)}, MarketData{100.0, 0.05, 0.02, 0.35}},
              {"LongMaturity", {"ArithmeticAsian", ExoticOption::CreateArithmeticAsian(110.0, 1.5, 12, true)}, MarketData{100.0, 0.05, 0.02, 0.20}},
              {"DeepITM", {"ArithmeticAsian", ExoticOption::CreateArithmeticAsian(80.0, 0.5, 12, true)}, MarketData{100.0, 0.05, 0.02, 0.20}},
              {"DeepOTM", {"ArithmeticAsian", ExoticOption::CreateArithmeticAsian(130.0, 0.5, 12, true)}, MarketData{100.0, 0.05, 0.02, 0.20}}}
        : std::vector<ConvergenceAnalysis::StressScenario>{
              {"HighVolatility", {"ArithmeticAsian", ExoticOption::CreateArithmeticAsian(110.0, 0.5, 12, true)}, MarketData{100.0, 0.05, 0.02, 0.35}}};

    std::cout << "Running convergence analysis in "
              << (fullStudy ? "full" : "quick")
              << " mode..." << std::endl;

    std::vector<ConvergenceAnalysis::AnalysisRow> allAnalysisRows;
    std::vector<ConvergenceAnalysis::SpeedSummary> allSpeedSummaries;

    for (const ExoticMCPricer::RandomGeneratorType generatorType : generators)
    {
        const std::string generatorLabel = ConvergenceAnalysis::ToString(generatorType);

        for (const ExoticMCPricer::PricingEngineType engineType : engineTypes)
        {
            const std::string engineLabel = ConvergenceAnalysis::ToString(engineType);

            // Naive Monte Carlo comparison across option types for one
            // engine/RNG pair.
            const std::vector<ConvergenceAnalysis::AnalysisRow> naiveOptionRows =
                analysis.CompareOptionTypes(
                    optionCases,
                    pathGrid,
                    dateGrid,
                    ExoticMCPricer::VarianceReductionType::None,
                    generatorType,
                    engineType);
            allAnalysisRows.insert(allAnalysisRows.end(), naiveOptionRows.begin(), naiveOptionRows.end());
            ConvergenceAnalysis::SaveRowsToCSV(
                outputDir + "naive_option_comparison_" + generatorLabel + "_" + engineLabel + ".csv",
                naiveOptionRows);

            const std::vector<ConvergenceAnalysis::SpeedSummary> naiveSpeedSummary =
                analysis.SummariseConvergenceSpeed(naiveOptionRows);
            allSpeedSummaries.insert(allSpeedSummaries.end(), naiveSpeedSummary.begin(), naiveSpeedSummary.end());
            ConvergenceAnalysis::SaveSpeedSummaryToCSV(
                outputDir + "naive_option_speed_summary_" + generatorLabel + "_" + engineLabel + ".csv",
                naiveSpeedSummary);

            // Variance-reduction comparisons are run for every option, engine,
            // and RNG combination so the combined raw CSV becomes the master everything dataset.
            for (const ConvergenceAnalysis::NamedOption& optionCase : optionCases)
            {
                const std::vector<ConvergenceAnalysis::AnalysisRow> varianceReductionRows =
                    analysis.CompareVarianceReductionsPerOption(
                        optionCase,
                        pathGrid,
                        dateGrid,
                        varianceReductionTypes,
                        generatorType,
                        engineType);
                allAnalysisRows.insert(allAnalysisRows.end(), varianceReductionRows.begin(), varianceReductionRows.end());
                ConvergenceAnalysis::SaveRowsToCSV(
                    outputDir + "variance_reduction_comparison_" + optionCase.Label + "_" + generatorLabel + "_" + engineLabel + ".csv",
                    varianceReductionRows);

                const std::vector<ConvergenceAnalysis::SpeedSummary> speedSummary =
                    analysis.SummariseConvergenceSpeed(varianceReductionRows);
                allSpeedSummaries.insert(allSpeedSummaries.end(), speedSummary.begin(), speedSummary.end());
                ConvergenceAnalysis::SaveSpeedSummaryToCSV(
                    outputDir + "variance_reduction_speed_summary_" + optionCase.Label + "_" + generatorLabel + "_" + engineLabel + ".csv",
                    speedSummary);
            }

            // Engine comparison stays as a dedicated report because it holds the
            // variance-reduction choice fixed and isolates the engine effect.
            for (const ConvergenceAnalysis::NamedOption& optionCase : optionCases)
            {
                const std::vector<ConvergenceAnalysis::AnalysisRow> engineRows =
                    analysis.CompareEnginesPerOption(
                        optionCase,
                        pathGrid,
                        dateGrid,
                        engineTypes,
                        ExoticMCPricer::VarianceReductionType::None,
                        generatorType);
                allAnalysisRows.insert(allAnalysisRows.end(), engineRows.begin(), engineRows.end());
                ConvergenceAnalysis::SaveRowsToCSV(
                    outputDir + "engine_comparison_" + optionCase.Label + "_" + generatorLabel + ".csv",
                    engineRows);

                const std::vector<ConvergenceAnalysis::SpeedSummary> engineSpeedSummary =
                    analysis.SummariseConvergenceSpeed(engineRows);
                allSpeedSummaries.insert(allSpeedSummaries.end(), engineSpeedSummary.begin(), engineSpeedSummary.end());
                ConvergenceAnalysis::SaveSpeedSummaryToCSV(
                    outputDir + "engine_speed_summary_" + optionCase.Label + "_" + generatorLabel + ".csv",
                    engineSpeedSummary);
            }

            const std::vector<ConvergenceAnalysis::AnalysisRow> stressRows =
                analysis.CompareStressScenarios(
                    stressScenarios,
                    pathGrid,
                    dateGrid,
                    ExoticMCPricer::VarianceReductionType::None,
                    generatorType,
                    engineType);
            allAnalysisRows.insert(allAnalysisRows.end(), stressRows.begin(), stressRows.end());
            ConvergenceAnalysis::SaveRowsToCSV(
                outputDir + "stress_test_comparison_" + generatorLabel + "_" + engineLabel + ".csv",
                stressRows);

            const std::vector<ConvergenceAnalysis::SpeedSummary> stressSpeedSummary =
                analysis.SummariseConvergenceSpeed(stressRows);
            allSpeedSummaries.insert(allSpeedSummaries.end(), stressSpeedSummary.begin(), stressSpeedSummary.end());
            ConvergenceAnalysis::SaveSpeedSummaryToCSV(
                outputDir + "stress_test_speed_summary_" + generatorLabel + "_" + engineLabel + ".csv",
                stressSpeedSummary);
        }
    }

    ConvergenceAnalysis::SaveRowsToCSV(outputDir + "combined_analysis_raw.csv", allAnalysisRows);
    ConvergenceAnalysis::SaveSpeedSummaryToCSV(outputDir + "combined_speed_summary.csv", allSpeedSummaries);

    {
        std::ofstream summaryFile(outputDir + "summary_results.csv");
        summaryFile << "ScenarioLabel,OptionLabel,MethodLabel,GeneratorType,EngineType,BestRMSE,BestCoverageRate,BestEfficiencyVarianceTime,BestEfficiencySE2Time,ErrorConvergenceSlope,StdErrorConvergenceSlope,FirstPathsAtErrorTolerance,FirstDatesAtErrorTolerance,FirstPathsAtSignificantFigures,FirstDatesAtSignificantFigures,FirstPathsAtStdErrorTarget,FirstDatesAtStdErrorTarget,FirstPathsAtCIWidthTarget,FirstDatesAtCIWidthTarget,FirstPathsAtCoverageTarget,FirstDatesAtCoverageTarget,FinalMeanEstimate,FinalBenchmark\n";

        for (const ConvergenceAnalysis::SpeedSummary& summary : allSpeedSummaries)
        {
            const auto matchingRow = std::find_if(
                allAnalysisRows.begin(),
                allAnalysisRows.end(),
                [&summary](const ConvergenceAnalysis::AnalysisRow& row)
                {
                    return row.ScenarioLabel == summary.ScenarioLabel &&
                           row.OptionLabel == summary.OptionLabel &&
                           row.MethodLabel == summary.MethodLabel;
                });

            if (matchingRow == allAnalysisRows.end())
            {
                continue;
            }

            summaryFile << summary.ScenarioLabel << ","
                        << summary.OptionLabel << ","
                        << summary.MethodLabel << ","
                        << ConvergenceAnalysis::ToString(matchingRow->GeneratorType) << ","
                        << ConvergenceAnalysis::ToString(matchingRow->EngineType) << ","
                        << summary.BestRMSE << ","
                        << summary.BestCoverageRate << ","
                        << summary.BestEfficiencyVarianceTime << ","
                        << summary.BestEfficiencySE2Time << ","
                        << summary.ErrorConvergenceSlope << ","
                        << summary.StdErrorConvergenceSlope << ","
                        << summary.FirstPathsAtErrorTolerance << ","
                        << summary.FirstDatesAtErrorTolerance << ","
                        << summary.FirstPathsAtSignificantFigures << ","
                        << summary.FirstDatesAtSignificantFigures << ","
                        << summary.FirstPathsAtStdErrorTarget << ","
                        << summary.FirstDatesAtStdErrorTarget << ","
                        << summary.FirstPathsAtCIWidthTarget << ","
                        << summary.FirstDatesAtCIWidthTarget << ","
                        << summary.FirstPathsAtCoverageTarget << ","
                        << summary.FirstDatesAtCoverageTarget << ","
                        << summary.FinalMeanEstimate << ","
                        << summary.FinalBenchmark << "\n";
        }
    }

    {
        std::ofstream reportFile(outputDir + "report_tables.csv");
        reportFile << "TableName,Key,Winner,Metric,Value\n";

        const auto writeBestByOption = [&](const std::string& tableName,
                                           auto predicate,
                                           auto betterMetric)
        {
            for (const ConvergenceAnalysis::NamedOption& optionCase : optionCases)
            {
                bool found = false;
                ConvergenceAnalysis::AnalysisRow bestRow{};

                for (const ConvergenceAnalysis::AnalysisRow& row : allAnalysisRows)
                {
                    if (row.ScenarioLabel != "BaseCase" || row.OptionLabel != optionCase.Label)
                    {
                        continue;
                    }

                    if (!predicate(row))
                    {
                        continue;
                    }

                    if (!found || betterMetric(row, bestRow))
                    {
                        bestRow = row;
                        found = true;
                    }
                }

                if (found)
                {
                    reportFile << tableName << ","
                               << optionCase.Label << ","
                               << bestRow.MethodLabel << ","
                               << "RMSE" << ","
                               << bestRow.RMSE << "\n";
                }
            }
        };

        writeBestByOption(
            "BestVarianceReductionPerOption",
            [](const ConvergenceAnalysis::AnalysisRow& row)
            {
                return row.MethodLabel.find("NaiveMonteCarlo") == std::string::npos &&
                       row.MethodLabel.find("ControlVariate") == std::string::npos &&
                       row.MethodLabel.find("ExoticBS") == std::string::npos;
            },
            [](const ConvergenceAnalysis::AnalysisRow& left, const ConvergenceAnalysis::AnalysisRow& right)
            {
                return left.RMSE < right.RMSE;
            });

        for (const ConvergenceAnalysis::NamedOption& optionCase : optionCases)
        {
            bool found = false;
            ConvergenceAnalysis::AnalysisRow bestRow{};

            for (const ConvergenceAnalysis::AnalysisRow& row : allAnalysisRows)
            {
                if (row.ScenarioLabel != "BaseCase" ||
                    row.OptionLabel != optionCase.Label ||
                    row.MethodLabel.find("NaiveMonteCarlo") == std::string::npos)
                {
                    continue;
                }

                if (!found || row.RMSE < bestRow.RMSE)
                {
                    bestRow = row;
                    found = true;
                }
            }

            if (found)
            {
                reportFile << "BestRNGPerOption,"
                           << optionCase.Label << ","
                           << ConvergenceAnalysis::ToString(bestRow.GeneratorType) << ","
                           << "RMSE,"
                           << bestRow.RMSE << "\n";
            }
        }

        writeBestByOption(
            "BestEnginePerOption",
            [](const ConvergenceAnalysis::AnalysisRow& row)
            {
                return row.MethodLabel == "ExoticBS" || row.MethodLabel == "ControlVariate";
            },
            [](const ConvergenceAnalysis::AnalysisRow& left, const ConvergenceAnalysis::AnalysisRow& right)
            {
                return left.RMSE < right.RMSE;
            });

        {
            std::map<std::string, double> bestNaiveRMSEByOption;
            for (const ConvergenceAnalysis::AnalysisRow& row : allAnalysisRows)
            {
                if (row.ScenarioLabel != "BaseCase" || row.MethodLabel.find("NaiveMonteCarlo") == std::string::npos)
                {
                    continue;
                }

                if (!bestNaiveRMSEByOption.count(row.OptionLabel) || row.RMSE < bestNaiveRMSEByOption[row.OptionLabel])
                {
                    bestNaiveRMSEByOption[row.OptionLabel] = row.RMSE;
                }
            }

            std::string hardestOption;
            double hardestValue = -1.0;
            for (const auto& entry : bestNaiveRMSEByOption)
            {
                if (entry.second > hardestValue)
                {
                    hardestOption = entry.first;
                    hardestValue = entry.second;
                }
            }

            reportFile << "HardestOptionToPrice,Overall," << hardestOption << ",BestNaiveRMSE," << hardestValue << "\n";
        }

        {
            bool found = false;
            ConvergenceAnalysis::SpeedSummary bestSummary{};

            for (const ConvergenceAnalysis::SpeedSummary& summary : allSpeedSummaries)
            {
                if (!summary.ReachedSignificantFigures)
                {
                    continue;
                }

                if (!found ||
                    summary.FirstPathsAtSignificantFigures < bestSummary.FirstPathsAtSignificantFigures ||
                    (summary.FirstPathsAtSignificantFigures == bestSummary.FirstPathsAtSignificantFigures &&
                     summary.FirstDatesAtSignificantFigures < bestSummary.FirstDatesAtSignificantFigures))
                {
                    bestSummary = summary;
                    found = true;
                }
            }

            if (found)
            {
                reportFile << "FastestMethodTo2SignificantFigures,Overall,"
                           << bestSummary.OptionLabel + ":" + bestSummary.MethodLabel << ","
                           << "PathsDates,"
                           << bestSummary.FirstPathsAtSignificantFigures << "@"
                           << bestSummary.FirstDatesAtSignificantFigures << "\n";
            }
        }
    }

    std::cout << "Convergence analysis complete." << std::endl;
    std::cout << "Created combined_analysis_raw.csv" << std::endl;
    std::cout << "Created combined_speed_summary.csv" << std::endl;
    std::cout << "Created summary_results.csv" << std::endl;
    std::cout << "Created report_tables.csv" << std::endl;
    std::cout << "Created detailed per-combination CSV files for naive, variance-reduction, engine, and stress-test analysis." << std::endl;

    return 0;
}
