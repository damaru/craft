pragma(non_exhaustive)
pub enum Kind: u8 { A = 0, B = 1 }

pub fn in_unit(k: Kind) -> i32 {
    match k {
        Kind.A => { return 1; }
        Kind.B => { return 2; }
    }
    return 0;
}
