// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20020315-1.c
// tags: portable c89
// c-note: bar/baz are extern "C" declarations. The comparison results
// c-note: are cast from bool to i32/c_long with as.
extern "C" {
    fn bar(a: ptr c_char, b: ptr c_char, c: i32, d: i32) -> i32;
    fn baz(a: ptr c_char, b: ptr c_char, c: i32, d: i32) -> c_long;
}
fn sgt(a: ptr c_char, b: ptr c_char, c: i32, d: i32) -> i32 {
    return (bar(a, b, c, d) > 0) as i32;
}
fn dgt(a: ptr c_char, b: ptr c_char, c: i32, d: i32) -> c_long {
    return ((baz(a, b, c, d) > (0 as c_long)) as i32) as c_long;
}
fn sne(a: ptr c_char, b: ptr c_char, c: i32, d: i32) -> i32 {
    return (bar(a, b, c, d) != 0) as i32;
}
fn dne(a: ptr c_char, b: ptr c_char, c: i32, d: i32) -> c_long {
    return ((baz(a, b, c, d) != (0 as c_long)) as i32) as c_long;
}
fn seq(a: ptr c_char, b: ptr c_char, c: i32, d: i32) -> i32 {
    return (bar(a, b, c, d) == 0) as i32;
}
fn deq(a: ptr c_char, b: ptr c_char, c: i32, d: i32) -> c_long {
    return ((baz(a, b, c, d) == (0 as c_long)) as i32) as c_long;
}
