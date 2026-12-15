// q: Q106
// M4b ISS-674: the value result of an `Index(T, K, V)` read in a generic body
// is the signature's `V`, so it coerces to the declared return type.
struct Ring { n: i32 }

fn ring_has(self: ref(Ring), k: i32) -> bool { return k < self.n; }
fn ring_get(self: ref(Ring), k: i32) -> i32 { return k; }
satisfy Index(Ring, i32, i32) { const has = ring_has; const get = ring_get; }

fn at(T: type, K: type, V: type, x: T, k: K) -> V where Index(T, K, V) {
    return x[k];
}

fn main() -> i32 {
    const r = Ring { n: 3 };
    const v: i32 = at(Ring, i32, i32, r, 1);
    return v;
}
