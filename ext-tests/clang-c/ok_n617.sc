// source: refs/rust/src/llvm-project/clang/test/C/C99/n617.c
// tags: conformance c99
// review: ok
// c-note: upstream WG14 N617 (reliable integer division): ten
// _Static_asserts that / and % truncate toward zero for 59/4 in all
// sign combinations, plus the round-up idiom. SafeC has no
// _Static_assert, so each assert becomes a runtime check in main (a
// non-zero return names the failing assert) using plain i32 locals,
// since literal casts and mixed-type arithmetic are E314/E300. The
// C function is named `test`, which is reserved in SafeC, so it is
// folded into main. main is added by that folding (upstream C has
// none).
fn main() -> i32 {
    var bad: i32 = 0;
    var a: i32 = 59;
    var b: i32 = 4;
    var nb: i32 = -4;
    var na: i32 = -59;
    if (a / b != 14) { bad += 1; }
    if (a / nb != -14) { bad += 1; }
    if (na / b != -14) { bad += 1; }
    if (na / nb != 14) { bad += 1; }
    if (a % b != 3) { bad += 1; }
    if (a % nb != 3) { bad += 1; }
    if (na % b != -3) { bad += 1; }
    if (na % nb != -3) { bad += 1; }
    if ((a + (b - 1)) / b != 15) { bad += 1; }
    if ((a + (b - 1)) % b != 2) { bad += 1; }
    return bad;
}
