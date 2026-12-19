#ifndef SC_SAFEC_MATH_H
#define SC_SAFEC_MATH_H

double sc_math_sin(double x);
double sc_math_cos(double x);
double sc_math_tan(double x);
double sc_math_asin(double x);
double sc_math_acos(double x);
double sc_math_atan(double x);
double sc_math_atan2(double y, double x);
double sc_math_sinh(double x);
double sc_math_cosh(double x);
double sc_math_tanh(double x);
double sc_math_asinh(double x);
double sc_math_acosh(double x);
double sc_math_atanh(double x);
double sc_math_exp(double x);
double sc_math_exp2(double x);
double sc_math_expm1(double x);
double sc_math_log(double x);
double sc_math_log2(double x);
double sc_math_log10(double x);
double sc_math_log1p(double x);
double sc_math_pow(double x, double y);
double sc_math_cbrt(double x);
double sc_math_hypot(double x, double y);

float sc_math_sinf(float x);
float sc_math_cosf(float x);
float sc_math_tanf(float x);
float sc_math_asinf(float x);
float sc_math_acosf(float x);
float sc_math_atanf(float x);
float sc_math_atan2f(float y, float x);
float sc_math_sinhf(float x);
float sc_math_coshf(float x);
float sc_math_tanhf(float x);
float sc_math_asinhf(float x);
float sc_math_acoshf(float x);
float sc_math_atanhf(float x);
float sc_math_expf(float x);
float sc_math_exp2f(float x);
float sc_math_expm1f(float x);
float sc_math_logf(float x);
float sc_math_log2f(float x);
float sc_math_log10f(float x);
float sc_math_log1pf(float x);
float sc_math_powf(float x, float y);
float sc_math_cbrtf(float x);
float sc_math_hypotf(float x, float y);

/* Exact IEEE 754 operations (spec/bindings.md §5.2, libsc_math_exact.a). */
double sc_math_sqrt(double x);
double sc_math_fabs(double x);
double sc_math_copysign(double x, double y);
double sc_math_floor(double x);
double sc_math_ceil(double x);
double sc_math_trunc(double x);
double sc_math_round(double x);
double sc_math_round_even(double x);
double sc_math_fmod(double x, double y);
double sc_math_fmin(double x, double y);
double sc_math_fmax(double x, double y);
double sc_math_fma(double x, double y, double z);
double sc_math_ldexp(double x, int exp);
double sc_math_frexp(double x, int *exp);
double sc_math_modf(double x, double *iptr);

float sc_math_sqrtf(float x);
float sc_math_fabsf(float x);
float sc_math_copysignf(float x, float y);
float sc_math_floorf(float x);
float sc_math_ceilf(float x);
float sc_math_truncf(float x);
float sc_math_roundf(float x);
float sc_math_round_evenf(float x);
float sc_math_fmodf(float x, float y);
float sc_math_fminf(float x, float y);
float sc_math_fmaxf(float x, float y);
float sc_math_fmaf(float x, float y, float z);
float sc_math_ldexpf(float x, int exp);
float sc_math_frexpf(float x, int *exp);
float sc_math_modff(float x, float *iptr);

#endif
