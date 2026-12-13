// expect: E400 line 8 col 10
// q: Q23 Q58
// The accept cases must not become a hole: the same access outside
// `unsafe` is still rejected.
struct S { x: i32 }
fn f(p: ptr(S)) -> i32 {
    var v: i32 = 0;
    v = p.x;
    return v;
}
