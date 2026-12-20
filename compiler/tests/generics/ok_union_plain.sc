// mode: run
// exit: 6
// q: Q136
// ISS-682: a generic union's type parameter is `Plain`, checked at the
// definition; the union is instantiable at every `Plain` type and the
// instantiation is guaranteed well-formed with no instantiation-time field
// check.
union Small(T: type) where Plain(T) {
    val: T,
    bytes: [8]u8,
}

struct Pair { a: i32, b: f64 }

fn get(u: Small(f64)) -> f64 {
    return unsafe { u.val };
}

fn main() -> i32 {
    const a: Small(i32) = Small(i32) { val: 3 };
    const b: Small(f64) = Small(f64) { val: 2.5 };
    const c: Small(Pair) = Small(Pair) { val: Pair { a: 1, b: 0.5 } };
    const r: f64 = get(b);
    const p: Pair = unsafe { c.val };
    return unsafe { a.val } + p.a + (r as i32);
}
