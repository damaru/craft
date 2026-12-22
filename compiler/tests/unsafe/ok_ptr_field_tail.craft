// q: Q23 Q58
// The same access in tail position: `unsafe { ... }` is an expression there.
struct S { x: i32 }
fn f(p: ptr(S)) -> i32 {
    return unsafe { (*p).x };
}
