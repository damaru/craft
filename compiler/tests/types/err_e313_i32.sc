// expect: E313 line 6
// q: Q83
// 0xFFFF_FFFF fits u32 but not i32; a literal is an error in the wrong type,
// never a wrapped value.
fn f() -> i32 {
    var x: i32 = 0xFFFF_FFFF;
    return x;
}
