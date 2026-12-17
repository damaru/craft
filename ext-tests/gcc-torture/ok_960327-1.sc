// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/960327-1.c
// tags: portable c89 needs-libc
// c-note: switch becomes match on the g() value widened to i32.
// c-note: The pre-decrement in while (*--sp == '0') is sequenced
// c-note: explicitly; pointer arithmetic and dereferences are in
// c-note: unsafe. sprintf comes from cinclude stdio.h and its
// c-note: format argument is a c_char array.
use io = cinclude("stdio.h");
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn g() -> c_char {
    return '\n' as c_char;
}
fn f() -> void {
    var sarr: [14]c_char = ['a' as c_char, 'b' as c_char, 'c' as c_char, 'e' as c_char, 'd' as c_char, 'f' as c_char, 'g' as c_char, '0' as c_char, '1' as c_char, '2' as c_char, '3' as c_char, '4' as c_char, '5' as c_char, 0];
    var xstr: [2]c_char = ['X' as c_char, 0];
    var sp: ptr c_char = (&sarr[0]) as ptr c_char;
    var cur: c_char = 0;
    var dst: ptr c_char = null;
    unsafe {
        sp = sp + (12 as usize);
    }
    match (g() as i32) {
        10 => { }
        default => { }
    }
    unsafe {
        sp = sp - (1 as usize);
        cur = *sp;
        while (cur == ('0' as c_char)) {
            sp = sp - (1 as usize);
            cur = *sp;
        }
        dst = sp + (1 as usize);
    }
    io.sprintf(dst, (&xstr[0]) as ptr const c_char);
    if (sarr[(12 as usize)] != ('X' as c_char)) {
        abort();
    }
}
fn main() -> i32 {
    f();
    exit(0);
    return 0;
}
