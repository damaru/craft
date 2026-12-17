// q: Q135
// expect: E300 line 16
// A written payload `R(P)` names the payload (SI-048, SI-050): coercing a
// Buf where `Writer(Other)` is written is E300.
requirement Writer(T: type) {
    fn value(self: ref(T)) -> i32;
}

struct Buf { n: i32 }
struct Other { m: i32 }
fn buf_value(self: ref(Buf)) -> i32 { return self.n; }
satisfy Writer(Buf) { const value = buf_value; }

fn run_all() -> i32 {
    const b: Buf = Buf { n: 1 };
    const d: dyn_ref(_, Writer(Other)) = &b;
    return 0;
}

fn main() -> i32 {
    return 0;
}
