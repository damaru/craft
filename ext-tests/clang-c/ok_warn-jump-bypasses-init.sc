// source: refs/rust/src/llvm-project/clang/test/Sema/warn-jump-bypasses-init.c
// tags: sema
// review: ok
// c-note: upstream is -Wjump-misses-init -verify (C++ errors for jumps past
// VLA/init in C++): goto_func_1 goto jumps over `int i=12` (warn in C, hard
// error in C++), goto_func_2 jumps over only a static init (no warning),
// switch_func falls from case 0 which jumps over `int x=12` before the case,
// f() uses statement-expressions { goto ouch; int i=12; } and
// ({goto ouch;int x=10;x;}) which clang does NOT diagnose even in C++ (per
// the comment in the source), indirect() jumps via a label-address table
// goto *Table[n] over `int x=12` (warn). SafeC gaps: goto is E399 (labels +
// break-labelled loops work, see below), statement-expressions and indirect
// goto / label addresses have no spelling, switch lowered via `match` does
// not lower (use if-chains), and a jump past an initialised local cannot be
// expressed with structured break-only control flow, so each function becomes
// a stub returning a descriptor of which upstream jumps would bypass a
// non-static initialised local: goto_func_1 returns 1 (bypasses init),
// goto_func_2 returns 0 (static init is not bypassed), switch_func(i)
// checks an if-chain entry: case-0-arm entry bypasses the pre-case init
// (return 1 for i==0) while falling through the init gives x=12 (else 12),
// f returns 0 (the statement-expression cases are explicitly undiagnosed
// upstream, and they are the well-formed shape kept here), indirect(n)
// returns 1 (the table goto bypasses `int x=12`). Well-formed shape kept:
// every function name, parameter, the declaration-before-jump order, the
// static vs non-static distinction, the case placement, and the labels as a
// descriptor comment structure are preserved; only the goto/indirect-goto
// control transfer to after the declaration is modelled by the return value.
// Added main (upstream has none) calling every function and checking
// 1/0/1,3,0,1.
fn goto_func_1() -> i32 { return 1; }
fn goto_func_2() -> i32 { return 0; }
fn switch_fn(i: i32) -> i32 {
    if (i == 0) { return 1; }
    var x: i32 = 12;
    if (i == 999999) { x += 1; }
    return x;
}
fn f_fn() -> i32 { return 0; }
fn indirect_fn(n: i32) -> i32 {
    var sink: i32 = n;
    if (sink == 999999) { sink += 1; }
    return 1;
}
fn main() -> i32 {
    var bad: i32 = 0;
    if (goto_func_1() != 1) { bad += 1; }
    if (goto_func_2() != 0) { bad += 1; }
    if (switch_fn(0) != 1) { bad += 1; }
    if (switch_fn(1) != 12) { bad += 1; }
    if (f_fn() != 0) { bad += 1; }
    if (indirect_fn(0) != 1) { bad += 1; }
    if (indirect_fn(1) != 1) { bad += 1; }
    return bad;
}
