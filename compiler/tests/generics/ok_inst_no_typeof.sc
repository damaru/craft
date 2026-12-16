// q: Q199
// dump: insts
// A dumped instance shows no `typeof`: the generic `twice` is constrained by
// `Inc(T)`, whose operation declares its result as `typeof(x)` (Q199 applied
// to a requirement's signature over its own parameter, as in
// ok_typeof_req_op.sc).  Instantiating the generic at `i32` and at `f64`
// records the concrete type arguments in the instance table; the dumped lines
// name `i32` and `f64` and carry no `typeof` text.  (The plan's generic
// spelling `fn add(T: type, a: T, b: T) -> typeof(a + b) where Add(T)` is
// E399 today; see err_typeof_generic_add_i32.sc and
// err_typeof_generic_add_f64.sc.)
requirement Inc(T: type) {
    fn step(x: T) -> typeof(x);
}

fn bump_i32(x: i32) -> i32 { return x + 1; }
fn bump_f64(x: f64) -> f64 { return x + 1.0; }
satisfy Inc(i32) { const step = bump_i32; }
satisfy Inc(f64) { const step = bump_f64; }

fn twice(T: type, x: T) -> T where Inc(T) {
    return Inc.step(Inc.step(x));
}

fn main() -> i32 {
    const a: i32 = twice(i32, 1);
    const b: f64 = twice(f64, 1.5);
    return a;
}
