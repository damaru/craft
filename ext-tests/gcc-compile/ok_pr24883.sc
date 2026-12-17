// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr24883.c
// tags: portable c89
// c-note: uninitialized stl/li/lj/ci are zero-initialized. The ternary
// c-note: producing cj is sequenced as if/else; both arms read through
// c-note: stl->strs inside unsafe. (long)ss & 0xff is computed in
// c_long then narrowed to c_uchar.
struct rec_stl {
    strs: ptr ptr c_uchar
}
fn orec_str_list(count: i32) -> void {
    var stl: ptr rec_stl = null;
    var li: i32 = 0;
    var lj: i32 = 0;
    var ci: c_uchar = 0;
    var cj: c_uchar = 0;
    for (var i: i32 = 0; i < count; i += 1) {
        for (var j: i32 = i + 1; j < count; j += 1) {
            if (lj > 2) {
                unsafe {
                    var ss: ptr ptr c_uchar = (*stl).strs;
                    cj = ss[j][0];
                }
            } else {
                unsafe {
                    var ss2: ptr ptr c_uchar = (*stl).strs;
                    var lv: c_long = (ss2[j] as usize) as c_long;
                    cj = ((lv & (255 as c_long)) as c_uchar);
                }
            }
            if (((count >= 16) && (cj < ci)) || ((cj == ci) && (lj > li))) {
                unsafe {
                    var ss3: ptr ptr c_uchar = (*stl).strs;
                    ss3[j] = ss3[i];
                }
                ci = ci ^ cj;
                cj = cj ^ ci;
                ci = ci ^ cj;
            }
        }
    }
}
