// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20050826-2.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the noinline attribute is dropped; sizeof(struct rtattr)
// c-note: becomes sizeof(rtattr); the length test is done in usize.
// c-note: Pointer indexing, attr + 1 and field reads through attr
// c-note: are inside unsafe; expected-pointer expressions in main
// c-note: are built inside unsafe blocks.
extern "C" {
    fn abort() -> void;
}
struct rtattr { rta_len: c_ushort, rta_type: c_ushort }
fn inet_check_attr(r: ptr void, rta: ptr ptr rtattr) -> i32 {
    var i: i32 = 1;
    while (i <= 14) {
        var attr: ptr rtattr = null;
        unsafe {
            attr = rta[(i - 1) as usize];
            if (attr != null) {
                if ((((*attr).rta_len as usize) - sizeof(rtattr)) < (4 as usize)) {
                    return -22;
                }
                if (i != 9 && i != 8) {
                    var np: ptr rtattr = attr + 1;
                    rta[(i - 1) as usize] = np;
                }
            }
        }
        i += 1;
    }
    return 0;
}
fn main() -> i32 {
    var rt: [2]rtattr = [rtattr { rta_len: 0 as c_ushort, rta_type: 0 as c_ushort }, ..];
    var rta: [14]ptr rtattr = [null, ..];
    var i: i32 = 0;
    rt[0].rta_len = (sizeof(rtattr) + (8 as usize)) as c_ushort;
    rt[0].rta_type = 0 as c_ushort;
    rt[1] = rt[0];
    for (i = 0; i < 14; i += 1) {
        unsafe {
            rta[i as usize] = (&rt[0]) as ptr rtattr;
        }
    }
    if (inet_check_attr(null, (&rta[0]) as ptr ptr rtattr) != 0) {
        abort();
    }
    for (i = 0; i < 14; i += 1) {
        unsafe {
            var idx: usize = 0;
            if (i != 7 && i != 8) {
                idx = 1;
            }
            var ep: ptr rtattr = (&rt[idx]) as ptr rtattr;
            if (rta[i as usize] != ep) {
                abort();
            }
        }
    }
    for (i = 0; i < 14; i += 1) {
        unsafe {
            rta[i as usize] = (&rt[0]) as ptr rtattr;
        }
    }
    unsafe {
        rta[1] = null;
        rt[1].rta_len = rt[1].rta_len - (8 as c_ushort);
        rta[5] = (&rt[1]) as ptr rtattr;
    }
    if (inet_check_attr(null, (&rta[0]) as ptr ptr rtattr) != -22) {
        abort();
    }
    for (i = 0; i < 14; i += 1) {
        unsafe {
            if (i == 1) {
                if (rta[i as usize] != null) {
                    abort();
                }
            } else if (i <= 5) {
                if (rta[i as usize] != ((&rt[1]) as ptr rtattr)) {
                    abort();
                }
            } else {
                if (rta[i as usize] != ((&rt[0]) as ptr rtattr)) {
                    abort();
                }
            }
        }
    }
    return 0;
}
