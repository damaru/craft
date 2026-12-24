#include "core_priv.h"

float sc_math_coshf(float x) { return (float)core_cosh((long double)x); }
