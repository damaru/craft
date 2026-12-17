// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/930719-1.c
// tags: portable c89 needs-libc
// c-note: uninitialised unsigned align is zero-initialised (main
// c-note: ignores the returned value); K&R f normalized to (i32, i32,
// c-note: i32); the null-pointer store is kept but unreachable on the
// c-note: com != 0 path, inside unsafe; switch becomes match.
extern "C" {
    fn exit(status: c_int) -> void;
}
fn f(foo: i32, barv: i32, com: i32) -> i32 {
    var align_v: c_uint = 0 as c_uint;
    if (foo != 0) {
        return 0;
    }
    while (true) {
        match (barv) {
            1 => {
                if (com != 0) {
                    return align_v as i32;
                }
                unsafe {
                    var np: ptr c_char = 0 as ptr c_char;
                    *np = 0 as c_char;
                }
            }
            default => {}
        }
    }
}
fn main() -> i32 {
    var r: i32 = f(0, 1, 1);
    exit(0);
    return 0;
}
