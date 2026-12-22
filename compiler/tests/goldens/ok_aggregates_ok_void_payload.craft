// dump: hir
// q: Q126
fn ok() -> Result(void, bool) { return Result.Ok(); }
fn err() -> Result(void, bool) { return Result.Err(true); }

enum Wrap(T: type) { Empty(T) }
fn wrap() -> Wrap(void) { return Wrap.Empty(); }
