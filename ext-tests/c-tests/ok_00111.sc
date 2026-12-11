// source: refs/c-testsuite/tests/single-exec/00111.c
// tags: portable c89
// review: ok
// c-note: mixed short/long arithmetic needs an explicit cast to c_long
fn main() -> i32 {
    var s: c_short = 1;
    var l: c_long = 1;
    s = ((s as c_long) - l) as c_short;
    return s as i32;
}
