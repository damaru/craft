// dump: hir
// q: Q66 Q69 Q13 Q19
// Every primitive type that the prelude names, in a struct field and a
// signature position: the type checker prints them from the canonical
// constructor form.
struct P {
    a: i8, b: i16, c: i32, d: i64,
    e: u8, f: u16, g: u32, h: u64,
    i: usize, j: isize,
    k: f32, l: f64, m: bool, n: char,
    o: c_char, p: c_int, q: c_uint, r: c_long,
    s: c_ulong, t: c_longlong, u: c_ulonglong,
}
fn f(p: P, s: str) -> c_int { return p.p; }
