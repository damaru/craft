// source: refs/rust/src/llvm-project/clang/test/C/drs/dr411.c
// tags: dr c89 c99 c11 c17 c2x
// review: ok
// c-note: upstream is expected-no-diagnostics with #if branches on
// -DC89/-DC99/-DC11/-DC17/-DC2X asserting __STDC_VERSION__ values
// (absent in C89). SafeC has no __STDC_VERSION__ macro and no #if, so
// the version values are kept as i32 consts (the C99..C2X branch taken
// as constants) and checked for distinctness/order; the C89-absent
// branch is recorded here (0 sentinel) because a macro-absence test has
// no SafeC spelling. main added (C has none).
const V_C89: i32 = 0;
const V_C99: i32 = 199901;
const V_C11: i32 = 201112;
const V_C17: i32 = 201710;
const V_C2X: i32 = 202311;

fn main() -> i32 {
    var bad: i32 = 0;
    if (V_C99 != 199901) { bad += 1; }
    if (V_C11 != 201112) { bad += 1; }
    if (V_C17 != 201710) { bad += 1; }
    if (V_C2X != 202311) { bad += 1; }
    if (V_C99 >= V_C11) { bad += 1; }
    if (V_C11 >= V_C17) { bad += 1; }
    if (V_C17 >= V_C2X) { bad += 1; }
    return bad;
}
