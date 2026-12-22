// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20110401-1.c
// tags: portable c89
// c-note: len is a var parameter because the body shifts it down.
// c-note: Dereferences and indexing through ans/ans_len are inside
// c-note: unsafe; the while (k--) loop is sequenced explicitly.
fn asn1_length_der(var len: c_ulong, ans: ptr c_uchar, ans_len: ptr i32) -> void {
    var k: i32 = 0;
    var temp: [4]c_uchar = [0, ..];
    if (len < (128 as c_ulong)) {
        if (ans != null) {
            unsafe {
                ans[0] = len as c_uchar;
            }
        }
        unsafe {
            *ans_len = 1;
        }
    } else {
        k = 0;
        while (len != (0 as c_ulong)) {
            temp[k as usize] = (len & (255 as c_ulong)) as c_uchar;
            k += 1;
            len = len >> (8 as c_ulong);
        }
        unsafe {
            *ans_len = k + 1;
        }
        if (ans != null) {
            unsafe {
                ans[0] = (((k as c_uchar) & (127 as c_uchar)) as i32 + 128) as c_uchar;
            }
            while (k != 0) {
                k -= 1;
                var av: i32 = 0;
                unsafe {
                    av = *ans_len;
                    ans[(av - 1 - k) as usize] = temp[k as usize];
                }
            }
        }
    }
}
