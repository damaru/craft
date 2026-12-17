// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr32399.c
// tags: portable c89 gcc-ext
// c-note: __SIZE_TYPE__ is usize. The (float *)... pointer p is
// c-note: computed but never used in C; kept as a computed local.
// c-note: for(i=num;i--;) is sequenced as a while testing the old
// c-note: i then decrementing before the body. All pointer
// c-note: arithmetic goes through usize casts inside unsafe.
fn f(src: ptr c_uchar, dst: ptr c_uchar, num: i32, pos: ptr c_uchar, diffuse: ptr c_uchar, hasdiffuse: i32, specular: ptr c_uchar, hasspecular: i32) -> void {
    var i: i32 = num;
    while (i != 0) {
        i -= 1;
        unsafe {
            var p: ptr f32 = ((dst as usize) + (pos as usize)) as ptr f32;
            var pdummy: ptr f32 = p;
            pdummy = p;
        }
        if (hasdiffuse != 0) {
            unsafe {
                var dst_color: ptr c_uint = ((dst as usize) + (i as usize) + (diffuse as usize)) as ptr c_uint;
                var srcp: ptr c_uint = ((src as usize) + (diffuse as usize) + (i as usize)) as ptr c_uint;
                *dst_color = *srcp;
            }
        }
        if (hasspecular != 0) {
            unsafe {
                var dst_color2: ptr c_uint = ((dst as usize) + (i as usize) + (specular as usize)) as ptr c_uint;
                var srcp2: ptr c_uint = ((src as usize) + (specular as usize) + (i as usize)) as ptr c_uint;
                *dst_color2 = *srcp2;
            }
        }
    }
}
