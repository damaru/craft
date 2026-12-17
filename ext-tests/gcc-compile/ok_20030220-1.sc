// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20030220-1.c
// tags: portable c89 gcc-ext
// c-note: inline becomes plain fns; the c_long results are cast to i32
// c-note: on return.
fn fixfloor(x: c_long) -> i32 {
    if (x >= (0 as c_long)) {
        return (x >> 16) as i32;
    }
    var nx: c_long = ~x;
    var sh: c_long = nx >> 16;
    return (~sh) as i32;
}
fn fixtoi(x: c_long) -> i32 {
    var ff: i32 = fixfloor(x);
    var part: c_long = (x & (32768 as c_long)) >> 15;
    return ff + (part as i32);
}
fn foo(x: c_long, y: c_long) -> i32 {
    var pr: c_long = x * y;
    return fixtoi(pr);
}
