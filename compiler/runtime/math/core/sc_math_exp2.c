#include "core_priv.h"

double sc_math_exp2(double x) { return (double)core_exp((long double)x * CORE_LN2); }
