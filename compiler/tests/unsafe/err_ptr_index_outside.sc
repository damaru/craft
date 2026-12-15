// expect: E400 line 9 col 10
// expect: E400 line 10 col 6
// q: Q23 Q58
// ISS-216 (AC-11.y): raw-pointer indexing is the built-in rule `p[i]` =
// `*(p + i)`; outside `unsafe` it is E400, not E505 (the code for a missing
// `Index` satisfaction).
fn f(p: ptr(i32)) -> i32 {
    var v: i32 = 0;
    v = p[0];
    p[1] = 2;
    return v;
}
