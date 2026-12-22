// q: Q119
// ISS-717: item-level consts allow float aggregate fields, explicit casts of
// compile-time integer constants to float, and wide shifts on 64-bit types.
struct Pt { x: f64, y: f64 }
const P: Pt = Pt { x: 1.5, y: 2.5 };

const A: i32 = 1;
const B: f64 = A as f64;

const W: c_ulong = (1 as c_ulong) << (32 as c_ulong);

fn main() -> i32 {
    return 0;
}
