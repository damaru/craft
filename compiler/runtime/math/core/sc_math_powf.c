#include "core_priv.h"

float sc_math_powf(float x, float y) { return (float)core_pow((long double)x, (long double)y); }
