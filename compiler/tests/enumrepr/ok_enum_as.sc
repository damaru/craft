// q: Q200
enum Mode: u8 { Idle = 0, Run = 1, Sleep = 3 }

fn narrow(m: Mode) -> u8 { return m as u8; }
fn wide(m: Mode) -> i32 { return m as i32; }
fn c(m: Mode) -> c_int { return m as c_int; }
