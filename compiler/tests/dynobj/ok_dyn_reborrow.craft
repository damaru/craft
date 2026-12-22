// q: Q54 Q135 Q76
// Reborrowing a trait-object place: `&d` on a dyn_ref, dyn_mut or dyn_own
// place yields dyn_ref, and `^d` on a dyn_mut place or a `var` dyn_own place
// yields dyn_mut (generics.md §5).  Send/Sync bits and the requirement are
// preserved.
requirement Writer(T: type) {
    fn value(self: ref(T)) -> i32;
    fn bump(self: mut(T)) -> i32;
}

struct Buf { n: i32 }
fn buf_value(self: ref(Buf)) -> i32 { return self.n; }
fn buf_bump(self: mut(Buf)) -> i32 { self.n = self.n + 1; return self.n; }
satisfy Writer(Buf) { const value = buf_value; const bump = buf_bump; }

fn share(a: lifetime, d: dyn_mut(a, Writer)) -> i32 {
    const r: dyn_ref(_, Writer) = &d;
    return r.value();
}

fn keep_mut(a: lifetime, d: dyn_mut(a, Writer)) -> i32 {
    var m: dyn_mut(_, Writer) = ^d;
    return m.bump();
}

fn share_own(d: dyn_own(Writer)) -> i32 {
    const r: dyn_ref(_, Writer) = &d;
    return r.value();
}

fn mut_own(var d: dyn_own(Writer)) -> i32 {
    var m: dyn_mut(_, Writer) = ^d;
    return m.bump();
}

fn run_all() -> i32 {
    var b: Buf = Buf { n: 1 };
    var d: dyn_mut(_, Writer) = ^b;
    const r: dyn_ref(_, Writer) = &d;
    const rv: i32 = r.value();
    var o: dyn_own(Writer) = box(Buf { n: 2 });
    var m: dyn_mut(_, Writer) = ^o;
    const mv: i32 = m.bump();
    const sv: i32 = share(d) + keep_mut(d);
    return rv + sv + share_own(box(Buf { n: 3 })) + mut_own(o) + mv;
}

fn main() -> i32 {
    return run_all();
}
