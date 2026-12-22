// q: Q54 Q135
// Operation dispatch through a trait object: `d.m()` on dyn_ref, dyn_mut and
// dyn_own receivers, and the qualified operation call `R.op(d)` (generics.md
// §5, rules.md H.6).
requirement Writer(T: type) {
    fn value(self: ref(T)) -> i32;
    fn bump(self: mut(T)) -> i32;
    fn finish(self: own(T)) -> i32;
}

struct Buf { n: i32 }
fn buf_value(self: ref(Buf)) -> i32 { return self.n; }
fn buf_bump(self: mut(Buf)) -> i32 { self.n = self.n + 1; return self.n; }
fn buf_finish(self: own(Buf)) -> i32 { return self.n; }
satisfy Writer(Buf) {
    const value = buf_value;
    const bump = buf_bump;
    const finish = buf_finish;
}

fn on_ref(a: lifetime, d: dyn_ref(a, Writer)) -> i32 {
    return d.value();
}

fn on_mut(a: lifetime, d: dyn_mut(a, Writer)) -> i32 {
    const x: i32 = d.value();
    const y: i32 = d.bump();
    return x + y;
}

fn on_own(var d: dyn_own(Writer)) -> i32 {
    const x: i32 = d.value();
    const y: i32 = d.bump();
    const z: i32 = d.finish();
    return x + y + z;
}

fn qualified(a: lifetime, d: dyn_mut(a, Writer)) -> i32 {
    const x: i32 = Writer.value(d);
    const y: i32 = Writer.bump(d);
    return x + y;
}

fn run_all() -> i32 {
    var b: Buf = Buf { n: 1 };
    const r: dyn_ref(_, Writer) = &b;
    const rv: i32 = on_ref(r);
    var m: dyn_mut(_, Writer) = ^b;
    const o: dyn_own(Writer) = box(Buf { n: 8 });
    const mv: i32 = on_mut(m);
    const qv: i32 = qualified(m);
    return rv + mv + on_own(o) + qv;
}

fn main() -> i32 {
    return run_all();
}
