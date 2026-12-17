// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr122066.c
// tags: portable c99
// c-note: The anonymous struct is named lowres_s at file scope; the
// c-note: long operands are cast to c_longlong for the arithmetic.
struct lowres_s {
    wp_ssd: [3]c_longlong,
    wp_sum: [3]c_longlong
}
var m_lowres: lowres_s = lowres_s { wp_ssd: [0, ..], wp_sum: [0, ..] };
fn calcAdaptiveQuantFrame() -> void {
    for (var i: i32 = 0; i < 3; i += 1) {
        unsafe {
            var sum: c_long = m_lowres.wp_sum[i as usize] as c_long;
            var ssd: c_longlong = m_lowres.wp_ssd[i as usize];
            m_lowres.wp_ssd[i as usize] = ssd - (sum as c_longlong);
        }
    }
    for (var j: i32 = 0; j < 3; j += 1) {
        unsafe {
            var sum2: c_long = m_lowres.wp_sum[j as usize] as c_long;
            var ssd2: c_longlong = m_lowres.wp_ssd[j as usize];
            m_lowres.wp_ssd[j as usize] = ssd2 + (sum2 as c_longlong);
        }
    }
}
