// q: Q23 Q58
// §12.2: the body of an `unsafe fn` is checked like any other code, so an
// operation in it is written in its own `unsafe` block, and calling the
// function needs one too.
struct S { x: i32 }
unsafe fn get(p: ptr(S)) -> i32 {
    return unsafe { (*p).x };
}
fn f(p: ptr(S)) -> i32 {
    return unsafe { get(p) };
}
