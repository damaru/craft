fn main() -> void {
    var a: u32 = 12;
    var s: i64 = 1;
    const k: u8 = 3;
    a &= 10;
    a |= 1;
    a ^= 5;
    a <<= 2;
    a >>= k;
    s <<= a;
    while a < 100 {
        a += 1;
        if a > 50 {
            break;
        }
        continue;
    }
}
