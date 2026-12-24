#include "core_priv.h"

float sc_math_atanhf(float x) { return (float)core_atanh((long double)x); }
