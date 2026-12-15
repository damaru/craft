// dump: hir
// A theorem with no body and no mode is open: the report says open and it
// fails the gate until a body or a mode is supplied (ISS-219).
theorem collatz(n: u32) -> prop;

fn main() -> i32 { return 0; }
