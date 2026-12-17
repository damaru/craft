// q: Q54 Q135
// expect: E003 line 17
// expect: E003 line 21
// Through dyn_ref only `self: ref(T)` operations may be called; a `self: mut`
// operation is E003, in the dot form and the qualified form (generics.md §5).
requirement Writer(T: type) {
    fn value(self: ref(T)) -> i32;
    fn bump(self: mut(T)) -> i32;
}

struct Buf { n: i32 }
fn buf_value(self: ref(Buf)) -> i32 { return self.n; }
fn buf_bump(self: mut(Buf)) -> i32 { self.n = self.n + 1; return self.n; }
satisfy Writer(Buf) { const value = buf_value; const bump = buf_bump; }

fn dot(a: lifetime, d: dyn_ref(a, Writer)) -> i32 {
    return d.bump();
}

fn qualified(a: lifetime, d: dyn_ref(a, Writer)) -> i32 {
    return Writer.bump(d);
}

fn main() -> i32 {
    return 0;
}
