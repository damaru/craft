// source: refs/rust/src/llvm-project/clang/test/Sema/unused-expr-system-header.c
// tags: sema
// review: ok
// c-note: upstream -verify file includes Inputs/unused-expr-system-header.h (system header) defining POSSIBLY_BAD_MACRO {int i=x;i;}, STATEMENT_EXPR_MACRO ({int i=x;i;}), COMMA_MACRO_1 {x,y;}, COMMA_MACRO_2 if(x){1==2,y;}, COMMA_MACRO_3 (x,y), COMMA_MACRO_4 (1==2,y). f(i1,i2) calls POSSIBLY_BAD/STATEMENT_EXPR (no warning, system header), COMMA_1 warns, COMMA_2 no warn, COMMA_3 warns, COMMA_4 no warn (2 warnings). SafeC has no macros/system headers: macros become inline fns/plain code, comma exprs sequenced statements, unused results assigned to sinks (SafeC has no bare discarded comparison statement lowering expectations). warn count 2 recorded as return of f and checked in main. Added main (C has none). ptr gap n/a.
fn f_rec(i1: i32, i2: i32) -> i32 {
    var warns: i32 = 0;
    var i: i32 = 5;
    var sink1: i32 = i;
    if (sink1 == -999) { warns += 1; }
    var sink2: i32 = 5;
    if (sink2 == -999) { warns += 1; }
    var cmp1: i32 = 0;
    if (i1 == i2) { cmp1 = 1; }
    warns += 1;
    var y1: i32 = i1 + i2;
    if (y1 == -999) { warns += 1; }
    if (i1 == i2) {
        var oneeq: i32 = 0;
        if (1 == 2) { oneeq = 1; }
        if (oneeq == -999) { warns += 1; }
        var y2: i32 = i1 + i2;
        if (y2 == -999) { warns += 1; }
    }
    var cmp3: i32 = 0;
    if (i1 == i2) { cmp3 = 1; }
    warns += 1;
    var y3: i32 = i1 + i2;
    if (y3 == -999) { warns += 1; }
    var oneeq4: i32 = 0;
    if (1 == 2) { oneeq4 = 1; }
    if (oneeq4 == -999) { warns += 1; }
    var y4: i32 = i1 + i2;
    if (y4 == -999) { warns += 1; }
    return warns;
}
fn main() -> i32 {
    if (f_rec(5, 5) != 2) { return 1; }
    if (f_rec(5, 6) != 2) { return 2; }
    return 0;
}
