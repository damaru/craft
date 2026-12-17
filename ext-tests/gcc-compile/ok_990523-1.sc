// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/990523-1.c
// tags: portable c89
// c-note: uninitialized b0, bo1 and sum are zero-initialized (null/0).
// c-note: the pre/post inc/dec steps in the loop update and body are
// c-note: sequenced explicitly; all pointer steps and dereferences are
// c-note: inside unsafe. extern decwin becomes a defined zero array.
var decwin: [544]f32 = [0.0, ..];
fn synth_1to1(bandPtr: ptr f32, channel: i32, out: ptr c_uchar, pnt: ptr i32) -> i32 {
    const step: i32 = 2;
    var samples: ptr c_short = null;
    var b0: ptr f32 = null;
    var clip: i32 = 0;
    var bo1: i32 = 0;
    unsafe {
        samples = (out + ((*pnt) as usize)) as ptr c_short;
    }
    {
        var j: i32 = 15;
        var window: ptr f32 = null;
        unsafe {
            window = (((&decwin[0]) as ptr f32) + 16) - (bo1 as usize);
        }
        while (j != 0) {
            var sum: f32 = 0.0;
            unsafe {
                window = window - 1;
                var wv: f32 = *window;
                var bv: f32 = *b0;
                b0 = b0 + 1;
                sum = sum - (wv * bv);
            }
            unsafe {
                window = window - 1;
                var wv: f32 = *window;
                var bv: f32 = *b0;
                b0 = b0 + 1;
                sum = sum - (wv * bv);
            }
            unsafe {
                window = window - 1;
                var wv: f32 = *window;
                var bv: f32 = *b0;
                b0 = b0 + 1;
                sum = sum - (wv * bv);
            }
            unsafe {
                window = window - 1;
                var wv: f32 = *window;
                var bv: f32 = *b0;
                b0 = b0 + 1;
                sum = sum - (wv * bv);
            }
            unsafe {
                window = window - 1;
                var wv: f32 = *window;
                var bv: f32 = *b0;
                b0 = b0 + 1;
                sum = sum - (wv * bv);
            }
            unsafe {
                window = window - 1;
                var wv: f32 = *window;
                var bv: f32 = *b0;
                b0 = b0 + 1;
                sum = sum - (wv * bv);
            }
            unsafe {
                window = window - 1;
                var wv: f32 = *window;
                var bv: f32 = *b0;
                b0 = b0 + 1;
                sum = sum - (wv * bv);
            }
            unsafe {
                window = window - 1;
                var wv: f32 = *window;
                var bv: f32 = *b0;
                b0 = b0 + 1;
                sum = sum - (wv * bv);
            }
            if (sum > 32767.0) {
                unsafe {
                    *samples = 32767 as c_short;
                }
            }
            clip += 1;
            j -= 1;
            unsafe {
                b0 = b0 - 32;
                window = window - 16;
                samples = samples + (step as usize);
            }
        }
    }
    return 0;
}
