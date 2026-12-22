// q: Q200
// Zeroable exactly when some variant's discriminant is 0, not only the first.
enum Z: u8 { A = 1, B = 0 }
enum W: u16 { None = 0, Busy(u8), More = 3 }

fn f() -> void {
    var z: Z;
    var w: W;
}
