#include "core_priv.h"

float sc_math_atanf(float x) { return (float)core_atan((long double)x); }
