#include "core_priv.h"

double sc_math_hypot(double x, double y) { return (double)core_hypot((long double)x, (long double)y); }
