// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/subcmp-1.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// c-note: the token-pasting func/funcs/funcs1 macros are expanded by
// c-note: hand into 32 plain fns (16 operator triples, each plain and
// c-note: volatile); volatile qualifiers are dropped (they do not
// c-note: affect the _Bool results). _Bool x/y become i32 0/1 (bool
// c-note: arithmetic on x - y is not defined the C way), and the final
// c-note: _Bool return becomes an i32 0/1 return. __builtin_abort in
// c-note: the test macro becomes the extern abort. The test macro
// c-note: is expanded for all 16 triples at each (x, y) point.
extern "C" {
    fn abort() -> void;
}
fn gt_lt_lt(a: i32, b: i32) -> i32 {
    var x: i32 = if (a > b) { 1 } else { 0 };
    var y: i32 = if (a < b) { 1 } else { 0 };
    if (x - y < 0) { return 1; }
    return 0;
}
fn gt_lt_lt_volatile(a: i32, b: i32) -> i32 {
    var x: i32 = if (a > b) { 1 } else { 0 };
    var y: i32 = if (a < b) { 1 } else { 0 };
    if (x - y < 0) { return 1; }
    return 0;
}
fn gt_lt_le(a: i32, b: i32) -> i32 {
    var x: i32 = if (a > b) { 1 } else { 0 };
    var y: i32 = if (a < b) { 1 } else { 0 };
    if (x - y <= 0) { return 1; }
    return 0;
}
fn gt_lt_le_volatile(a: i32, b: i32) -> i32 {
    var x: i32 = if (a > b) { 1 } else { 0 };
    var y: i32 = if (a < b) { 1 } else { 0 };
    if (x - y <= 0) { return 1; }
    return 0;
}
fn gt_lt_gt(a: i32, b: i32) -> i32 {
    var x: i32 = if (a > b) { 1 } else { 0 };
    var y: i32 = if (a < b) { 1 } else { 0 };
    if (x - y > 0) { return 1; }
    return 0;
}
fn gt_lt_gt_volatile(a: i32, b: i32) -> i32 {
    var x: i32 = if (a > b) { 1 } else { 0 };
    var y: i32 = if (a < b) { 1 } else { 0 };
    if (x - y > 0) { return 1; }
    return 0;
}
fn gt_lt_ge(a: i32, b: i32) -> i32 {
    var x: i32 = if (a > b) { 1 } else { 0 };
    var y: i32 = if (a < b) { 1 } else { 0 };
    if (x - y >= 0) { return 1; }
    return 0;
}
fn gt_lt_ge_volatile(a: i32, b: i32) -> i32 {
    var x: i32 = if (a > b) { 1 } else { 0 };
    var y: i32 = if (a < b) { 1 } else { 0 };
    if (x - y >= 0) { return 1; }
    return 0;
}
fn ge_le_lt(a: i32, b: i32) -> i32 {
    var x: i32 = if (a >= b) { 1 } else { 0 };
    var y: i32 = if (a <= b) { 1 } else { 0 };
    if (x - y < 0) { return 1; }
    return 0;
}
fn ge_le_lt_volatile(a: i32, b: i32) -> i32 {
    var x: i32 = if (a >= b) { 1 } else { 0 };
    var y: i32 = if (a <= b) { 1 } else { 0 };
    if (x - y < 0) { return 1; }
    return 0;
}
fn ge_le_le(a: i32, b: i32) -> i32 {
    var x: i32 = if (a >= b) { 1 } else { 0 };
    var y: i32 = if (a <= b) { 1 } else { 0 };
    if (x - y <= 0) { return 1; }
    return 0;
}
fn ge_le_le_volatile(a: i32, b: i32) -> i32 {
    var x: i32 = if (a >= b) { 1 } else { 0 };
    var y: i32 = if (a <= b) { 1 } else { 0 };
    if (x - y <= 0) { return 1; }
    return 0;
}
fn ge_le_gt(a: i32, b: i32) -> i32 {
    var x: i32 = if (a >= b) { 1 } else { 0 };
    var y: i32 = if (a <= b) { 1 } else { 0 };
    if (x - y > 0) { return 1; }
    return 0;
}
fn ge_le_gt_volatile(a: i32, b: i32) -> i32 {
    var x: i32 = if (a >= b) { 1 } else { 0 };
    var y: i32 = if (a <= b) { 1 } else { 0 };
    if (x - y > 0) { return 1; }
    return 0;
}
fn ge_le_ge(a: i32, b: i32) -> i32 {
    var x: i32 = if (a >= b) { 1 } else { 0 };
    var y: i32 = if (a <= b) { 1 } else { 0 };
    if (x - y >= 0) { return 1; }
    return 0;
}
fn ge_le_ge_volatile(a: i32, b: i32) -> i32 {
    var x: i32 = if (a >= b) { 1 } else { 0 };
    var y: i32 = if (a <= b) { 1 } else { 0 };
    if (x - y >= 0) { return 1; }
    return 0;
}
fn lt_gt_lt(a: i32, b: i32) -> i32 {
    var x: i32 = if (a < b) { 1 } else { 0 };
    var y: i32 = if (a > b) { 1 } else { 0 };
    if (x - y < 0) { return 1; }
    return 0;
}
fn lt_gt_lt_volatile(a: i32, b: i32) -> i32 {
    var x: i32 = if (a < b) { 1 } else { 0 };
    var y: i32 = if (a > b) { 1 } else { 0 };
    if (x - y < 0) { return 1; }
    return 0;
}
fn lt_gt_le(a: i32, b: i32) -> i32 {
    var x: i32 = if (a < b) { 1 } else { 0 };
    var y: i32 = if (a > b) { 1 } else { 0 };
    if (x - y <= 0) { return 1; }
    return 0;
}
fn lt_gt_le_volatile(a: i32, b: i32) -> i32 {
    var x: i32 = if (a < b) { 1 } else { 0 };
    var y: i32 = if (a > b) { 1 } else { 0 };
    if (x - y <= 0) { return 1; }
    return 0;
}
fn lt_gt_gt(a: i32, b: i32) -> i32 {
    var x: i32 = if (a < b) { 1 } else { 0 };
    var y: i32 = if (a > b) { 1 } else { 0 };
    if (x - y > 0) { return 1; }
    return 0;
}
fn lt_gt_gt_volatile(a: i32, b: i32) -> i32 {
    var x: i32 = if (a < b) { 1 } else { 0 };
    var y: i32 = if (a > b) { 1 } else { 0 };
    if (x - y > 0) { return 1; }
    return 0;
}
fn lt_gt_ge(a: i32, b: i32) -> i32 {
    var x: i32 = if (a < b) { 1 } else { 0 };
    var y: i32 = if (a > b) { 1 } else { 0 };
    if (x - y >= 0) { return 1; }
    return 0;
}
fn lt_gt_ge_volatile(a: i32, b: i32) -> i32 {
    var x: i32 = if (a < b) { 1 } else { 0 };
    var y: i32 = if (a > b) { 1 } else { 0 };
    if (x - y >= 0) { return 1; }
    return 0;
}
fn le_ge_lt(a: i32, b: i32) -> i32 {
    var x: i32 = if (a <= b) { 1 } else { 0 };
    var y: i32 = if (a >= b) { 1 } else { 0 };
    if (x - y < 0) { return 1; }
    return 0;
}
fn le_ge_lt_volatile(a: i32, b: i32) -> i32 {
    var x: i32 = if (a <= b) { 1 } else { 0 };
    var y: i32 = if (a >= b) { 1 } else { 0 };
    if (x - y < 0) { return 1; }
    return 0;
}
fn le_ge_le(a: i32, b: i32) -> i32 {
    var x: i32 = if (a <= b) { 1 } else { 0 };
    var y: i32 = if (a >= b) { 1 } else { 0 };
    if (x - y <= 0) { return 1; }
    return 0;
}
fn le_ge_le_volatile(a: i32, b: i32) -> i32 {
    var x: i32 = if (a <= b) { 1 } else { 0 };
    var y: i32 = if (a >= b) { 1 } else { 0 };
    if (x - y <= 0) { return 1; }
    return 0;
}
fn le_ge_gt(a: i32, b: i32) -> i32 {
    var x: i32 = if (a <= b) { 1 } else { 0 };
    var y: i32 = if (a >= b) { 1 } else { 0 };
    if (x - y > 0) { return 1; }
    return 0;
}
fn le_ge_gt_volatile(a: i32, b: i32) -> i32 {
    var x: i32 = if (a <= b) { 1 } else { 0 };
    var y: i32 = if (a >= b) { 1 } else { 0 };
    if (x - y > 0) { return 1; }
    return 0;
}
fn le_ge_ge(a: i32, b: i32) -> i32 {
    var x: i32 = if (a <= b) { 1 } else { 0 };
    var y: i32 = if (a >= b) { 1 } else { 0 };
    if (x - y >= 0) { return 1; }
    return 0;
}
fn le_ge_ge_volatile(a: i32, b: i32) -> i32 {
    var x: i32 = if (a <= b) { 1 } else { 0 };
    var y: i32 = if (a >= b) { 1 } else { 0 };
    if (x - y >= 0) { return 1; }
    return 0;
}
fn main() -> i32 {
    for (var x: i32 = (0 - 10); x < 10; x += 1) {
        for (var y: i32 = (0 - 10); y < 10; y += 1) {
            if (gt_lt_lt(x, y) != gt_lt_lt_volatile(x, y)) { abort(); }
            if (gt_lt_le(x, y) != gt_lt_le_volatile(x, y)) { abort(); }
            if (gt_lt_gt(x, y) != gt_lt_gt_volatile(x, y)) { abort(); }
            if (gt_lt_ge(x, y) != gt_lt_ge_volatile(x, y)) { abort(); }
            if (ge_le_lt(x, y) != ge_le_lt_volatile(x, y)) { abort(); }
            if (ge_le_le(x, y) != ge_le_le_volatile(x, y)) { abort(); }
            if (ge_le_gt(x, y) != ge_le_gt_volatile(x, y)) { abort(); }
            if (ge_le_ge(x, y) != ge_le_ge_volatile(x, y)) { abort(); }
            if (lt_gt_lt(x, y) != lt_gt_lt_volatile(x, y)) { abort(); }
            if (lt_gt_le(x, y) != lt_gt_le_volatile(x, y)) { abort(); }
            if (lt_gt_gt(x, y) != lt_gt_gt_volatile(x, y)) { abort(); }
            if (lt_gt_ge(x, y) != lt_gt_ge_volatile(x, y)) { abort(); }
            if (le_ge_lt(x, y) != le_ge_lt_volatile(x, y)) { abort(); }
            if (le_ge_le(x, y) != le_ge_le_volatile(x, y)) { abort(); }
            if (le_ge_gt(x, y) != le_ge_gt_volatile(x, y)) { abort(); }
            if (le_ge_ge(x, y) != le_ge_ge_volatile(x, y)) { abort(); }
        }
    }
    return 0;
}
