// expect: E400 line 11 col 10
// q: Q23 Q58
// The context stops at the closing brace: it does not leak to the statement
// after the block, nor out of a block that merely calls an `unsafe fn`.
struct S { x: i32 }
unsafe fn touch() -> void;
fn f(p: ptr(S)) -> i32 {
    var v: i32 = 0;
    unsafe { v = p.x; }
    { unsafe { touch(); } }
    v = p.x;
    return v;
}
