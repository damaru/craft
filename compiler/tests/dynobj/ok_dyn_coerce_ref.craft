// q: Q54 Q135
// A shared borrow coerces to dyn_ref(a, R) at a typed let, a parameter and a
// return boundary, and an explicit `as` cast (generics.md §5).  A written
// payload that names the source payload matches (SI-050).
requirement Writer(T: type) {
    fn value(self: ref(T)) -> i32;
}

struct Buf { n: i32 }
fn buf_value(self: ref(Buf)) -> i32 { return self.n; }
satisfy Writer(Buf) { const value = buf_value; }

fn take_ref(a: lifetime, d: dyn_ref(a, Writer)) -> i32 {
    return d.value();
}

fn mk_ref(a: lifetime, b: ref(a, Buf)) -> dyn_ref(a, Writer) {
    return b;
}

// MC-4 (SI-049): a compiler-satisfied marker requirement answers the vtable
// with no operations, and a requirement assumed in the generic environment is
// formed over the abstract payload.
fn marker(a: lifetime, x: ref(a, i32)) -> dyn_ref(a, Copy) {
    return x;
}

fn assumed(T: type, a: lifetime, x: ref(a, T)) -> dyn_ref(a, Writer) where Writer(T) {
    return x;
}

fn assumed_call(T: type, a: lifetime, x: ref(a, T)) -> i32 where Writer(T) {
    const d: dyn_ref(_, Writer) = x;
    return d.value();
}

fn run_all() -> i32 {
    const b: Buf = Buf { n: 1 };
    const d: dyn_ref(_, Writer) = &b;
    const e: dyn_ref(_, Writer) = &b as dyn_ref(_, Writer);
    const w: dyn_ref(_, Writer(Buf)) = &b;
    return d.value() + e.value() + w.value() + take_ref(&b) + mk_ref(&b).value() +
           assumed_call(Buf, &b);
}

fn main() -> i32 {
    return run_all();
}
