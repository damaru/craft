// q: Q200
// SafeC side of the C-ABI enum boundary (tests/build/enum_cabi/cabi.c is the
// C side).  The two sides declare the same underlying types, values and
// payload-enum layout; sizes, discriminants and payload fields must agree
// across calls in both directions.
enum Mode: u8 { Idle = 0, Run = 1, Sleep = 3, Wake }
enum Op: u16 { Nop, Load = 0x10, Store, Halt = 0xFF }
enum Signed: i16 { Neg = -2, Zero = 0, Pos = 7 }
enum CInt: c_int { A = 1, B = 40 }
enum Msg: u16 { Ping = 0, Pong(u8), Data = 0x100, Empty(i16, u8) }

extern "C" {
    fn cabi_mode_roundtrip(m: Mode) -> Mode;
    fn cabi_op_roundtrip(o: Op) -> Op;
    fn cabi_signed_roundtrip(s: Signed) -> Signed;
    fn cabi_cint_roundtrip(c: CInt) -> CInt;
    fn cabi_msg_pong(m: Msg) -> Msg;
    fn cabi_msg_values() -> Msg;
    fn cabi_msg_empty(m: Msg) -> i32;
    fn cabi_check_size(tag: u32, sz: usize) -> c_int;
}

pub extern "C" fn scabi_mode(m: Mode) -> Mode { return m; }
pub extern "C" fn scabi_mode_value(m: Mode) -> u8 { return m as u8; }
pub extern "C" fn scabi_op(o: Op) -> Op { return o; }
pub extern "C" fn scabi_msg_tag(m: Msg) -> u16 {
    return match m {
        Msg.Ping => 0,
        Msg.Pong(x) => 1,
        Msg.Data => 2,
        Msg.Empty(a, b) => 3,
    };
}
pub extern "C" fn scabi_msg_pong_value(x: u8) -> i32 {
    const m: Msg = Msg.Pong(x);
    return match m {
        Msg.Pong(v) => v as i32,
        _ => -1,
    };
}
pub extern "C" fn scabi_msg_empty_sum(m: Msg) -> i32 {
    return match m {
        Msg.Empty(a, b) => (a as i32) * 100 + (b as i32),
        _ => -1,
    };
}
pub extern "C" fn scabi_sizes() -> u32 {
    var bits: u32 = 0;
    if (sizeof(Mode) as usize) == 1 { bits = bits | 1; }
    if (sizeof(Op) as usize) == 2 { bits = bits | 2; }
    if (sizeof(Signed) as usize) == 2 { bits = bits | 4; }
    if (sizeof(CInt) as usize) == 4 { bits = bits | 8; }
    if (sizeof(Msg) as usize) == 6 { bits = bits | 16; }
    return bits;
}
