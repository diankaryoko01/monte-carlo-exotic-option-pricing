#pragma once

#include "../RandomBase.hpp"
#include "../../Utils/Wrapper.hpp"
#include <vector>

// MomentMatching
//
// Idea:
// - ask an inner generator for one full vector of Gaussian shocks
// - shift the vector so its sample mean is 0
// - rescale the vector so its sample variance is 1
//
// This keeps each simulated path closer to the target N(0,1) moments in finite samples.
//
// Reference:
// Glasserman, Monte Carlo Methods in Financial Engineering,
// Chapter 4 (Variance Reduction Techniques), moment matching through path adjustments.
#pragma once

#include "../RandomBase.hpp"
#include "../../Utils/Wrapper.hpp"
#include <vector>

// MomentMatching
//
// Variance-reduction wrapper for Gaussian draws.
//
// Instead of matching moments within one path across time steps,
// this class matches moments across a batch of paths, dimension by dimension.
//
// For each batch:
// - generate BatchSize Gaussian vectors from the inner generator
// - for each dimension, force sample mean = 0 and sample variance = 1
// - return the adjusted vectors one by one
//
// Reference idea:
// Glasserman, Monte Carlo Methods in Financial Engineering,
// Chapter 4 (variance reduction / moment matching ideas).

class MomentMatching : public RandomBase
{
public:
    MomentMatching(const Wrapper<RandomBase> &TheInnerGenerator,
                   unsigned long BatchSize);

    virtual RandomBase *clone() const override;

    // Uniforms are passed through unchanged
    virtual void GetUniforms(std::vector<double> &Variates) override;

    // Return one adjusted Gaussian vector from the current batch
    virtual void GetGaussians(std::vector<double> &Variates) override;

    virtual void Skip(unsigned long numberOfPaths) override;
    virtual void Reset() override;
    virtual void ResetDimensionality(unsigned long NewDimensionality) override;

    unsigned long GetBatchSize() const;

private:
    // Generate a fresh batch and apply moment matching column-by-column
    void FillBatch();

    Wrapper<RandomBase> InnerGenerator;
    unsigned long BatchSize_;
    unsigned long CurrentPathInBatch_;

    // Buffer_[path][dimension]
    std::vector<std::vector<double>> Buffer_;
};