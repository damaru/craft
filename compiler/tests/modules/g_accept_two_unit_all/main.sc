// q: Q65 Q67 Q98 Q145 Q158
// mode: run
// exit: 58
// flags: -I std -I compiler/std -I tests/cinclude/inc -I compiler/tests/cinclude/inc
// M2g g34 acceptance: a unit with an imported macro using `embed`, `cinclude`,
// `std/target` and `static_assert`, imported by this second unit and built
// and run.  `payload.txt` is 8 bytes, `pick(42)` folds to 42 + 8 = 50, and
// the program returns 50 + 8 = 58.
use u = include("dep.sc");

fn main() -> i32 {
    return u.pick(42) + u.payload_len();
}
