#include "core_priv.h"

float sc_math_log1pf(float x) { return (float)core_log1p((long double)x); }
