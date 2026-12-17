// q: Q54 Q135
// An owned value coerces to dyn_own(R); the object is consumed by a
// `self: own` operation and can be shared-borrowed as dyn_ref (generics.md §5).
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

fn take_own(d: dyn_own(Writer)) -> i32 {
    return d.value();
}

fn mk_own() -> dyn_own(Writer) {
    return box(Buf { n: 4 });
}

fn run_all() -> i32 {
    var d: dyn_own(Writer) = box(Buf { n: 1 });
    const x: i32 = d.bump();
    const y: i32 = d.value();
    const z: i32 = d.finish();
    const r: dyn_own(Writer) = box(Buf { n: 2 }) as dyn_own(Writer);
    return x + y + z + take_own(r) + mk_own().value();
}

fn main() -> i32 {
    return run_all();
}
