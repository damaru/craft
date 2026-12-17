// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/BUG12.c
// tags: portable c89
// c-note: main returns long long, the C return type, so the result
// c-note: 1.1e10 is written as the product 11 * 1000000000 in
// c-note: c_longlong (the literal exceeds the i32 literal cap).
fn main() -> c_longlong {
    return (11 as c_longlong) * (1000000000 as c_longlong);
}
