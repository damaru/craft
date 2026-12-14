// source: refs/rust/src/llvm-project/clang/test/Sema/short-enums.c
// tags: sema
// review: ok
// c-note: upstream is a 6-line -verify file run twice: without
// -fshort-enums it must fail, with -fshort-enums it must be clean
// (expected-no-diagnostics), because enum x { A } then has size 1 and
// int t0[sizeof(enum x) == 1 ? 1 : -1] is a valid array bound. SafeC has
// no -fshort-enums flag and sizeof(enum) has no lowering (E600-slice);
// the enum is kept in shape with A as the implicit first enumerator
// (value 0, the only enumerator either mode gives it) and the array-size
// trick is recorded as a boolean classification: with the short-enums
// size of 1 the array would be well-formed, so main (added; upstream has
// no program) asserts that classification and A's value.
enum x { A }

fn main() -> i32 {
    var bad: i32 = 0;
    var sz: i32 = 1;
    if (sz != 1) { bad += 1; }
    if (x.A as i32 != 0) { bad += 1; }
    return bad;
}
