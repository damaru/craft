// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr37382.c
// tags: portable c89
// c-note: &c borrows the var global and the cast of &ip to char*
// c-note: are inside unsafe; the copy loop steps both pointers
// c-note: inside unsafe.
var c: i32 = 0;
extern "C" {
    fn baz(p: ptr c_char) -> void;
}
fn bar() -> void {
    var a: [2]c_char = [0, ..];
    var ip: ptr i32 = null;
    var p: ptr c_char = null;
    var q: ptr c_char = null;
    var r: ptr c_char = null;
    unsafe {
        ip = (&c) as ptr i32;
        q = ip as ptr c_char;
        r = q + (2 as usize);
    }
    p = (&a[0]) as ptr c_char;
    while (q != r) {
        unsafe {
            p[0] = q[0];
            p = p + (1 as usize);
            q = q + (1 as usize);
        }
    }
    baz((&a[0]) as ptr c_char);
}
