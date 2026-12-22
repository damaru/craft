// q: Q54 Q135
// expect: E300 line 18
// expect: E300 line 19
// A shared borrow never coerces to dyn_mut (Q27, Q54; generics.md §5): E300.
requirement Writer(T: type) {
    fn value(self: ref(T)) -> i32;
}

struct Buf { n: i32 }
fn buf_value(self: ref(Buf)) -> i32 { return self.n; }
satisfy Writer(Buf) { const value = buf_value; }

fn take_mut(a: lifetime, d: dyn_mut(a, Writer)) -> i32 {
    return 0;
}

fn run_all(a: lifetime, b: ref(a, Buf)) -> i32 {
    const d: dyn_mut(a, Writer) = b;
    return take_mut(b) + 0;
}

fn main() -> i32 {
    return 0;
}
