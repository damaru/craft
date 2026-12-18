// q: Q65 Q74
// flags: -I tests/cinclude/inc -I compiler/tests/cinclude/inc
// Q65: `use <name> = cinclude(...)` names the header's declarations under
// the qualifier; the header, not the compiler, supplies their C declarations.
// Q74: the translated typedef names (`my_int`, `cint_t`) and the foreign
// aggregate tag (`struct_Point`) are reachable through the qualifier.
use f = cinclude("funcs.h");
use b = cinclude("basic.h");
use t = cinclude("tags.h");

fn sum(xs: ptr(c_int), n: c_int) -> c_int {
    return unsafe { f.sum4(xs, n) };
}

fn add2(a: b.my_int, b0: b.my_int) -> b.my_int {
    return unsafe { b.add(a, b0) };
}

fn cint_fn(v: f.cint_t) -> c_int {
    return unsafe { f.cint_fn(v) };
}

fn point(p: t.struct_Point) -> t.struct_Point {
    return p;
}
