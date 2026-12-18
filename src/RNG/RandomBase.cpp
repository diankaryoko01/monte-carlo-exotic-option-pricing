#include "../../Include/RNG/RandomBase.hpp"
#include <cmath>
#include <stdexcept>

// Inverse normal CDF
// Beasley-Springer-Moro approximation
// Joshi, p.271
static double InverseNormalCDF_BSM(double u)
{

    // Define coefficient arrays for the BSM algorithm
    static const double a[] = {
        2.50662823884, -18.61500062529, 41.39119773534, -25.44106049637};

    static const double b[] = {
        -8.47351093090, 23.08336743743, -21.06224101826, 3.13082909833};

    // Tail coefficient array for BSM algorithm.
    static const double c[] = {
        0.3374754822726147, 0.9761690190917186, 0.1607979714918209,
        0.0276438810333863, 0.0038405729373609, 0.0003951896511349,
        0.0000321767881768, 0.0000002888167364, 0.0000003960315187};

    // Verify we are given a U(0,1)
    if (u <= 0.0 || u >= 1.0)
        throw std::invalid_argument("InverseNormalCDF_BSM: input must be in (0,1)");

    // Center the input around 0,
    double x = u - 0.5;

    // Polynomial approximation for centre values.
    if (std::fabs(x) < 0.42)
    {
        double r = x * x;
        return x * (((a[3] * r + a[2]) * r + a[1]) * r + a[0]) /
               ((((b[3] * r + b[2]) * r + b[1]) * r + b[0]) * r + 1.0);
    }

    // Moro loglog approximation for tail values.
    double r = (x > 0.0) ? (1.0 - u) : u;
    double s = std::log(-std::log(r));
    double t = c[0] + s * (c[1] + s * (c[2] + s * (c[3] + s * (c[4] +
                                                               s * (c[5] + s * (c[6] + s * (c[7] + s * c[8])))))));

    return (x > 0.0) ? t : -t;
}

// Inverse Normal CDF
// P.J. Acklam (2003), "An algorithm for computing the inverse normal cumulative distribution function"
// To put simply, BSM is a teaching legacy algorithm; Acklam is a tad slower but production + more accurate in tails, which might become relevant as financial data is often heavy tailed --> good to compare if we are also simulating via jump diffusion / Lévy jumps for a more realistic testing situation
static double InverseNormalCDF_Acklam(double u)
{

    // Check we are given a U(0,1)
    if (u <= 0.0 || u >= 1.0)
        throw std::invalid_argument("InverseNormalCDF_Acklam: input must be in (0,1)");

    // Centre approximation coefficients.
    static const double a[] = {
        -3.969683028665376e+01,
        2.209460984245205e+02,
        -2.759285104469687e+02,
        1.383577518672690e+02,
        -3.066479806614716e+01,
        2.506628277459239e+00};
    static const double b[] = {
        -5.447609879822406e+01,
        1.615858368580409e+02,
        -1.556989798598866e+02,
        6.680131188771972e+01,
        -1.328068155288572e+01};

    // Tail approx coefficients.
    static const double c[] = {
        -7.784894002430293e-03,
        -3.223964580411365e-01,
        -2.400758277161838e+00,
        -2.549732539343734e+00,
        4.374664141464968e+00,
        2.938163982698783e+00};
    static const double d[] = {
        7.784695709041462e-03,
        3.224671290700398e-01,
        2.445134137142996e+00,
        3.754408661907416e+00};

    // Compute lower tail / centre / upper tail cutoffs
    static const double p_low = 0.02425;
    static const double p_high = 1.0 - p_low;

    // Result placeholder.
    double z = 0.0;

    if (u < p_low)
    {
        // Lower tail.
        double q = std::sqrt(-2.0 * std::log(u));
        z = (((((c[0] * q + c[1]) * q + c[2]) * q + c[3]) * q + c[4]) * q + c[5]) /
            ((((d[0] * q + d[1]) * q + d[2]) * q + d[3]) * q + 1.0);
    }
    else if (u <= p_high)
    {
        // Central region.
        double q = u - 0.5;
        double r = q * q;
        z = (((((a[0] * r + a[1]) * r + a[2]) * r + a[3]) * r + a[4]) * r + a[5]) * q /
            (((((b[0] * r + b[1]) * r + b[2]) * r + b[3]) * r + b[4]) * r + 1.0);
    }
    else
    {
        // Upper tail (by symmetry with lower tail).
        double q = std::sqrt(-2.0 * std::log(1.0 - u));
        z = -(((((c[0] * q + c[1]) * q + c[2]) * q + c[3]) * q + c[4]) * q + c[5]) /
            ((((d[0] * q + d[1]) * q + d[2]) * q + d[3]) * q + 1.0);
    }

    return z;
}

// Class contructor
// Takes input: Dimensionality
RandomBase::RandomBase(unsigned long Dimensionality)
    // Initialise member.
    : Dimensionality_(Dimensionality)
{
}

// Return current dimensionality.
unsigned long RandomBase::GetDimensionality() const
{
    return Dimensionality_;
}

// Change current dimensionality.
void RandomBase::ResetDimensionality(unsigned long NewDimensionality)
{
    Dimensionality_ = NewDimensionality;
}

// Fill Variates with Gaussian random numbers.
void RandomBase::GetGaussians(std::vector<double> &Variates)
{
    GetUniforms(Variates);

    for (unsigned long i = 0; i < Dimensionality_; i++)
    {
        Variates[i] = InverseNormalCDF_BSM(Variates[i]);
    }
}

void RandomBase::Skip(unsigned long /*numberOfPaths*/)
{
    // Default no-op: subclasses (RandomParkMiller, AntiThetic) override this.
}

void RandomBase::Reset()
{
    // Default no-op: subclasses (RandomParkMiller, AntiThetic) override this.
}