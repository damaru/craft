// expect: E200 line 9 col 10
// q: Q23 Q58
// The accept cases must not become a hole: the same access outside
// `unsafe` is still rejected.  ISS-216: `p.x` on a raw pointer is E200,
// naming the explicit `(*p).x`, inside and outside `unsafe`.
struct S { x: i32 }
fn f(p: ptr(S)) -> i32 {
    var v: i32 = 0;
    v = p.x;
    return v;
}
