// q: Q23 Q58
// The safety context follows the braces, not the enclosing block: an
// `unsafe` block nested in an ordinary one still covers its own tokens, and
// two of them in one block do not interfere.
struct S { x: i32 }
fn f(p: ptr(S), q: ptr(S)) -> i32 {
    var v: i32 = 0;
    {
        unsafe { v = (*p).x; }
        unsafe { v = v + (*q).x; }
    }
    return v;
}
