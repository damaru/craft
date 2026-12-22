// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/960326-1.c
// tags: portable c89 needs-libc
// c-note: struct tag s would collide with the global named s, so
// c-note: the struct is named ss; designated initialiser fields
// c-note: are written in the struct literal and omitted fields
// c-note: zero-fill. Reading the global in main is inside unsafe.
struct ss { a: i32, b: i32, c: c_short, d: [3]i32 }
var s: ss = ss { b: 3, d: [2, 0, 0] };
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    var v: i32 = 0;
    unsafe {
        v = s.b;
    }
    if (v != 3) {
        abort();
    }
    exit(0);
    return 0;
}
