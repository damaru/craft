// expect: E300 line 7 col 28
// q: Q202
// `store` requires the lane value as its third argument; a vector of another
// lane type is a coercion error at that argument.
fn f(a: vec(f32, 4), b: vec(i32, 4), i: i32) -> void {
    var buf: [8]f32 = [..];
    a.store(^buf[0..4], i, b);
}
