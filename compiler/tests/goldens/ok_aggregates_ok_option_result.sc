// dump: hir
// q: Q50
fn some() -> Option(i32) { return Option.Some(1); }
fn none() -> Option(i32) { return Option.None; }
fn ok() -> Result(i32, bool) { return Result.Ok(2); }
fn err() -> Result(i32, bool) { return Result.Err(true); }

fn pass_opt(o: Option(i32)) -> Option(i32) { return o; }
fn pass_res(r: Result(i32, bool)) -> Result(i32, bool) { return r; }
