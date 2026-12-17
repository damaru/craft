// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr32349.c
// tags: portable c89
// c-note: x1/x2/x3 are defined var globals (TI-43); *x3 and the
// c-note: *p1++ / *p2++ post-increments are sequenced inside
// c-note: unsafe. -fmodulo-sched dg option dropped (scheduling
// c-note: only). foo returns its long n truncated to i32 as the
// c-note: declared C int return does.
var x1: ptr c_long = null;
var x2: ptr c_long = null;
var x3: ptr c_long = null;
fn foo() -> i32 {
    var p1: ptr c_long = null;
    var p2: ptr c_long = null;
    var m: c_long = 0;
    var n: c_long = 0;
    var i: c_long = 0;
    unsafe {
        p1 = x1;
        p2 = x2;
        i = *x3;
    }
    n = 0;
    while (i > (0 as c_long)) {
        unsafe {
            m = *p1;
            p1 = p1 + (1 as usize);
            var t2: c_long = *p2;
            p2 = p2 + (1 as usize);
            m = m ^ t2;
        }
        m = (m & (0x55555555 as c_long)) + ((m >> (1 as c_long)) & (0x55555555 as c_long));
        m = (m & (0x33333333 as c_long)) + ((m >> (2 as c_long)) & (0x33333333 as c_long));
        m = (m + (m >> (4 as c_long))) & (0x0f0f0f0f as c_long);
        m = m + (m >> (8 as c_long));
        n += m;
        i -= 1;
    }
    return n as i32;
}
