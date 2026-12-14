// source: refs/rust/src/llvm-project/clang/test/Sema/c2x-fallthrough.c
// tags: sema c23
// review: fixed match subject r -> n, the case-1 guard r != 0 -> n != 0,
// the c-note (arms keep per-case markers, not a repeated tail) and main
// c-note: upstream is -verify for the [[fallthrough]] attribute placement
// rules. SafeC has no attributes and no fall-through (match arms do not fall
// through), so the attribute statements are dropped and each case keeps its
// own body plus the per-case marker `r *= 2` that stood in for the repeated
// tail; the illegal placements (before a loop body, do-while, goto label) are
// dropped, which keeps the surrounding structure. A literal repeated tail is
// not possible here: upstream `case 3: while (1) [[fallthrough]];` loops
// forever, so the arms keep guarded replacements instead. The __has_c_attribute
// assert and the typedef error case are dropped. main is added for the run-mode
// area and checks one arm of each shape.
fn f(n: i32) -> i32 {
    var r: i32 = n;
    match (n) {
        0 => {
            r += 1;
            r *= 2;
        }
        1 => {
            if (n != 0) {
                r *= 2;
            } else {
                return 0;
            }
        }
        2 => {
            var i: i32 = 0;
            for (i = 0; i != 10; i += 1) {
            }
            r *= 2;
        }
        3 => {
            var k: i32 = 0;
            while (k < 1) {
                k += 1;
            }
            r *= 2;
        }
        4 => {
            var k: i32 = 0;
            while (k < 0) {
                k += 1;
            }
            r *= 2;
        }
        5 => {
            var k: i32 = 0;
            while (1 == 1) {
                k += 1;
                if (k >= 1) {
                    break;
                }
            }
            r *= 2;
        }
        6 => {
            var k: i32 = 0;
            while (1 == 1) {
                k += 1;
                if (k >= 1) {
                    break;
                }
            }
            r *= 2;
        }
        7 => {
            match (r) {
                0 => {
                    r *= 2;
                }
                default => {}
            }
            r *= 2;
        }
        8 => {
            r *= 2;
        }
        9 => {
            r += 1;
        }
        10 => {
        }
        default => {}
    }
    return r;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (f(0) != 2) { bad += 1; }
    if (f(1) != 2) { bad += 1; }
    if (f(2) != 4) { bad += 1; }
    if (f(9) != 10) { bad += 1; }
    if (f(10) != 10) { bad += 1; }
    return bad;
}
