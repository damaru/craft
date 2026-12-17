// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr77718.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__((aligned(8))) is dropped (alignment
// c-note: is not observed; memcmp only reads the contents);
// c-note: __builtin_memcmp maps to an extern "C" memcmp (not in
// c-note: c99.sc) and __builtin_memset to cs.memset; the string
// c-note: literals become local c_char arrays so they can be
// c-note: passed as ptr const void; ^ on bool is materialised
// c-note: as 0/1 first.
use cs = cinclude("string.h");
extern "C" {
    fn abort() -> void;
    fn memcmp(a: ptr const void, b: ptr const void, n: usize) -> c_int;
}
var a: [64]c_char = [0, ..];
fn foo() -> i32 {
    unsafe {
        var lit: [7]c_char = [('b' as c_char), ('b' as c_char), ('b' as c_char), ('b' as c_char), ('b' as c_char), ('b' as c_char), 0];
        var r: c_int = memcmp((&lit[0]) as ptr const void, (&a[0]) as ptr const void, (6 as usize));
        return (r as i32);
    }
}
fn bar() -> i32 {
    unsafe {
        var lit: [7]c_char = [('b' as c_char), ('b' as c_char), ('b' as c_char), ('b' as c_char), ('b' as c_char), ('b' as c_char), 0];
        var r: c_int = memcmp((&a[0]) as ptr const void, (&lit[0]) as ptr const void, (6 as usize));
        return (r as i32);
    }
}
fn main() -> i32 {
    unsafe {
        var ms: ptr void = cs.memset((&a[0]) as ptr void, (97 as c_int), sizeof([64]c_char));
        var x1: i32 = if (foo() < 0) { 1 } else { 0 };
        var y1: i32 = if (('a' as i32) > ('b' as i32)) { 1 } else { 0 };
        var x2: i32 = if (bar() < 0) { 1 } else { 0 };
        var y2: i32 = if (('a' as i32) < ('b' as i32)) { 1 } else { 0 };
        if (((x1 ^ y1) != 0) || ((x2 ^ y2) != 0)) {
            abort();
        }
        return 0;
    }
}
