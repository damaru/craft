// q: Q86
// §4.3c: None/Some/Ok/Err are in scope unqualified, in expressions and patterns.
fn none() -> Option(i32) { return None; }
fn some() -> Option(i32) { return Some(1); }
fn ok() -> Result(i32, bool) { return Ok(2); }
fn err() -> Result(i32, bool) { return Err(false); }
fn unwrap(o: Option(i32)) -> i32 { return match o { Some(x) => x, None => 0 }; }
fn result(r: Result(i32, bool)) -> i32 { return match r { Ok(x) => x, Err(_) => -1 }; }
