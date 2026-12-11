// q: Q126
// A differing error type converts through the prelude ErrorFrom
// requirement satisfied by a local item (spec/errors.md §2.2).
struct AppErr { code: i32 }
satisfy ErrorFrom(AppErr, u8) {
    const from_err = (e: u8) -> AppErr => AppErr { code: e as i32 };
}
fn h() -> Result(i32, u8) { return Result.Ok(2); }
fn g() -> Result(i32, AppErr) {
    const x: i32 = h()?;
    return Result.Ok(x);
}
