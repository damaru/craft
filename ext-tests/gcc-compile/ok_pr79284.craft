// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr79284.c
// tags: portable c89
// c-note: The 1-bit unsigned bit-field a is rewritten as a plain
// c_uint field: it is only ever read (never assigned in the test),
// c-note: masked with & 1 on each read to keep the 1-bit values. The
// c-note: uninitialised f is zero-initialised. c[e] and b.a are read
// c-note: inside unsafe; (c[e] && ~0) is the i32 form of the predicate.
struct S {
    a: c_uint
}
var b: S = S {};
var c: [64]i32 = [0, ..];
fn foo(x: i32) -> i32 {
    unsafe {
        var e: c_char = 63 as c_char;
        var f: c_char = 0 as c_char;
        while (e != (0 as c_char)) {
            var lhs: i32 = 0;
            if (c[e as usize] != 0) {
                lhs = 1;
            }
            var bf: i32 = (((b.a) & (1 as c_uint)) as i32);
            f = (((lhs != bf)) as c_char);
            e = ((e - (1 as c_char)) as c_char);
        }
        return (f as i32);
    }
}
