// q: Q54 Q135
// expect: E003 line 16
// Through dyn_own a `self: mut(T)` operation needs a `var` binding; on a
// non-var binding it is E003 (generics.md §5).
requirement Writer(T: type) {
    fn value(self: ref(T)) -> i32;
    fn bump(self: mut(T)) -> i32;
}

struct Buf { n: i32 }
fn buf_value(self: ref(Buf)) -> i32 { return self.n; }
fn buf_bump(self: mut(Buf)) -> i32 { self.n = self.n + 1; return self.n; }
satisfy Writer(Buf) { const value = buf_value; const bump = buf_bump; }

fn consume(d: dyn_own(Writer)) -> i32 {
    return d.bump();
}

fn main() -> i32 {
    return 0;
}
