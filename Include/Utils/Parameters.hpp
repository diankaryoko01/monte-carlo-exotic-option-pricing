// Reference: Chapter 4 of Joshi

#pragma once

class ParametersInner
{
    public:
        ParametersInner() {}

        virtual ParametersInner* clone() const = 0;
        virtual double Integral(double time1, double time2) const = 0;
        virtual double IntegralSquare(double time1, double time2) const = 0;

        virtual ~ParametersInner() {}
};

class Parameters
{
    public:
        Parameters(const ParametersInner& innerObject);
        Parameters(const Parameters& original);
        Parameters& operator=(const Parameters& original);
        ~Parameters();

        double Integral(double time1, double time2) const;
        double IntegralSquare(double time1, double time2) const;

        double Mean(double time1, double time2) const;
        double RootMeanSquare(double time1, double time2) const;

    private:
        ParametersInner* InnerObjectPtr;
};

class ParametersConstant : public ParametersInner
{
    public:
        ParametersConstant(double constant);

        virtual ParametersInner* clone() const;
        virtual double Integral(double time1, double time2) const;
        virtual double IntegralSquare(double time1, double time2) const;

    private:
        double Constant;
        double ConstantSquare;
};