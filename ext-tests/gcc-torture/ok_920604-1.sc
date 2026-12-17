// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/920604-1.c
// tags: portable c99 needs-libc
// c-note: K&R mod parameters normalized. mod is renamed modx because the
// c-note: name shadows a prelude/intrinsic name in SafeC.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}

fn modx(a: c_longlong, b: c_longlong) -> c_longlong {
    return a % b;
}
fn main() -> i32 {
    var r: c_longlong = modx(1, 2);
    exit(0);
    return 0;
}
