#include "core_priv.h"

float sc_math_atan2f(float y, float x) { return (float)core_atan2((long double)y, (long double)x); }
