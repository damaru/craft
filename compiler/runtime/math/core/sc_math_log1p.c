#include "core_priv.h"

double sc_math_log1p(double x) { return (double)core_log1p((long double)x); }
