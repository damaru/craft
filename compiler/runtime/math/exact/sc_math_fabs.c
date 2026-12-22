#include "craft_math.h"
#include "exact_priv.h"

double sc_math_fabs(double x) {
    return sc_bits_to_f64(sc_f64_to_bits(x) & ~SC_F64_SIGN_MASK);
}
