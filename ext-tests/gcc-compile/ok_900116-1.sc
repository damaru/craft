// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/900116-1.c
// tags: portable c89
// c-note: The struct definition gets its terminating semicolon form
// c-note: in SafeC syntax. Falling off the end becomes return 0. The
// c-note: struct copy and the stores through p/q are inside unsafe.
struct st {
    a: c_char,
    b: c_char,
    c: c_char,
    d: c_char
}
fn zloop(s: ptr st, p: ptr i32, q: ptr i32) -> i32 {
    for (var i: i32 = 0; i < 100; i += 1) {
        var ss: st = st { a: 0, b: 0, c: 0, d: 0 };
        unsafe {
            ss = s[i as usize];
            p[i as usize] = ss.c as i32;
            q[i as usize] = ss.b as i32;
        }
    }
    return 0;
}
