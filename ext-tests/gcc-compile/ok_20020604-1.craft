// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20020604-1.c
// tags: portable c89
// c-note: the anonymous union is named and moved to file scope; the
// c-note: do{}while(0) bodies are unwrapped (they run once); the nested
// c-note: ternary is sequenced with if/else. 0x3f7f0000 is composed in
// c_ulong (E313) as 16255 * 65536. Hex case labels are folded to decimal.
union foo_u {
    r: f32,
    i: c_uint,
}
fn foo(n: c_uint, x: i32, y: i32, z: ptr c_uchar) -> void {
    var a: i32 = 0;
    var b: i32 = 0;
    var c: [2048][4]f32 = [[0.0, 0.0, 0.0, 0.0], ..];
    match (x) {
        6406 => { a = 0 - 1; b = 0 - 1; }
        6410 => { a = 0 - 1; b = 0 - 1; }
        32841 => { a = 0 - 1; b = 0 - 1; }
        6407 => { a = 1; b = 2; }
        default => { return; }
    }
    if (a >= 0) {
        var d: ptr c_uchar = z;
        for (var i: c_uint = 0; i < n; i += 1) {
            var e: foo_u = foo_u { r: 0.0 };
            unsafe {
                e.r = c[i as usize][1];
            }
            var ei: c_uint = 0;
            unsafe {
                ei = e.i;
            }
            var thr64: u64 = 16255;
            thr64 = thr64 * 65536;
            var thr: c_uint = thr64 as c_uint;
            var outv: c_uchar = 0;
            if (ei >= thr) {
                if ((ei as i32) < 0) {
                    outv = 0;
                } else {
                    outv = 255;
                }
            } else {
                var er: f32 = 0.0;
                unsafe {
                    er = e.r;
                }
                er = (er * ((255.0 as f32) / (256.0 as f32))) + (32768.0 as f32);
                unsafe {
                    e.r = er;
                    ei = e.i;
                }
                outv = ei as c_uchar;
            }
            unsafe {
                d[a] = outv;
            }
            unsafe {
                d = d + y;
            }
        }
    }
    if (b >= 0) {
        var d: ptr c_uchar = z;
        for (var i: c_uint = 0; i < n; i += 1) {
            var e: foo_u = foo_u { r: 0.0 };
            unsafe {
                e.r = c[i as usize][2];
            }
            var ei: c_uint = 0;
            unsafe {
                ei = e.i;
            }
            var thr64: u64 = 16255;
            thr64 = thr64 * 65536;
            var thr: c_uint = thr64 as c_uint;
            var outv: c_uchar = 0;
            if (ei >= thr) {
                if ((ei as i32) < 0) {
                    outv = 0;
                } else {
                    outv = 255;
                }
            } else {
                var er: f32 = 0.0;
                unsafe {
                    er = e.r;
                }
                er = (er * ((255.0 as f32) / (256.0 as f32))) + (32768.0 as f32);
                unsafe {
                    e.r = er;
                    ei = e.i;
                }
                outv = ei as c_uchar;
            }
            unsafe {
                d[a] = outv;
            }
            unsafe {
                d = d + y;
            }
        }
    }
}
