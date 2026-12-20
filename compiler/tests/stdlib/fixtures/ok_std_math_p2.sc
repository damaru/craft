// Runtime coverage for the P2 public surface of std/math.
use m = include(std/math.sc);
use io = cinclude("stdio.h");

pub fn main() -> i32 {
    const b1: u64 = m.to_bits(1.0);
    const b2: u64 = m.to_bits(-0.0);
    const b3: u32 = m.to_bitsf(1.0);
    const md: (f64, f64) = m.modf(-2.75);
    const fr: (f64, i32) = m.frexp(6.0);
    const sc: (f64, f64) = m.sin_cos(0.0);
    const scf: (f32, f32) = m.sin_cosf(0.0);
    var xsf: [4]f32 = [1.0, 2.0, 3.0, 4.0];
    var xsd: [4]f64 = [1.0, 2.0, 3.0, 4.0];
    unsafe {
        io.printf("bits=%llx %llx %x %d %d\n", b1 as c_ulonglong, b2 as c_ulonglong,
                  b3 as c_uint, (m.from_bits(b1) == 1.0) as i32,
                  (m.from_bitsf(b3) == 1.0) as i32);
        io.printf("class=%d %d %d %d %d\n", m.classify(0.0) as i32,
                  m.classify(1.0) as i32, m.classify(1.0 / 0.0) as i32,
                  m.classify(5e-324) as i32, m.classify(0.0 / 0.0) as i32);
        io.printf("pred=%d %d %d %d %d %d\n", m.is_normal(1.0) as i32,
                  m.is_normal(5e-324) as i32, m.is_normal(1.0 / 0.0) as i32,
                  m.is_sign_negative(-0.0) as i32, m.is_sign_negative(0.0) as i32,
                  m.is_sign_negative(-2.0) as i32);
        io.printf("predf=%d %d %d\n", m.is_normalf(1.0) as i32,
                  m.is_sign_negativef(-0.0) as i32, m.is_inff(1.0 / 0.0) as i32);
        io.printf("sign=%d %d %d %d %d\n", (m.signum(-0.0) == -1.0) as i32,
                  (m.signum(3.0) == 1.0) as i32,
                  (m.copysign(2.0, -0.0) == -2.0) as i32,
                  (m.fmin(2.0, 3.0) == 2.0) as i32,
                  (m.fmax(2.0, 3.0) == 3.0) as i32);
        io.printf("clamp=%d %d %d\n", (m.fclamp(5.0, 0.0, 3.0) == 3.0) as i32,
                  m.is_nan(m.fclamp(0.0 / 0.0, 0.0, 1.0)) as i32,
                  (m.fclampf(0.5, 1.0, 2.0) == 1.0) as i32);
        io.printf("round=%d %d %d %d %d\n", (m.round_even(2.5) == 2.0) as i32,
                  (m.round_even(3.5) == 4.0) as i32,
                  (m.round_even(-2.5) == -2.0) as i32,
                  (m.ceil(-0.5) == 0.0 && m.is_sign_negative(m.ceil(-0.5))) as i32,
                  (m.fract(-1.25) == -0.25) as i32);
        io.printf("modf=%d %d %d %d\n", (md.0 == -0.75) as i32,
                  (md.1 == -2.0) as i32, (m.fmod(7.0, 4.0) == 3.0) as i32,
                  (m.fractf(2.75) == 0.75) as i32);
        io.printf("scale=%d %d %d %d %d\n", (fr.0 == 0.75) as i32, fr.1,
                  (m.ldexp(1.5, 3) == 12.0) as i32,
                  (m.fma(2.0, 3.0, 4.0) == 10.0) as i32,
                  (m.round_evenf(2.5) == 2.0) as i32);
        io.printf("pow=%d %d %d %d %d %d\n", (m.powi(2.0, 10) == 1024.0) as i32,
                  (m.abs(m.exp2(3.0) - 8.0) < 1e-12) as i32,
                  (m.expm1(0.0) == 0.0) as i32, (m.log1p(0.0) == 0.0) as i32,
                  (m.cbrt(8.0) == 2.0) as i32, (m.hypot(3.0, 4.0) == 5.0) as i32);
        io.printf("trig=%d %d %d %d %d\n", (sc.0 == 0.0) as i32,
                  (sc.1 == 1.0) as i32,
                  (m.abs(m.to_radians(180.0) - m.PI) < 1e-15) as i32,
                  (m.abs(m.to_degrees(m.PI) - 180.0) < 1e-12) as i32,
                  (m.sinh(0.0) == 0.0 && m.cosh(0.0) == 1.0 && m.tanh(0.0) == 0.0) as i32);
        io.printf("trigf=%d %d %d %d\n", (m.sqrtf(9.0) == 3.0) as i32,
                  (m.powif(2.0, 10) == 1024.0) as i32,
                  (m.abs((scf.1 as f64) - 1.0) < 1e-6 && scf.0 == 0.0) as i32,
                  (m.abs((m.to_radiansf(180.0) as f64) - (m.PI_F32 as f64)) < 1e-6) as i32);
        io.printf("red=%d %d %d %d %d\n", (m.sum(xsd[..]) == 10.0) as i32,
                  (m.sum_ordered(xsd[..]) == 10.0) as i32,
                  (m.dot(xsd[..], xsd[..]) == 30.0) as i32,
                  (m.abs(m.norm2(xsd[..]) - 5.477225575051661) < 1e-12) as i32,
                  (m.sumf(xsf[..]) == 10.0 && m.dotf(xsf[..], xsf[..]) == 30.0) as i32);
        io.printf("gen=%d %d %d %d\n", m.min(i32, 7, 3), m.max(i32, 7, 3),
                  m.clamp(i32, 15, 0, 10), m.clamp(i32, -1, 0, 10));
        io.printf("const=%d %d %d %d\n", (m.F64_EPSILON == 2.220446049250313e-16) as i32,
                  (m.F32_MAX == 3.4028235e38) as i32,
                  (m.LN_2 == 0.6931471805599453 && m.SQRT_2 == 1.4142135623730951) as i32,
                  (m.F64_MIN_SUBNORMAL != 0.0 && m.classify(m.F64_MIN_SUBNORMAL) == m.FloatClass.Subnormal) as i32);
    }
    return 0;
}
