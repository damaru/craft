#include "core_priv.h"

float sc_math_tanhf(float x) { return (float)core_tanh((long double)x); }
