#include "core_priv.h"

double sc_math_expm1(double x) { return (double)core_expm1((long double)x); }
