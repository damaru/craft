// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20011019-1.c
// tags: portable c89 needs-libc
// c-note: the anonymous struct is named S; pointer subtraction y - x.b is
// c-note: rewritten as a byte difference via ptr-to-usize casts divided by
// c-note: sizeof(i32).
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
struct S { a: i32, b: [5]i32 }
var x: S = S { a: 0, b: [0, ..] };
var y: ptr i32 = null;

fn foo() -> isize {
    unsafe {
        var d: usize = (y as usize) - (((&x.b[0]) as ptr i32) as usize);
        return (d / sizeof(i32)) as isize;
    }
}

fn main() -> i32 {
    unsafe {
        y = (&x.b[0]) as ptr i32;
    }
    if foo() != (0 as isize) {
        abort();
    }
    exit(0);
    return 0;
}
