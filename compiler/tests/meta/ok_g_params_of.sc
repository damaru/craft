// xfail: std/meta.sc does not declare `params_of`; its result type `[]Param` cannot be written while the front end rejects the needed declarations, so `m.params_of` is E200
use m = include("../../std/meta.sc");

struct Pair(K: type, V: type) {
    k: K,
    v: V,
}

fn main() -> i32 {
    const n = m.params_of(Pair).len;
    return 0;
}
