// mode: run
// q: Q178
// uses_param: a pure syntax query over the field types of a generic
// declaration; a phantom parameter is not mentioned and is false.
use m = include("../../std/meta.sc");

struct Slot(K: type) {
    r: ref(_, K),
    n: i32,
}

comptime fn uses_ok() -> bool {
    const ps = m.params_of(Slot);
    const fs = m.fields_of(Slot);
    const U0: type = fs[0].ty;
    const U1: type = fs[1].ty;

    return m.uses_param(U0, ps[0]) && !m.uses_param(U1, ps[0]);
}

m.static_assert(uses_ok(), "uses_param");

fn main() -> i32 {
    return 0;
}
