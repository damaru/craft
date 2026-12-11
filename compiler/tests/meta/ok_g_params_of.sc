use m = include("../../std/meta.sc");

struct Pair(K: type, V: type) {
    k: K,
    v: V,
}

fn main() -> i32 {
    const n = m.params_of(Pair).len;
    return 0;
}
