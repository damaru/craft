#include "core_priv.h"

float sc_math_exp2f(float x) { return (float)core_exp((long double)x * CORE_LN2); }
