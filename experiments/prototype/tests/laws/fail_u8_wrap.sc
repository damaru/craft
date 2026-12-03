// expect: fail add_grows
// counter: 128
// spec 4.1: x + x wraps at u8; the first failing case is 128 (256 wraps to 0).
law add_grows over u8 {
    x + x >= x
}

fn main() -> void {
}
