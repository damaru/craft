// q: Q200
// A payload enum with `: u16`; the written tags are discriminants and the
// implicit ones continue from the previous value.
enum Msg: u16 { Ping = 0, Pong(u8), Data = 0x100, Empty }

fn ping() -> Msg { return Msg.Ping; }
fn pong(x: u8) -> Msg { return Msg.Pong(x); }
fn data() -> Msg { return Msg.Data; }
fn empty() -> Msg { return Msg.Empty; }
