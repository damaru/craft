#include "core_priv.h"

float sc_math_hypotf(float x, float y) { return (float)core_hypot((long double)x, (long double)y); }
