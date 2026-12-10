// dump: hir
// q: Q50
enum Mode { Idle, Run, Stop }

fn code(m: Mode) -> u8 { return m as u8; }
fn wide(m: Mode) -> i32 { return m as i32; }
