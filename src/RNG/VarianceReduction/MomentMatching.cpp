#include "../../../Include/RNG/VarianceReduction/MomentMatching.hpp"

#include <cmath>
#include <numeric>
#include <stdexcept>

MomentMatching::MomentMatching(const Wrapper<RandomBase> &TheInnerGenerator,
                               unsigned long BatchSize)
    : RandomBase(TheInnerGenerator->GetDimensionality()),
      InnerGenerator(TheInnerGenerator),
      BatchSize_(BatchSize),
      CurrentPathInBatch_(0UL),
      Buffer_(BatchSize, std::vector<double>(Dimensionality_))
{
    if (BatchSize_ == 0UL)
        throw std::invalid_argument("MomentMatching: BatchSize must be positive");

    FillBatch();
}

RandomBase *MomentMatching::clone() const
{
    return new MomentMatching(*this);
}

// Moment matching is applied to Gaussian draws, not uniforms.
// So uniforms are passed through unchanged.
void MomentMatching::GetUniforms(std::vector<double> &Variates)
{
    InnerGenerator->GetUniforms(Variates);
}

// Build one batch of Gaussian vectors and normalize each dimension
// across paths so that:
// - sample mean = 0
// - sample variance = 1
void MomentMatching::FillBatch()
{
    // Step 1: get raw Gaussian draws
    for (unsigned long p = 0; p < BatchSize_; ++p)
        InnerGenerator->GetGaussians(Buffer_[p]);

    // Step 2: for each dimension, normalize across paths
    for (unsigned long j = 0; j < Dimensionality_; ++j)
    {
        double Mean = 0.0;
        for (unsigned long p = 0; p < BatchSize_; ++p)
            Mean += Buffer_[p][j];
        Mean /= static_cast<double>(BatchSize_);

        double Variance = 0.0;
        for (unsigned long p = 0; p < BatchSize_; ++p)
        {
            const double Diff = Buffer_[p][j] - Mean;
            Variance += Diff * Diff;
        }
        Variance /= static_cast<double>(BatchSize_);

        if (Variance <= 1e-16)
            throw std::runtime_error("MomentMatching: variance too small to rescale.");

        const double StdDev = std::sqrt(Variance);

        for (unsigned long p = 0; p < BatchSize_; ++p)
            Buffer_[p][j] = (Buffer_[p][j] - Mean) / StdDev;
    }

    CurrentPathInBatch_ = 0UL;
}

// Return one adjusted Gaussian vector from the buffered batch
void MomentMatching::GetGaussians(std::vector<double> &Variates)
{
    if (Variates.size() != Dimensionality_)
        Variates.resize(Dimensionality_);

    if (CurrentPathInBatch_ == BatchSize_)
        FillBatch();

    Variates = Buffer_[CurrentPathInBatch_];
    ++CurrentPathInBatch_;
}

void MomentMatching::Skip(unsigned long numberOfPaths)
{
    std::vector<double> Tmp(Dimensionality_);
    for (unsigned long i = 0; i < numberOfPaths; ++i)
        GetGaussians(Tmp);
}

void MomentMatching::Reset()
{
    InnerGenerator->Reset();
    FillBatch();
}

void MomentMatching::ResetDimensionality(unsigned long NewDimensionality)
{
    RandomBase::ResetDimensionality(NewDimensionality);
    InnerGenerator->ResetDimensionality(NewDimensionality);
    Buffer_.assign(BatchSize_, std::vector<double>(NewDimensionality));
    Reset();
}

unsigned long MomentMatching::GetBatchSize() const
{
    return BatchSize_;
}