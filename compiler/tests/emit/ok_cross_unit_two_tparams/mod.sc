// Imported unit for ok_cross_unit_two_tparams: a generic function with two
// independent type parameters whose signature and body distinguish T from W.
pub struct BoxA { pub a: i32 }
pub struct BoxW { pub w: i32 }

pub fn pick_second(T: type, W: type, x: T, y: W, pick_y: bool) -> W where Copy(T), Copy(W) {
    return y;
}

pub fn first_of(T: type, W: type, x: T, y: W) -> T where Copy(T), Copy(W) {
    return x;
}
