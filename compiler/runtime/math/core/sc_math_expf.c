#include "core_priv.h"

float sc_math_expf(float x) { return (float)core_exp((long double)x); }
