// source: refs/rust/src/llvm-project/clang/test/Sema/overflow-behavior-assignment-pedantic.c
// tags: sema
// review: ok
// c-note: upstream is -verify with -fexperimental-overflow-behavior-types:
// `unsigned int __ob_wrap uwrap = 42; unsigned int ureg = uwrap;` expects
// one pedantic warning; the int/__ob_trap/cast rows expect none. SafeC has
// no __ob_wrap/__ob_trap qualifiers and no overflow-behavior types, so
// every variable lowers to its plain type (c_uint for unsigned int, i32
// for int), assignments keep their shape, and the warning has no SafeC
// form (dropped). main added (C has none; test fn is called from main).
fn test_assignment_pedantic() -> i32 {
    var bad: i32 = 0;
    var uwrap: c_uint = 42;
    var ureg: c_uint = uwrap;
    if (ureg != uwrap) { bad += 1; }
    var swrap: i32 = 42;
    var sreg: i32 = swrap;
    if (sreg != swrap) { bad += 1; }
    var utrap: c_uint = 42;
    var ureg2: c_uint = utrap;
    if (ureg2 != utrap) { bad += 1; }
    var ureg3: c_uint = uwrap;
    if (ureg3 != uwrap) { bad += 1; }
    return bad;
}

fn main() -> i32 {
    return test_assignment_pedantic();
}
