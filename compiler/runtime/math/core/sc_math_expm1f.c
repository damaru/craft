#include "core_priv.h"

float sc_math_expm1f(float x) { return (float)core_expm1((long double)x); }
