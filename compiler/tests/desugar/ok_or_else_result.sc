// dump: hir
// q: Q126 Q161
// `e or else (p) { ... }` on Result rewrites to a match over Ok and Err,
// the handler block binding the error payload.
fn h() -> Result(i32, u8) { return Result.Ok(3); }

fn f() -> i32 {
    const b: i32 = h() or else (e) { 0 };
    return b;
}
