// expect: E300 line 12 col 14
// expect: E300 line 13 col 18
// expect: E300 line 14 col 15
// q: Q23 Q58
// ISS-216 (§7.3, AC-11.y): pointer arithmetic, including `p[i]`, requires a
// pointee type of known size: `ptr(void)` and a pointer to a function type
// are E300.
fn f(p: ptr(void), g: ptr((i32) -> i32)) -> i32 {
    var q: ptr((i32) -> i32) = g;
    var v: i32 = 0;
    unsafe {
        v = p[0] as i32;
        v = v + g[0] as i32;
        q = q + 1;
    }
    return v;
}
