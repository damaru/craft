// M10: stdlib module type-check coverage for Annex A Q-rows.
// mode: check
// q: Q27 Q30 Q39 Q47 Q129 Q130 Q163 Q170 Q171 Q172 Q174 Q176 Q180 Q186 Q187 Q189
use s = include("../../std/str.sc");
use cell = include("../../std/cell.sc");
use map = include("../../std/map.sc");
use atom = include("../../std/atomic.sc");
use rc = include("../../std/rc.sc");
use arena = include("../../std/arena.sc");
use rw = include("../../std/rw.sc");
use math = include("../../std/math.sc");
use os = include("../../std/os.sc");

struct Boxed {
    v: i32,
}

fn borrow_field(a: lifetime, b: ref(a, Boxed)) -> ref(a, i32) {
    return &b.v;
}

fn main() -> i32 {
    const b: Boxed = Boxed { v: 42 };
    const r: &i32 = borrow_field(&b);
    const c: cell.Cell(i32) = cell.Cell.new(*r);
    const _ = c.get();
    0
}
