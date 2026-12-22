// q: Q200
// Sparse explicit values with implicit previous+1: `Wake` is 4 and `Store`
// is 0x11.
enum Mode: u8 { Idle = 0, Run = 1, Sleep = 3, Wake }
enum Op: u16 { Nop, Load = 0x10, Store, Halt = 0xFF }

fn mode(m: Mode) -> u8 { return m as u8; }
fn op(o: Op) -> u16 { return o as u16; }
