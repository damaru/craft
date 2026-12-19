#include "safec_math.h"
#include "exact_priv.h"

double sc_math_fmin(double x, double y) {
    uint64_t ux = sc_f64_to_bits(x);
    uint64_t uy = sc_f64_to_bits(y);

    if (sc_f64_isnan(ux)) return y;
    if (sc_f64_isnan(uy)) return x;
    if (x == 0.0 && y == 0.0)
        return (ux & SC_F64_SIGN_MASK) ? x : y;
    return x < y ? x : y;
}
