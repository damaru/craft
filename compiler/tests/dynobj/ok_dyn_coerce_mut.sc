// q: Q54 Q135
// An exclusive borrow coerces to dyn_mut(a, R) and the mode allows the
// `self: ref` and `self: mut` operations (generics.md §5, Q54).
requirement Writer(T: type) {
    fn value(self: ref(T)) -> i32;
    fn bump(self: mut(T)) -> i32;
}

struct Buf { n: i32 }
fn buf_value(self: ref(Buf)) -> i32 { return self.n; }
fn buf_bump(self: mut(Buf)) -> i32 { self.n = self.n + 1; return self.n; }
satisfy Writer(Buf) { const value = buf_value; const bump = buf_bump; }

fn take_mut(a: lifetime, d: dyn_mut(a, Writer)) -> i32 {
    return d.bump();
}

fn mk_mut(a: lifetime, b: mut(a, Buf)) -> dyn_mut(a, Writer) {
    return b;
}

fn run_all() -> i32 {
    var b: Buf = Buf { n: 2 };
    var d: dyn_mut(_, Writer) = ^b;
    const x: i32 = d.bump();
    const y: i32 = d.value();
    const t: i32 = take_mut(d);
    const k: i32 = mk_mut(^b).bump();
    const e: dyn_mut(_, Writer) = ^b as dyn_mut(_, Writer);
    return x + y + t + k + e.bump();
}

fn main() -> i32 {
    return run_all();
}
