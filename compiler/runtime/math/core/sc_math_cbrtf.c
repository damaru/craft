#include "core_priv.h"

float sc_math_cbrtf(float x) { return (float)core_cbrt((long double)x); }
