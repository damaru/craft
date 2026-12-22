// q: Q106
// M4b B24: an `Index(T, K, V)` constraint used in a generic body through the
// requirement's `has` operation.
struct Ring { n: i32 }

fn ring_has(self: ref(Ring), k: i32) -> bool { return k < self.n; }
fn ring_get(self: ref(Ring), k: i32) -> i32 { return k; }
satisfy Index(Ring, i32, i32) { const has = ring_has; const get = ring_get; }
satisfy IndexSet(Ring, i32, i32) { const set = ring_set; }
fn ring_set(self: mut(Ring), k: i32, v: i32) { self.n = v; }

fn present(T: type, x: T, k: i32) -> bool where Index(T, i32, i32) {
    return x.has(k);
}

fn main() -> i32 {
    const r = Ring { n: 3 };
    const b: bool = present(Ring, r, 1);
    return 0;
}
