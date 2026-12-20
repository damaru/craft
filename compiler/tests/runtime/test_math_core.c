#include <assert.h>
#include <math.h>
#include "safec_math.h"

static int near(double a, double b, double eps) {
    double d = a - b;
    if (d < 0.0) d = -d;
    return d <= eps;
}

int main(void) {
    assert(near(sc_math_sin(0.0), 0.0, 1e-15));
    assert(near(sc_math_cos(0.0), 1.0, 1e-15));
    assert(near(sc_math_sin(1.5707963267948966), 1.0, 1e-14));
    assert(near(sc_math_cos(3.1415926535897932), -1.0, 1e-14));
    assert(near(sc_math_tan(0.7853981633974483), 1.0, 1e-14));
    assert(near(sc_math_atan(1.0), 0.7853981633974483, 1e-14));
    assert(near(sc_math_atan2(1.0, 1.0), 0.7853981633974483, 1e-14));
    assert(near(sc_math_asin(0.5), 0.5235987755982989, 1e-14));
    assert(near(sc_math_acos(0.5), 1.0471975511965979, 1e-14));

    assert(near(sc_math_exp(0.0), 1.0, 1e-15));
    assert(near(sc_math_exp(1.0), 2.7182818284590452, 1e-14));
    assert(near(sc_math_exp2(10.0), 1024.0, 1e-11));
    assert(near(sc_math_expm1(1e-7), 1e-7, 1e-13));
    assert(near(sc_math_log(2.7182818284590452), 1.0, 1e-14));
    assert(near(sc_math_log2(1024.0), 10.0, 1e-13));
    assert(near(sc_math_log10(1000.0), 3.0, 1e-13));
    assert(near(sc_math_log1p(1e-7), 1e-7, 1e-13));

    assert(near(sc_math_sinh(0.0), 0.0, 1e-15));
    assert(near(sc_math_cosh(0.0), 1.0, 1e-15));
    assert(near(sc_math_tanh(0.0), 0.0, 1e-15));
    assert(near(sc_math_asinh(sc_math_sinh(1.2)), 1.2, 1e-13));
    assert(near(sc_math_acosh(sc_math_cosh(1.2)), 1.2, 1e-13));
    assert(near(sc_math_atanh(sc_math_tanh(0.5)), 0.5, 1e-13));

    assert(near(sc_math_pow(2.0, 10.0), 1024.0, 1e-11));
    assert(near(sc_math_pow(-2.0, 3.0), -8.0, 1e-13));
    assert(near(sc_math_cbrt(27.0), 3.0, 1e-14));
    assert(near(sc_math_cbrt(-8.0), -2.0, 1e-14));
    assert(near(sc_math_hypot(3.0, 4.0), 5.0, 1e-14));

    /* float wrappers */
    assert(near((double)sc_math_sinf(0.0f), 0.0, 1e-6));
    assert(near((double)sc_math_expf(1.0f), 2.7182818, 1e-6));
    assert(near((double)sc_math_logf(1.0f), 0.0, 1e-6));
    assert(near((double)sc_math_hypotf(3.0f, 4.0f), 5.0, 1e-6));
    return 0;
}
