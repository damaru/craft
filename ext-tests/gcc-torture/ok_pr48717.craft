// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr48717.c
// tags: portable c89 needs-libc
// c-note: foo promotes its sum to i32 then casts back to c_ushort as
// c-note: the C return conversion does; var globals v and w are
// c-note: accessed inside unsafe; ~w uses the staged global value.
var v: i32 = 1;
var w: i32 = 0;
extern "C" {
    fn abort() -> void;
}
fn foo(x: c_ushort, y: c_ushort) -> c_ushort {
    return ((((x as i32) + (y as i32)) as c_ushort));
}
fn bar() -> void {
    unsafe {
        v = foo((~w) as c_ushort, w as c_ushort) as i32;
    }
}
fn main() -> i32 {
    bar();
    unsafe {
        if (v != 65535) {
            abort();
        }
    }
    return 0;
}
