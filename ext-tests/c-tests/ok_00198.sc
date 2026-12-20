// source: refs/c-testsuite/tests/single-exec/00198.c
// tags: portable c89 needs-libc needs-cpp
// review: ok
// run: a=0
// run: b=1
// run: c=2
// run: e=0
// run: f=1
// run: g=2
// run: i=0
// run: j=1
// run: k=2
// c-note: the typedef anonymous enums are named h and m at item level;
// the unused variable d of enum type fred is declared uninitialized as in
// C; enum constants reach the variadic printf as i32 with as
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
enum fred { a, b, c }
enum h { e, f, g }
enum m { i, j, k }
fn main() -> i32 { unsafe {
    var r1: c_int = printf("a=%d\n", fred.a as i32);
    var r2: c_int = printf("b=%d\n", fred.b as i32);
    var r3: c_int = printf("c=%d\n", fred.c as i32);
    var d: fred;
    var r4: c_int = printf("e=%d\n", h.e as i32);
    var r5: c_int = printf("f=%d\n", h.f as i32);
    var r6: c_int = printf("g=%d\n", h.g as i32);
    var r7: c_int = printf("i=%d\n", m.i as i32);
    var r8: c_int = printf("j=%d\n", m.j as i32);
    var r9: c_int = printf("k=%d\n", m.k as i32);
    return 0;
} }