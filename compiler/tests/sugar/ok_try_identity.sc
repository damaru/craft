// dump: hir
// q: Q126 Q169
// `?` on a Result whose error type is the function's error type needs no
// ErrorFrom lookup (Q169): the Ok arm yields the payload and the Err arm
// re-wraps the same payload value.
fn f() -> Result(i32, bool) { return Result.Ok(1); }
fn g() -> Result(i32, bool) {
    const x: i32 = f()?;
    return Result.Ok(x);
}
