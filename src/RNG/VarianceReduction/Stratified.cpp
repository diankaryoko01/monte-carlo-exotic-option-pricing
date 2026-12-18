#include "../../../Include/RNG/VarianceReduction/Stratified.hpp"

#include <algorithm>
#include <limits>
#include <numeric>
#include <stdexcept>

// Constructor: Sets up a stratified generator with:
// - given dimensionality
// - given number of strata per batch
// - internal RNG seed

// Small note: 
// - In practice, NumberOfStrata is often chosen to match the batch size, and may or may not equal the total number of simulation paths.
// - This implementation stratifies each dimension separately. It does not attempt to fully stratify the whole multi-dimensional path space.

StratifiedSampling::StratifiedSampling(unsigned long Dimensionality,
                                       unsigned long NumberOfStrata,
                                       unsigned long Seed)
    : RandomBase(Dimensionality),
      NumberOfStrata_(NumberOfStrata),
      CurrentPathInBatch_(0UL),
      InitialSeed_(Seed),
      Generator_(static_cast<std::mt19937::result_type>(Seed)),
      Distribution_(0.0, 1.0),
      Permutations_(Dimensionality, std::vector<unsigned long>(NumberOfStrata))
{
    if (NumberOfStrata_ == 0UL)
        throw std::invalid_argument("StratifiedSampling: NumberOfStrata must be positive");

    // Build the first batch of shuffled strata
    StartNewBatch();
}

// Required for copying through Wrapper<RandomBase>
RandomBase* StratifiedSampling::clone() const
{
    return new StratifiedSampling(*this);
}

// Prepare a new batch: For each dimension, create the list 0, 1, 2, ..., NumberOfStrata-1 and shuffle it.
// This means each dimension uses every stratum once in the current batch, but in random order.
void StratifiedSampling::StartNewBatch()
{
    for (unsigned long i = 0; i < Dimensionality_; ++i)
    {
        std::iota(Permutations_[i].begin(), Permutations_[i].end(), 0UL);
        std::shuffle(Permutations_[i].begin(), Permutations_[i].end(), Generator_);
    }

    CurrentPathInBatch_ = 0UL;
}

// Generate one vector of uniforms: For the current path in the batch, each dimension picks the stratum assigned to it, then draws uniformly inside that stratum.
// Example: if NumberOfStrata = 10 and stratum = 3, then we sample uniformly inside [0.3, 0.4).
void StratifiedSampling::GetUniforms(std::vector<double>& Variates)
{
    if (Variates.size() != Dimensionality_)
        Variates.resize(Dimensionality_);

    // If we have used all strata in the current batch,
    // start a fresh batch with new shuffled orders
    if (CurrentPathInBatch_ == NumberOfStrata_)
        StartNewBatch();

    const double eps = std::numeric_limits<double>::epsilon();
    const double invStrata = 1.0 / static_cast<double>(NumberOfStrata_);

    for (unsigned long i = 0; i < Dimensionality_; ++i)
    {
        // Stratum assigned to this dimension for this path
        const unsigned long stratum = Permutations_[i][CurrentPathInBatch_];

        // Draw uniformly inside that stratum
        double u = (static_cast<double>(stratum) + Distribution_(Generator_)) * invStrata;

        // Keep values strictly inside (0,1) to avoid issues later
        // when uniforms are transformed into Gaussians
        if (u <= 0.0)
            u = eps;
        else if (u >= 1.0)
            u = 1.0 - eps;

        Variates[i] = u;
    }

    ++CurrentPathInBatch_;
}

// Skip ahead by generating and discarding paths
void StratifiedSampling::Skip(unsigned long numberOfPaths)
{
    std::vector<double> tmp(Dimensionality_);
    for (unsigned long j = 0; j < numberOfPaths; ++j)
        GetUniforms(tmp);
}

// Reset to the original seed and rebuild the current batch
void StratifiedSampling::Reset()
{
    Generator_.seed(static_cast<std::mt19937::result_type>(InitialSeed_));
    StartNewBatch();
}

// Change dimensionality and rebuild permutation storage
void StratifiedSampling::ResetDimensionality(unsigned long NewDimensionality)
{
    RandomBase::ResetDimensionality(NewDimensionality);
    Permutations_.assign(NewDimensionality, std::vector<unsigned long>(NumberOfStrata_));
    Reset();
}

// Update seed and restart generator state
void StratifiedSampling::SetSeed(unsigned long Seed)
{
    InitialSeed_ = Seed;
    Reset();
}

// Return the number of strata used in each batch
unsigned long StratifiedSampling::GetNumberOfStrata() const
{
    return NumberOfStrata_;
}

// Update the batch size for stratified sampling and rebuild internal storage
void StratifiedSampling::SetNumberOfStrata(unsigned long NewNumberOfStrata)
{
    if (NewNumberOfStrata == 0UL)
        throw std::invalid_argument("StratifiedSampling: NumberOfStrata must be positive");

    NumberOfStrata_ = NewNumberOfStrata;
    Permutations_.assign(Dimensionality_, std::vector<unsigned long>(NumberOfStrata_));
    Reset();
}
