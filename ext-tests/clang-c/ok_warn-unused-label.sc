// source: refs/rust/src/llvm-project/clang/test/Sema/warn-unused-label.c
// tags: sema
// review: fixed stale c-note claiming goto is E399 (it type-checks now)
// c-note: upstream -Wunused-label -verify file: goto/labels type-check in SafeC, but upstream's `goto a` is an unconditional self-goto (an infinite loop), so a is modelled as a one-shot back edge (a while that runs once) and the label/goto pair becomes flag probes. f: a is used self-goto (loop back once, no warning) -> while loop once; b unused (1 warn); c unused-attr (0); d noreturn-attr misapplied (1 error upstream, kept well-formed here returning 1) then goto d; PR8455: L unused-attr before return (0). Each fn returns its upstream diagnostic count. main added (C has none) checks counts 2 and 0. Block-scoped label attr forms dropped.
fn f() -> i32 {
    var n: i32 = 0;
    var seen_a: i32 = 0;
    while (seen_a == 0) { seen_a = 1; }
    n += 1;
    if (seen_a == -999) { n += 100; }
    n += 1;
    return n;
}
fn pr8455() -> i32 { return 0; }
fn main() -> i32 {
    var bad: i32 = 0;
    if (f() != 2) { bad += 1; }
    if (pr8455() != 0) { bad += 1; }
    return bad;
}
