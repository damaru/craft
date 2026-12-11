// dump: hir
// q: Q126
// `or` and `or else (e)` on Result(i32, u8): both rewrite to HX_MATCH over
// Ok and Err, the handler binding the error payload and returning a value.
fn r() -> Result(i32, u8) { return Result.Ok(1); }
fn f() -> i32 {
    const a: i32 = r() or 0;
    const b: i32 = r() or else (e) { 0 };
    return a + b;
}
