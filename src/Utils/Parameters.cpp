// Reference: Chapter 4 of Joshi

#include <cmath>
#include "../../Include/Utils/Parameters.hpp"

// Construct a Parameters object by making a polymorphic copy of the given inner parameter object
Parameters::Parameters(const ParametersInner &innerObject)
{
   InnerObjectPtr = innerObject.clone();
}

// Copy constructor: make a fresh copy of the inner object instead of just copying the pointer
Parameters::Parameters(const Parameters &original)
{
   InnerObjectPtr = original.InnerObjectPtr->clone();
}

// Assignment operator: replace the old inner object with a copied version of the new one
Parameters &Parameters::operator=(const Parameters &original)
{
   if (this != &original)
   {
      delete InnerObjectPtr;
      InnerObjectPtr = original.InnerObjectPtr->clone();
   }
   return *this;
}

// Destructor: delete the owned inner object to avoid memory leaks
Parameters::~Parameters()
{
   delete InnerObjectPtr;
}

// To define Integral
double Parameters::Integral(double time1, double time2) const
{
   return InnerObjectPtr->Integral(time1, time2);
}

// To define IntegralSquare
double Parameters::IntegralSquare(double time1, double time2) const
{
   return InnerObjectPtr->IntegralSquare(time1, time2);
}

// Return the average value of the parameter over the interval [time1, time2]
double Parameters::Mean(double time1, double time2) const
{
   double total = Integral(time1, time2);
   return total / (time2 - time1);
}

// Return the average of the squared parameter over the interval [time1, time2]
double Parameters::RootMeanSquare(double time1, double time2) const
{
   double total = IntegralSquare(time1, time2);
   return std::sqrt(total / (time2 - time1));
}

// Construct a constant parameter and store both the constant itself and its square
ParametersConstant::ParametersConstant(double constant)
{
   Constant = constant;
   ConstantSquare = Constant * Constant;
}

// Return a heap-allocated copy of this object, needed so Parameters can copy polymorphically
ParametersInner *ParametersConstant::clone() const
{
   return new ParametersConstant(*this);
}

// For a constant parameter c, integral from time1 to time2 is c * (time2 - time1)
double ParametersConstant::Integral(double time1, double time2) const
{
   return (time2 - time1) * Constant;
}

// For a constant parameter c, integral of c^2 from time1 to time2 is c^2 * (time2 - time1)
double ParametersConstant::IntegralSquare(double time1, double time2) const
{
   return (time2 - time1) * ConstantSquare;
}