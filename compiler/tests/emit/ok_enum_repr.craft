// q: Q200
// Enum underlying types and explicit discriminants: a plain enum with `: T`
// is `typedef T' E;` with the written values (sparse values and an implicit
// previous+1 included); `as` yields the discriminant, `from_int` matches the
// discriminants and returns None outside them; `match` is a `switch` over
// the values; a payload enum with `: T` carries a `T` tag and a union of the
// payloads (the tuple payload is laid out in declaration order).
// run: enum ok
use io = cinclude("stdio.h");

enum Mode: u8 { Idle = 0, Run = 1, Sleep = 3, Wake }
enum Op: u16 { Nop, Load = 0x10, Store, Halt = 0xFF }
enum Signed: i16 { Neg = -2, Zero = 0, Pos = 7 }
enum CInt: c_int { A = 1, B = 40 }
enum Msg: u16 { Ping = 0, Pong(u8), Data = 0x100, Empty(i16, u8) }

fn mode_value(m: Mode) -> u8 { return m as u8; }
fn signed_value(s: Signed) -> i16 { return s as i16; }
fn cint_value(c: CInt) -> c_int { return c as c_int; }
fn msg_tag(m: Msg) -> u16 {
    return match m {
        Msg.Ping => 0,
        Msg.Pong(x) => 1,
        Msg.Data => 2,
        Msg.Empty(a, b) => 3,
    };
}

fn main() -> i32 {
    if mode_value(Mode.Wake) != 4 { return 1; }
    if mode_value(Mode.Sleep) != 3 { return 2; }
    if signed_value(Signed.Neg) != -2 { return 3; }
    if cint_value(CInt.B) != 40 { return 4; }
    if (Op.Halt as u16) != 0xFF { return 5; }
    if (Op.Store as u16) != 0x11 { return 6; }
    if msg_tag(Msg.Pong(9)) != 1 { return 7; }
    if msg_tag(Msg.Data) != 2 { return 8; }
    if msg_tag(Msg.Empty(-2, 7)) != 3 { return 9; }
    if (sizeof(Msg) as usize) != 6 { return 10; }
    match Mode.from_int(3 as u8) {
        Option.Some(m) => { if (m as i32) != 3 { return 11; } }
        Option.None => { return 12; }
    }
    match Mode.from_int(2 as u8) {
        Option.Some(m) => { return 13; }
        Option.None => { }
    }
    unsafe {
        io.printf("enum ok\n");
    }
    return 0;
}
