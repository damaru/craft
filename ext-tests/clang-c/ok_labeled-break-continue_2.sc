// source: refs/rust/src/llvm-project/clang/test/Sema/labeled-break-continue.c
// flags: --lint unreachable_code=allow
// tags: sema c23 c2y
// review: ok
// c-note: upstream is -verify for C23 named loops: valid break/continue of an
// enclosing loop label (f1, f8) plus expected-errors for labels that do not
// name an enclosing loop/switch, for break/continue of a statement-expression
// or for-init label, and for continue of a switch label. An ok_ file must be
// well formed: only the valid shapes are kept (f1's labelled while/for/do-
// while/switch and f8's labelled while). The error shapes (f2-f7, the
// statement-expression labels in f6, the block-scope breaks in f5) are
// dropped. `true` in a while condition is unlowered in SafeC, so conditions
// use 1==1 and for(;;) becomes a bounded for (for(;;) lowers an undeclared
// `true`). f6's structure (break/continue outside any loop) cannot be kept
// well-formed. main is added (the C test has none); the match arm ends like
// the C break. 'continue' after 'break' in the same arm is unreachable but
// keeps the f1 shape and is accepted by the checker.
fn f1() -> i32 {
    var n: i32 = 0;
    l1: while (1 == 1) { n += 1; break l1; continue l1; }
    l2: for (var i: i32 = 0; i < 1; i += 1) { n += 1; break l2; continue l2; }
    l3: while (1 == 1) { n += 1; break l3; continue l3; }
    l4: match (1) { 1 => { n += 1; } default => { n += 100; } }
    return n;
}
fn f8() -> i32 {
    var n: i32 = 0;
    l1: while (1 == 1) { n += 1; break l1; }
    l2: while (1 == 1) { n += 1; break l2; }
    return n;
}
fn main() -> i32 { return f1() + f8() - 6; }
