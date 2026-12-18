#pragma once

#include "../RandomBase.hpp"
#include <random>
#include <vector>

// StratifiedSampling
//
// This class generates random uniforms using a stratified scheme.
// Instead of drawing every number completely at random from (0,1), we split (0,1) into NumberOfStrata equal intervals ("strata").
//
// For each batch of paths:
// - each dimension uses every stratum exactly once
// - the order of strata is shuffled independently for each dimension
//
// This is similar to a Latin-hypercube-style approach.
// The goal is to spread samples more evenly than plain Monte Carlo.

class StratifiedSampling : public RandomBase
{
public:
    // Dimensionality = number of random values needed per path
    // NumberOfStrata = number of paths in one stratified batch
    // Seed = seed for the internal RNG used for jittering and shuffling
    StratifiedSampling(unsigned long Dimensionality,
                       unsigned long NumberOfStrata,
                       unsigned long Seed = 1UL);

    virtual RandomBase* clone() const override;

    // Fill Variates with one vector of uniforms in (0,1)
    virtual void GetUniforms(std::vector<double>& Variates) override;

    // Skip forward by generating and discarding paths
    virtual void Skip(unsigned long numberOfPaths) override;

    // Reset generator state back to the initial seed
    virtual void Reset() override;

    // Change dimensionality and rebuild internal storage
    virtual void ResetDimensionality(unsigned long NewDimensionality) override;

    void SetSeed(unsigned long Seed);
    void SetNumberOfStrata(unsigned long NewNumberOfStrata);
    unsigned long GetNumberOfStrata() const;

private:
    // Start a new stratified batch by rebuilding permutations
    void StartNewBatch();

    unsigned long NumberOfStrata_;
    unsigned long CurrentPathInBatch_;
    unsigned long InitialSeed_;

    // Internal RNG used for shuffling and drawing within each stratum
    std::mt19937 Generator_;
    std::uniform_real_distribution<double> Distribution_;

    // Permutations_[i] stores the shuffled order of strata for dimension i in the current batch
    std::vector<std::vector<unsigned long>> Permutations_;
};