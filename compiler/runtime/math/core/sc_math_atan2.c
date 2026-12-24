#include "core_priv.h"

double sc_math_atan2(double y, double x) { return (double)core_atan2((long double)y, (long double)x); }
