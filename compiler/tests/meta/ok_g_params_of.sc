// params_of: the parameters of a generic declaration, in declaration order.
use m = include("../../std/meta.sc");

struct Pair(K: type, V: type) {
    k: K,
    v: V,
}

comptime fn params_ok() -> bool {
    const ps = m.params_of(Pair);
    return ps.len == 2 && ps[0].name == "K" && ps[1].name == "V";
}

m.static_assert(params_ok(), "params_of(Pair)");
m.static_assert(m.params_of(i32).len == 0, "params_of(i32)");

fn main() -> i32 {
    var n: usize = m.params_of(Pair).len;
    if n != 2 {
        return 1;
    }
    return 0;
}
