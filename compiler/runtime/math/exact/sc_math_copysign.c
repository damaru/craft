#include "craft_math.h"
#include "exact_priv.h"

double sc_math_copysign(double x, double y) {
    uint64_t ux = sc_f64_to_bits(x) & ~SC_F64_SIGN_MASK;
    uint64_t sy = sc_f64_to_bits(y) & SC_F64_SIGN_MASK;
    return sc_bits_to_f64(ux | sy);
}
