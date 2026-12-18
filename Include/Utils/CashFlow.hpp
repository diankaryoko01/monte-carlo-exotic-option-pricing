#pragma once

#include <stddef.h>

struct CashFlow {
    unsigned int TimeIndex; // index of the cash flow time
    double Amount;          // value of the cash flow
    
    CashFlow(unsigned int TimeIndex_ = 0, double Amount_ = 0.0)
        : TimeIndex(TimeIndex_),
          Amount(Amount_){};
}; 