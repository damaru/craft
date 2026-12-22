// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr40668.c
// tags: portable c99 needs-libc gcc-ext needs-cpp
// c-note: #if resolved for sizeof(int) != 2, so TESTVALUE is
// c-note: 0x12345678, composed through a u32 const (E313).
// c-note: __builtin_memcpy becomes an extern memcpy declaration;
// c-note: __builtin_abort becomes abort. The switch becomes a
// c-note: match with the shared 0 cases combined.
extern "C" {
    fn abort() -> void;
    fn memcpy(d: ptr void, s: ptr const void, n: usize) -> ptr void;
}
const tv: u32 = 0x12345678;
const TESTVALUE: c_uint = tv as c_uint;
fn foo(x: c_uint, p: ptr void) -> void {
    var pp: ptr void = p;
    memcpy(pp, (&x) as ptr const void, 4 as usize);
}
fn bar(typ: i32, number: ptr void) -> void {
    match (typ) {
        1 => { foo(TESTVALUE, number); }
        7 | 8 | 9 => { foo(0, number); }
        default => { }
    }
}
fn main() -> i32 {
    var x: c_uint = 0;
    bar(1, (&x) as ptr void);
    if (x != TESTVALUE) {
        abort();
    }
    return 0;
}
