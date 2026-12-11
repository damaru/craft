// dump: hir
// q: Q126 Q169
// `e?` on Result rewrites to a two-arm match: the Ok arm yields the value,
// the Err arm re-wraps the payload with its real type (u8, not void).
fn r() -> Result(i32, u8) { return Result.Ok(1); }

fn f() -> Result(i32, u8) {
    const v: i32 = r()?;
    return Result.Ok(v + 1);
}
