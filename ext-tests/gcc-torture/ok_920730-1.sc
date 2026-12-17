// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/920730-1.c
// tags: portable c89 needs-cpp needs-libc
// c-note: INT_MIN/INT_MAX/UINT_MAX from limits.h are composed without
// c-note: overflow literals. The signed-to-unsigned comparisons in f2
// c-note: and f4 are done in i64 by adding 2^32 to negative values,
// c-note: which is exactly the C conversion to unsigned.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}

fn f1() -> i32 {
    var im: i32 = 0 - 2147483647 - 1;
    var b: i32 = im;
    return (b >= im) as i32;
}
fn f2() -> i32 {
    var im: i32 = 0 - 2147483647 - 1;
    var b: i32 = im + 1;
    var b64: i64 = b as i64;
    var bu: i64 = b64;
    if (bu < 0) { bu += 4294967296; }
    var bound: i64 = 2147483649;
    return (bu >= bound) as i32;
}
fn f3() -> i32 {
    var b: i32 = 2147483647;
    return (b >= 2147483647) as i32;
}
fn f4() -> i32 {
    var b: i32 = 0 - 1;
    var b64: i64 = b as i64;
    var bu: i64 = b64;
    if (bu < 0) { bu += 4294967296; }
    var bound: i64 = 4294967295;
    return (bu >= bound) as i32;
}
fn main() -> i32 {
    var allv: i32 = ((f1() & f2()) & f3()) & f4();
    if (allv != 1) { abort(); }
    exit(0);
    return 0;
}
