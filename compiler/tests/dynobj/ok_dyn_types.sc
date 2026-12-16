// q: Q135 Q154
// The three trait-object constructors as types (generics.md §5): dyn_ref(a, R),
// dyn_mut(a, R), dyn_own(R), the bounds of dyn_own and a written payload.
requirement Writer(T: type) {
    fn flush(self: ref(T)) -> i32;
}

struct Buf { n: i32 }
fn buf_flush(self: ref(Buf)) -> i32 { return self.n; }

satisfy Writer(Buf) { const flush = buf_flush; }

struct Holder(a: lifetime) {
    r: dyn_ref(a, Writer),
    w: Held(a, dyn_mut(a, Writer)),
    m: DynOwn(a),
}

type DynOwn(a: lifetime) = dyn_own(Writer + a);
type Sent = dyn_own(Writer + Send + Sync);

fn use_ref(a: lifetime, d: dyn_ref(a, Writer)) -> i32 { return 0; }
fn use_mut(a: lifetime, d: dyn_mut(a, Writer)) -> i32 { return 0; }
fn use_own(d: dyn_own(Writer)) -> i32 { return 0; }
fn use_payload(a: lifetime, d: dyn_ref(a, Writer(Buf))) -> i32 { return 0; }

fn main() -> i32 {
    return 0;
}
