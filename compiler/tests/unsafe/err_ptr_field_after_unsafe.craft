// expect: E200 line 12 col 10
// q: Q23 Q58
// The safety context stops at the closing brace, and ISS-216 makes a raw
// pointer never auto-dereference: `(*p).x` is the accepted form inside
// `unsafe`, and `p.x` is E200 naming `(*p).x` both inside and outside.
struct S { x: i32 }
unsafe fn touch() -> void;
fn f(p: ptr(S)) -> i32 {
    var v: i32 = 0;
    unsafe { v = (*p).x; }
    { unsafe { touch(); } }
    v = p.x;
    return v;
}
