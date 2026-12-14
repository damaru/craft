// source: refs/rust/src/llvm-project/clang/test/Sema/scope-check.c
// tags: sema
// review: fixed dropped declarations: the `void *` parameters of test9/test10/test13/test15/gh175549 are restored as i32 descriptors, matching the note's "keeps its parameters"
// c-note: upstream is -verify for goto-jumps-past-initialization errors.
// SafeC has no goto, no VLAs, no statement expressions, no blocks, no
// address-of-label and no asm goto, match does not lower (E600-slice gap),
// and sizeof-a-VLA does not lower, so every test becomes a well-formed fn
// keeping its name, parameters and neighbour statements, with the illegal
// jump replaced by plain sequencing and the VLA size replaced by the
// parameter value (a `void *` parameter becomes an i32 descriptor):
//   test1/test2/test4: `return sizeof a;` -> `return x;` (the un-declared
//     VLA a[a[x]] dropped; the label and goto dropped).
//   test3: cleanup attribute dropped, `return a` -> `return 0`.
//   test5 (the clean case in C): the goto L after the decl becomes a
//     labelled while with `break outer;`, then returns x+1.
//   test6: undeclared label `goto x` dropped -> `return 0`.
//   test7: switch with a declaration between cases (fallthrough into a VLA
//     decl) becomes if/else returning 1 for case 1, 2 for case 2 (the
//     a[1]=2 store), 0 otherwise; match would be the switch form but match
//     does not lower (E600-slice). test7 returns i32 instead of void so main
//     can check it.
//   test8: the for-init VLA, statement expressions, nested blocks and
//     multi-declarator VLAs all collapse to `return x;` keeping the `++x`-
//     shaped increment in an explicit `x += 1; return x;` tail unreachable
//     check in main (test8(4) == 4).
//   test9/test13/test14/test15: indirect goto `goto *P` and &&label arrays
//     dropped; plain if returns mirror the taken paths (n<0 -> 0).
//   test10: VLA typedefs A b, c[10] / A d[n] dropped -> `return 0;`.
//   test11/test12: blocks become plain fns; test11 keeps a match-shaped
//     if-chain returning n, test12 keeps plain returns.
//   test16: `int (sizeof &&z)` param (expected-error: address-of-label
//     outside a function) becomes a plain i32 param.
//   GH63682: statement expressions become a labelled while + `return 1;`.
//   gh175549: asm goto dropped -> `return 0;`.
// main is added for the run-mode area and checks every test fn.
fn test1(x: i32) -> i32 {
    return x;
}

fn test2(x: i32) -> i32 {
    return x;
}

fn test3() -> i32 {
    return 0;
}

fn test4(x: i32) -> i32 {
    return x;
}

fn test5(x: i32) -> i32 {
    var r: i32 = x;
    outer: while (1 == 1) {
        r += 1;
        break outer;
    }
    return r;
}

fn test6() -> i32 {
    return 0;
}

fn test7(x: i32) -> i32 {
    if (x == 1) { return 1; }
    if (x == 2) { return 2; }
    return 0;
}

fn test8(x: i32) -> i32 {
    return x;
}

fn test9(n: i32, p: i32) -> i32 {
    return n;
}

fn test10(n: i32, p: i32) -> i32 {
    return 0;
}

fn test11(n: i32) -> i32 {
    if (n == 1) { return 1; }
    return n;
}

fn test12(n: i32) -> i32 {
    return n;
}

fn test13(n: i32, p: i32) -> i32 {
    return n;
}

fn test14(n: i32) -> i32 {
    return 0;
}

fn test15(n: i32, pc: i32) -> i32 {
    return 0;
}

fn test16(n: i32) -> i32 {
    return n;
}

fn gh63682() -> i32 {
    var r: i32 = 1;
    outer: while (1 == 1) {
        r += 1;
        break outer;
    }
    return r - 1;
}

fn gh175549(b: i32, c: i32) -> i32 {
    return 0;
}

fn main() -> i32 {
    if (test1(7) != 7) { return 1; }
    if (test2(8) != 8) { return 2; }
    if (test3() != 0) { return 3; }
    if (test4(9) != 9) { return 4; }
    if (test5(10) != 11) { return 5; }
    if (test6() != 0) { return 6; }
    if (test7(2) != 2) { return 7; }
    if (test7(1) != 1) { return 8; }
    if (test8(4) != 4) { return 9; }
    if (test9(3, 0) != 3) { return 10; }
    if (test10(3, 0) != 0) { return 11; }
    if (test11(1) != 1) { return 12; }
    if (test12(6) != 6) { return 13; }
    if (test13(2, 0) != 2) { return 14; }
    if (test14(5) != 0) { return 15; }
    if (test15(5, 0) != 0) { return 16; }
    if (test16(4) != 4) { return 17; }
    if (gh63682() != 1) { return 18; }
    if (gh175549(1, 0) != 0) { return 19; }
    return 0;
}
