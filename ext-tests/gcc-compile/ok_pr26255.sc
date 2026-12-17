// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr26255.c
// tags: portable c89 needs-cpp
// c-note: the int16_t typedef is folded to c_short. MULS/SUM8 are
// c-note: expanded by hand (8 lines each, offsets 0*64..7*64). The
// c-note: macro products promote to i32 before multiplying. synth_buf
// c-note: and w are uninitialized in C and null here; p = synth_buf+16
// c-note: and w+32 are formed inside unsafe. *dither_state read and
// c-note: *samples write are inside unsafe.
extern "C" {
    fn round_sample(sum: ptr i32) -> i32;
}
fn foo(dither_state: ptr i32, samples: ptr i32) -> void {
    var synth_buf: ptr c_short = null;
    var w: ptr const c_short = null;
    var p: ptr const c_short = null;
    var sum: i32 = 0;
    unsafe {
        sum = *dither_state;
    }
    unsafe {
        p = (synth_buf + (16 as usize)) as ptr const c_short;
    }
            unsafe {
                var wv0: c_short = w[0];
                var pv0: c_short = p[0];
                sum = sum + (((wv0 as i32)) * ((pv0 as i32)));
            }
            unsafe {
                var wv1: c_short = w[64];
                var pv1: c_short = p[64];
                sum = sum + (((wv1 as i32)) * ((pv1 as i32)));
            }
            unsafe {
                var wv2: c_short = w[128];
                var pv2: c_short = p[128];
                sum = sum + (((wv2 as i32)) * ((pv2 as i32)));
            }
            unsafe {
                var wv3: c_short = w[192];
                var pv3: c_short = p[192];
                sum = sum + (((wv3 as i32)) * ((pv3 as i32)));
            }
            unsafe {
                var wv4: c_short = w[256];
                var pv4: c_short = p[256];
                sum = sum + (((wv4 as i32)) * ((pv4 as i32)));
            }
            unsafe {
                var wv5: c_short = w[320];
                var pv5: c_short = p[320];
                sum = sum + (((wv5 as i32)) * ((pv5 as i32)));
            }
            unsafe {
                var wv6: c_short = w[384];
                var pv6: c_short = p[384];
                sum = sum + (((wv6 as i32)) * ((pv6 as i32)));
            }
            unsafe {
                var wv7: c_short = w[448];
                var pv7: c_short = p[448];
                sum = sum + (((wv7 as i32)) * ((pv7 as i32)));
            }
    unsafe {
        p = (synth_buf + (48 as usize)) as ptr const c_short;
    }
    var w2: ptr const c_short = null;
    unsafe {
        w2 = (w + (32 as usize)) as ptr const c_short;
    }
            unsafe {
                var xv0: c_short = w2[0];
                var yv0: c_short = p[0];
                sum = sum - (((xv0 as i32)) * ((yv0 as i32)));
            }
            unsafe {
                var xv1: c_short = w2[64];
                var yv1: c_short = p[64];
                sum = sum - (((xv1 as i32)) * ((yv1 as i32)));
            }
            unsafe {
                var xv2: c_short = w2[128];
                var yv2: c_short = p[128];
                sum = sum - (((xv2 as i32)) * ((yv2 as i32)));
            }
            unsafe {
                var xv3: c_short = w2[192];
                var yv3: c_short = p[192];
                sum = sum - (((xv3 as i32)) * ((yv3 as i32)));
            }
            unsafe {
                var xv4: c_short = w2[256];
                var yv4: c_short = p[256];
                sum = sum - (((xv4 as i32)) * ((yv4 as i32)));
            }
            unsafe {
                var xv5: c_short = w2[320];
                var yv5: c_short = p[320];
                sum = sum - (((xv5 as i32)) * ((yv5 as i32)));
            }
            unsafe {
                var xv6: c_short = w2[384];
                var yv6: c_short = p[384];
                sum = sum - (((xv6 as i32)) * ((yv6 as i32)));
            }
            unsafe {
                var xv7: c_short = w2[448];
                var yv7: c_short = p[448];
                sum = sum - (((xv7 as i32)) * ((yv7 as i32)));
            }
    var rv: i32 = round_sample((&sum) as ptr i32);
    unsafe {
        *samples = rv;
    }
}
