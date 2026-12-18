#define CATCH_CONFIG_MAIN
#include "../extern/catch2/catch.hpp"

#include "RNG/RandomBase.hpp"
#include "RNG/RandomParkMiller.hpp"
#include "RNG/RandomMersenneTwister.hpp"
#include "RNG/VarianceReduction/AntiThetic.hpp"
#include "RNG/VarianceReduction/Stratified.hpp"
#include "RNG/VarianceReduction/MomentMatching.hpp"
#include "Utils/Wrapper.hpp"

#include <cmath>
#include <numeric>
#include <vector>

// error tolerance for floating point comparisons
#define EPSILON 1e-12



// HELPER FUNCTIONS

// Compute sample mean of v.
double sample_mean(const std::vector<double>& v)
{
    return std::accumulate(v.begin(), v.end(), 0.0) / v.size();
}

// Compute sample variance of v.
double sample_variance(const std::vector<double>& v)
{
    double m = sample_mean(v);
    double acc = 0.0;
    for (double x : v) acc += (x - m) * (x - m);
    return acc / v.size();
}

// Return true if all elements of v are in [0,1].
bool all_in_unit_interval(const std::vector<double>& v)
{
    for (double x : v)
        if (x < 0.0 || x > 1.0) return false;
    return true;
}

// Collect PATHS scalar Gaussian draws from a dim-1 generator.
std::vector<double> collect_gaussians(RandomBase& rng, unsigned long paths)
{
    std::vector<double> out;
    out.reserve(paths);
    std::vector<double> v(1);
    for (unsigned long p = 0; p < paths; ++p) {
        rng.GetGaussians(v);
        out.push_back(v[0]);
    }
    return out;
}

// Helper function for stratified tests: verify that in one batch, each dimension visits every stratum exactly once.
void stratified_uses_each_stratum_once_per_dimension(unsigned long dim,
                                                     unsigned long strata,
                                                     unsigned long seed)
{
    StratifiedSampling rng(dim, strata, seed);

    std::vector<std::vector<bool>> seen(dim, std::vector<bool>(strata, false));
    std::vector<double> v(dim);

    for (unsigned long p = 0; p < strata; ++p)
    {
        rng.GetUniforms(v);

        for (unsigned long i = 0; i < dim; ++i)
        {
            unsigned long bucket = static_cast<unsigned long>(std::floor(v[i] * strata));

            // Guard against any rare floating-point edge case
            if (bucket >= strata)
                bucket = strata - 1;

            REQUIRE(seen[i][bucket] == false);
            seen[i][bucket] = true;
        }
    }

    for (unsigned long i = 0; i < dim; ++i)
        for (unsigned long s = 0; s < strata; ++s)
            REQUIRE(seen[i][s] == true);
}


//DIMENSIONALITY TESTS

void dimensionality_construction(unsigned long dim)
{
    RandomParkMiller rng(dim);
    REQUIRE(rng.GetDimensionality() == dim);
}

void dimensionality_reset(unsigned long initial_dim, unsigned long new_dim)
{
    RandomParkMiller rng(initial_dim);
    rng.ResetDimensionality(new_dim);
    REQUIRE(rng.GetDimensionality() == new_dim);
}

TEST_CASE("dimensionality is stored correctly on construction", "[tests]")
{
    dimensionality_construction(1);
}

TEST_CASE("dimensionality is stored correctly on construction dim 10", "[tests]")
{
    dimensionality_construction(10);
}

TEST_CASE("ResetDimensionality updates stored value", "[tests]")
{
    dimensionality_reset(5, 10);
}


//UNIFORM RANGE TESTS

void uniform_range(RandomBase& rng, unsigned long dim, unsigned long paths)
{
    std::vector<double> v(dim);
    for (unsigned long p = 0; p < paths; ++p) {
        rng.GetUniforms(v);
        REQUIRE(all_in_unit_interval(v));
    }
}

TEST_CASE("ParkMiller GetUniforms outputs are in [0,1]", "[tests]")
{
    RandomParkMiller rng(20, 1);
    uniform_range(rng, 20, 100);
}

TEST_CASE("MersenneTwister GetUniforms outputs are in [0,1]", "[tests]")
{
    RandomMersenneTwister rng(20, 1);
    uniform_range(rng, 20, 100);
}

TEST_CASE("AntiThetic GetUniforms outputs are in [0,1]", "[tests]")
{
    Wrapper<RandomBase> inner(new RandomParkMiller(20, 1));
    AntiThetic rng(inner);
    uniform_range(rng, 20, 100);
}

TEST_CASE("StratifiedSampling GetUniforms outputs are in [0,1]", "[tests]")
{
    StratifiedSampling rng(20, 8, 1);
    uniform_range(rng, 20, 100);
}


//REPRODUCIBILITY TESTS

void reproducibility(RandomBase& a, RandomBase& b, unsigned long dim)
{
    std::vector<double> va(dim), vb(dim);
    a.GetUniforms(va);
    b.GetUniforms(vb);
    REQUIRE(va == vb);
}

TEST_CASE("ParkMiller: same seed produces identical sequence", "[tests]")
{
    RandomParkMiller a(8, 123), b(8, 123);
    reproducibility(a, b, 8);
}

TEST_CASE("MersenneTwister: same seed produces identical sequence", "[tests]")
{
    RandomMersenneTwister a(8, 123), b(8, 123);
    reproducibility(a, b, 8);
}

TEST_CASE("AntiThetic: same inner seed produces identical sequence", "[tests]")
{
    Wrapper<RandomBase> inner_a(new RandomParkMiller(8, 123));
    Wrapper<RandomBase> inner_b(new RandomParkMiller(8, 123));
    AntiThetic a(inner_a), b(inner_b);
    reproducibility(a, b, 8);
}

TEST_CASE("StratifiedSampling: same seed produces identical sequence", "[tests]")
{
    StratifiedSampling a(8, 4, 123), b(8, 4, 123);
    reproducibility(a, b, 8);
}


//DIFFERENT SEED TESTS

void different_seeds(RandomBase& a, RandomBase& b, unsigned long dim)
{
    std::vector<double> va(dim), vb(dim);
    a.GetUniforms(va);
    b.GetUniforms(vb);
    REQUIRE(va != vb);
}

TEST_CASE("ParkMiller: different seeds produce different sequences", "[tests]")
{
    RandomParkMiller a(8, 1), b(8, 2);
    different_seeds(a, b, 8);
}

TEST_CASE("MersenneTwister: different seeds produce different sequences", "[tests]")
{
    RandomMersenneTwister a(8, 1), b(8, 2);
    different_seeds(a, b, 8);
}

TEST_CASE("StratifiedSampling: different seeds produce different sequences", "[tests]")
{
    StratifiedSampling a(8, 4, 1), b(8, 4, 2);
    different_seeds(a, b, 8);
}


//RESET TESTS

void reset_reproduces_first_draw(RandomBase& rng, unsigned long dim)
{
    std::vector<double> first(dim), after(dim);
    rng.GetUniforms(first);
    // advance past the first draw
    rng.GetUniforms(after);
    rng.GetUniforms(after);
    rng.Reset();
    rng.GetUniforms(after);
    REQUIRE(first == after);
}

TEST_CASE("ParkMiller: Reset() reproduces first draw", "[tests]")
{
    RandomParkMiller rng(6, 7);
    reset_reproduces_first_draw(rng, 6);
}

TEST_CASE("MersenneTwister: Reset() reproduces first draw", "[tests]")
{
    RandomMersenneTwister rng(6, 7);
    reset_reproduces_first_draw(rng, 6);
}

TEST_CASE("AntiThetic: Reset() reproduces first draw", "[tests]")
{
    Wrapper<RandomBase> inner(new RandomParkMiller(6, 7));
    AntiThetic rng(inner);
    reset_reproduces_first_draw(rng, 6);
}

TEST_CASE("StratifiedSampling: Reset() reproduces first draw", "[tests]")
{
    StratifiedSampling rng(6, 4, 7);
    reset_reproduces_first_draw(rng, 6);
}


// SET SEED TESTS
template <typename T>
void set_seed_changes_output(unsigned long dim)
{
    T rng(dim, 1);
    std::vector<double> v1(dim), v2(dim);
    rng.GetUniforms(v1);
    rng.SetSeed(999);
    rng.GetUniforms(v2);
    REQUIRE(v1 != v2);
}

template <typename T>
void set_seed_reanchors_reset(unsigned long dim)
{
    T rng(dim, 1);
    std::vector<double> v2(dim), v3(dim);
    rng.SetSeed(999);
    rng.GetUniforms(v2);
    // Reset should replay from the new seed.
    rng.Reset();
    rng.GetUniforms(v3);
    REQUIRE(v2 == v3);
}

TEST_CASE("ParkMiller: SetSeed changes output", "[tests]")
{
    set_seed_changes_output<RandomParkMiller>(4);
}

TEST_CASE("MersenneTwister: SetSeed changes output", "[tests]")
{
    set_seed_changes_output<RandomMersenneTwister>(4);
}

TEST_CASE("ParkMiller: Reset() after SetSeed() reproduces new-seed draw", "[tests]")
{
    set_seed_reanchors_reset<RandomParkMiller>(4);
}

TEST_CASE("MersenneTwister: Reset() after SetSeed() reproduces new-seed draw", "[tests]")
{
    set_seed_reanchors_reset<RandomMersenneTwister>(4);
}


//SKIP TESTS

void skip_matches_manual_discard(RandomBase& a, RandomBase& b, unsigned long dim, unsigned long skip)
{
    std::vector<double> tmp(dim);
    // manually discard skip draws, then record the next one
    for (unsigned long i = 0; i < skip; ++i)
        a.GetUniforms(tmp);
    a.GetUniforms(tmp);

    b.Skip(skip);
    std::vector<double> after_skip(dim);
    b.GetUniforms(after_skip);

    REQUIRE(tmp == after_skip);
}

TEST_CASE("ParkMiller: Skip(3) matches manual discard", "[tests]")
{
    RandomParkMiller a(5, 42), b(5, 42);
    skip_matches_manual_discard(a, b, 5, 3);
}

TEST_CASE("MersenneTwister: Skip(3) matches manual discard", "[tests]")
{
    RandomMersenneTwister a(5, 42), b(5, 42);
    skip_matches_manual_discard(a, b, 5, 3);
}

TEST_CASE("AntiThetic: Skip(4) matches manual discard", "[tests]")
{
    Wrapper<RandomBase> inner_a(new RandomParkMiller(5, 42));
    Wrapper<RandomBase> inner_b(new RandomParkMiller(5, 42));
    AntiThetic a(inner_a), b(inner_b);
    // use an even skip for clean antithetic alignment
    skip_matches_manual_discard(a, b, 5, 4);
}

TEST_CASE("StratifiedSampling: Skip(3) matches manual discard", "[tests]")
{
    StratifiedSampling a(5, 4, 42), b(5, 4, 42);
    skip_matches_manual_discard(a, b, 5, 3);
}


//CLONE TESTS

void clone_matches_original_at_start(RandomBase& rng, unsigned long dim)
{
    RandomBase* copy = rng.clone();

    std::vector<double> orig(dim), cloned(dim);
    rng.GetUniforms(orig);
    copy->GetUniforms(cloned);
    REQUIRE(orig == cloned);

    delete copy;
}

void clone_is_independent_after_advance(RandomBase& rng, unsigned long dim)
{
    RandomBase* copy = rng.clone();

    std::vector<double> orig(dim), cloned(dim);
    // advance original by two draws
    rng.GetUniforms(orig);
    rng.GetUniforms(orig);

    // clone should still be at draw #1
    copy->GetUniforms(cloned);

    // reset original back to draw #1 so we can compare directly
    rng.Reset();
    rng.GetUniforms(orig);

    REQUIRE(orig == cloned);

    delete copy;
}

TEST_CASE("ParkMiller: clone produces same initial sequence", "[tests]")
{
    RandomParkMiller rng(5, 55);
    clone_matches_original_at_start(rng, 5);
}

TEST_CASE("MersenneTwister: clone produces same initial sequence", "[tests]")
{
    RandomMersenneTwister rng(5, 55);
    clone_matches_original_at_start(rng, 5);
}

TEST_CASE("AntiThetic: clone produces same initial sequence", "[tests]")
{
    Wrapper<RandomBase> inner(new RandomMersenneTwister(5, 55));
    AntiThetic rng(inner);
    clone_matches_original_at_start(rng, 5);
}

TEST_CASE("StratifiedSampling: clone produces same initial sequence", "[tests]")
{
    StratifiedSampling rng(5, 4, 55);
    clone_matches_original_at_start(rng, 5);
}

TEST_CASE("ParkMiller: clone is independent after original is advanced", "[tests]")
{
    RandomParkMiller rng(5, 55);
    clone_is_independent_after_advance(rng, 5);
}

TEST_CASE("MersenneTwister: clone is independent after original is advanced", "[tests]")
{
    RandomMersenneTwister rng(5, 55);
    clone_is_independent_after_advance(rng, 5);
}

TEST_CASE("StratifiedSampling: clone is independent after original is advanced", "[tests]")
{
    StratifiedSampling rng(5, 4, 55);
    clone_is_independent_after_advance(rng, 5);
}


//GAUSSIAN TESTS

void gaussians_mean_near_zero(RandomBase& rng, unsigned long paths, double tolerance)
{
    auto g = collect_gaussians(rng, paths);
    REQUIRE(std::fabs(sample_mean(g)) < tolerance);
}

void gaussians_variance_near_one(RandomBase& rng, unsigned long paths, double tolerance)
{
    auto g = collect_gaussians(rng, paths);
    REQUIRE(std::fabs(sample_variance(g) - 1.0) < tolerance);
}

TEST_CASE("ParkMiller GetGaussians: mean is near zero", "[tests]")
{
    RandomParkMiller rng(1, 1);
    gaussians_mean_near_zero(rng, 5000, 0.05);
}

TEST_CASE("ParkMiller GetGaussians: variance is near one", "[tests]")
{
    RandomParkMiller rng(1, 1);
    gaussians_variance_near_one(rng, 5000, 0.05);
}

TEST_CASE("MersenneTwister GetGaussians: mean is near zero", "[tests]")
{
    RandomMersenneTwister rng(1, 1);
    gaussians_mean_near_zero(rng, 5000, 0.05);
}

TEST_CASE("MersenneTwister GetGaussians: variance is near one", "[tests]")
{
    RandomMersenneTwister rng(1, 1);
    gaussians_variance_near_one(rng, 5000, 0.05);
}


//ANTITHETIC PAIRING TESTS

void antithetic_pairs_sum_to_one(Wrapper<RandomBase> inner, unsigned long dim, int trials)
{
    AntiThetic at(inner);
    std::vector<double> odd(dim), even(dim);

    for (int t = 0; t < trials; ++t) {
        at.GetUniforms(odd);
        at.GetUniforms(even);
        for (unsigned long i = 0; i < dim; ++i)
            REQUIRE(std::fabs(odd[i] + even[i] - 1.0) < EPSILON);
    }
}

TEST_CASE("AntiThetic(ParkMiller): consecutive pairs satisfy U + (1-U) == 1", "[tests]")
{
    antithetic_pairs_sum_to_one(Wrapper<RandomBase>(new RandomParkMiller(6, 1)), 6, 10);
}

TEST_CASE("AntiThetic(MersenneTwister): consecutive pairs satisfy U + (1-U) == 1", "[tests]")
{
    antithetic_pairs_sum_to_one(Wrapper<RandomBase>(new RandomMersenneTwister(6, 1)), 6, 10);
}


//ANTITHETIC VARIANCE REDUCTION

void antithetic_reduces_gaussian_variance(unsigned long paths)
{
    // paths must be even
    RandomParkMiller raw(1, 1);
    Wrapper<RandomBase> at_inner(new RandomParkMiller(1, 1));
    AntiThetic at(at_inner);

    // collect raw Gaussian draws
    auto raw_draws = collect_gaussians(raw, paths);

    // collect antithetic pair means
    std::vector<double> at_means;
    at_means.reserve(paths / 2);
    std::vector<double> g1(1), g2(1);
    for (unsigned long p = 0; p < paths / 2; ++p) {
        at.GetGaussians(g1);
        at.GetGaussians(g2);
        at_means.push_back(0.5 * (g1[0] + g2[0]));
    }

    REQUIRE(sample_variance(at_means) < sample_variance(raw_draws));
}

TEST_CASE("AntiThetic: pair-mean variance is less than raw variance", "[tests]")
{
    antithetic_reduces_gaussian_variance(2000);
}

//STRATIFIED VARIANCE REDUCTION

TEST_CASE("StratifiedSampling: each stratum is used once per dimension in one batch", "[tests]")
{
    stratified_uses_each_stratum_once_per_dimension(4, 8, 123);
}

TEST_CASE("StratifiedSampling: ResetDimensionality updates stored value", "[tests]")
{
    StratifiedSampling rng(3, 4, 1);
    rng.ResetDimensionality(7);
    REQUIRE(rng.GetDimensionality() == 7);

    std::vector<double> v(7);
    rng.GetUniforms(v);
    REQUIRE(v.size() == 7);
}

// MOMENT MATCHING VARIANCE REDUCTION

// Check that over one full batch, each dimension has sample mean 0 after moment matching is applied across paths.
TEST_CASE("MomentMatching forces Gaussian batch means near zero per dimension", "[tests]")
{
    const unsigned long dim = 5;
    const unsigned long batchSize = 20;

    Wrapper<RandomBase> inner(new RandomMersenneTwister(dim, 1));
    MomentMatching rng(inner, batchSize);

    std::vector<std::vector<double>> batch(batchSize, std::vector<double>(dim));

    for (unsigned long p = 0; p < batchSize; ++p)
        rng.GetGaussians(batch[p]);

    for (unsigned long j = 0; j < dim; ++j)
    {
        std::vector<double> column(batchSize);
        for (unsigned long p = 0; p < batchSize; ++p)
            column[p] = batch[p][j];

        REQUIRE(std::fabs(sample_mean(column)) < 1e-12);
    }
}

// Check that over one full batch, each dimension has sample variance 1 after moment matching is applied across paths.
TEST_CASE("MomentMatching forces Gaussian batch variances near one per dimension", "[tests]")
{
    const unsigned long dim = 5;
    const unsigned long batchSize = 20;

    Wrapper<RandomBase> inner(new RandomMersenneTwister(dim, 1));
    MomentMatching rng(inner, batchSize);

    std::vector<std::vector<double>> batch(batchSize, std::vector<double>(dim));

    for (unsigned long p = 0; p < batchSize; ++p)
        rng.GetGaussians(batch[p]);

    for (unsigned long j = 0; j < dim; ++j)
    {
        std::vector<double> column(batchSize);
        for (unsigned long p = 0; p < batchSize; ++p)
            column[p] = batch[p][j];

        REQUIRE(std::fabs(sample_variance(column) - 1.0) < 1e-12);
    }
}

TEST_CASE("MomentMatching: Reset() reproduces first adjusted batch draw", "[tests]")
{
    const unsigned long dim = 5;
    const unsigned long batchSize = 20;

    Wrapper<RandomBase> inner(new RandomMersenneTwister(dim, 7));
    MomentMatching rng(inner, batchSize);

    std::vector<double> first(dim), after(dim);

    rng.GetGaussians(first);

    // advance through a few more paths
    for (int i = 0; i < 3; ++i)
        rng.GetGaussians(after);

    rng.Reset();
    rng.GetGaussians(after);

    REQUIRE(first == after);
}