// mode: run
// exit: 0
// LE-C5: a field of a struct may name an ADT of another unit, and that type is
// not in this unit's aggregate list, so the by-value dependency vector cannot
// be sized from `max` (this unit's aggregate count).  `struct S` here has two
// foreign fields (u.U and u.V) while the unit has one aggregate (S), so the
// vector was one 16-byte entry short and the second entry was written past it.
// The generated C is the same either way -- the overflow lands on arena
// scratch -- so this fixture pins the shape and that the two-unit build runs,
// not the overflow; the bound is proved by the visit count.
use u = include("util.sc");

struct S {
    a: u.U,
    b: u.V,
}

fn main() -> i32 {
    var s: S;
    s.a = u.U { x: 3 };
    s.b = u.V { y: 4 };
    return s.a.x + s.b.y - 7;
}
