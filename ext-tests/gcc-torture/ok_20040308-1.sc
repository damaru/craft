// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20040308-1.c
// tags: portable c89
// c-note: the VLA member int i[n] is concretised to [4]i32 (the only
// c-note: call is foo(4)); the 1-bit field becomes a plain c_uint; the
// c-note: packed/aligned attributes are dropped because no layout or
// c-note: size is observed by this test (it only stores to i2).
struct s_t { i: [4]i32, b: c_uint, i2: i32 }
fn foo(n: i32) -> void {
    var sv: s_t = s_t { i: [0, ..], b: 0 as c_uint, i2: 0 };
    sv.i2 = 0;
}
fn main() -> i32 {
    foo(4);
    return 0;
}
