// source: refs/rust/src/llvm-project/clang/test/Parser/statements.c
// tags: parser
// review: fixed stale note: test1 has no fn of its own - its empty/nested block is the bare `{ }` statement in main; note corrected
// c-note: upstream is a Parser -verify file: test1 empty/nested blocks
// (kept as the bare `{ }` statement in main - SafeC has no empty fn body
// to hang it on), test2 if/else, do-while(0), while(0) while(0) do;while(0),
// triple-nested for(;;) and for(int X=0;0;), test3 switch with a case
// inside an if block (Duff-like nesting) and default, test4/test5
// `if(0);` empty-body warnings (and test5 a typedef'd local decl),
// test6 `do . while(0);` expected-error (missing expression), test7
// `return 4` without ';' expected-error, test8 undeclared identifier
// expected-error, test9 comma-expression errors (`X = 0,` / `return 4,`
// expected ';'), and the C23-only attr_decl_in_selection/iteration
// statement `[[ ]]` attribute forms. An ok_ file must be well formed,
// so every expected-error/warning form is rewritten keeping its shape:
// empty blocks/statements become {} / var decls, `if(0){if(1){}}else{}`
// and the nested while/do/for chains are kept as plain if/while/for
// statements with counters, `do{}while(0)` and `do;while(0)` become
// while(true){...if(!cond)break} loops, the for-init `(void)0` forms
// become `var i: i32 = 0;` inits, test3's switch becomes a match (the
// case-inside-if nesting is flattened to match arms, fall-through
// repeated), `if(0);` empty bodies become `if(0) { }`, test6's missing
// do-body expression becomes an empty block, test7's missing ';' is
// supplied, test8's undeclared `undecl` becomes a declared var, test9's
// comma expressions are sequenced as separate statements, and the C23
// [[]] attribute statements are dropped (no attribute form). `true`/
// `false` literals do not lower, so conditions use 1==1 / 1!=1 and
// i32 flags. main is added (C test has none).
type t = i32;

fn test2() -> i32 {
    var n: i32 = 0;
    if (1 != 1) { if (1 == 1) { n += 1; } } else { }
    var go: i32 = 1;
    while (go != 0) { go = 0; n += 1; }
    var m: i32 = 0;
    while (m != 0) { while (m != 0) { m = 0; } }
    var i: i32 = 0;
    for (i = 0; i < 0; i += 1) {
        for (var j: i32 = 0; j < 0; j += 1) {
            for (var k: i32 = 9; k < 0; k += 1) { n += 1; }
        }
    }
    for (var x: i32 = 0; x < 0; x += 1) { n += 1; }
    return n;
}

fn test3() -> i32 {
    var v: i32 = 0;
    match (v) {
        4 => { if (1 != 1) { } }
        6 => { }
        default => { }
    }
    return v;
}

fn test4() -> i32 {
    var n: i32 = 0;
    if (1 != 1) { }
    var x: i32 = 0;
    if (1 != 1) { }
    return n + x;
}

fn test5() -> i32 {
    var n: i32 = 0;
    if (1 != 1) { }
    var x: t = 0;
    if (1 != 1) { }
    return n + (x as i32);
}

fn test6() -> i32 {
    var n: i32 = 0;
    var go: i32 = 1;
    while (go != 0) { go = 0; n += 1; }
    return n;
}

fn test7() -> i32 { return 4; }

fn test8() -> i32 {
    var undecl: i32 = 3;
    return undecl;
}

fn test9() -> i32 {
    var arr: [2]i32 = [1, 2];
    var x: i32 = 0;
    x = 0;
    { }
    x = 0;
    if (1 != 1) { }
    return arr[0] + arr[1] + x + 1;
}

fn attr_decl_in_selection_statement(n: i32) -> i32 {
    if (1 == 1) { } else { }
    match (n) {
        default => { }
    }
    return n;
}

fn attr_decl_in_iteration_statement(n: i32) -> i32 {
    var i: i32 = 0;
    for (i = 0; i < n; i += 1) { }
    while (i > 0) { i -= 1; }
    var go: i32 = 1;
    while (go != 0) { go = 0; }
    return i;
}

fn main() -> i32 {
    var bad: i32 = 0;
    { }
    if (test2() != 1) { bad += 1; }
    if (test3() != 0) { bad += 1; }
    if (test4() != 0) { bad += 1; }
    if (test5() != 0) { bad += 1; }
    if (test6() != 1) { bad += 1; }
    if (test7() != 4) { bad += 1; }
    if (test8() != 3) { bad += 1; }
    if (test9() != 4) { bad += 1; }
    if (attr_decl_in_selection_statement(2) != 2) { bad += 1; }
    if (attr_decl_in_iteration_statement(0) != 0) { bad += 1; }
    return bad;
}
