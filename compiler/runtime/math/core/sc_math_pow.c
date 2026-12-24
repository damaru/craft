#include "core_priv.h"

double sc_math_pow(double x, double y) { return (double)core_pow((long double)x, (long double)y); }
