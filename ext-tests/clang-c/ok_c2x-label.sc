// source: refs/rust/src/llvm-project/clang/test/Parser/c2x-label.c
// tags: parser c2x
// review: ok
// c-note: upstream is -fsyntax-only -verify (c17 mode: "label at end of
// compound statement is a C23 extension"; c2x mode: incompatible before
// C23). SafeC labels attach to a loop (labelled break), so each C cases
// label is kept in shape: label1/label2/label3/label4 become the labelled
// loops of test_label_in_func (the trailing labels at the closing brace
// become loops with an immediate break, and x still ends at 4: label1
// sets x = 1, the rest add 1); the switch case labels become match arms
// (case 3/4/5 stack into duplicate empty arms because `3 | 4 | 5` hits
// E600-slice, default is the empty fall-through).
// test_label_in_func gains an i32 return of x since C declares it void
// and SafeC checks the value; main is added (C test has none) and checks
// both functions. `while (true)` would be unlowered (true in while), so
// the loop conditions are 1 == 1.
fn test_label_in_func() -> i32 {
    var x: i32 = 0;
    label1: while (1 == 1) { x = 1; break label1; }
    label2: while (1 == 1) { x += 1; break label2; }
    label3: while (1 == 1) { x += 1; break label3; }
    label4: while (1 == 1) { x += 1; break label4; }
    return x;
}

fn test_label_in_switch(v: i32) -> i32 {
    match (v) {
        1 => { return 1; }
        2 => { return 2; }
        3 => { }
        4 => { }
        5 => { }
        default => { }
    }
    match (v) {
        6 => { return 6; }
        default => { }
    }
    return 0;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (test_label_in_func() != 4) { bad += 1; }
    if (test_label_in_switch(1) != 1) { bad += 1; }
    if (test_label_in_switch(2) != 2) { bad += 1; }
    if (test_label_in_switch(3) != 0) { bad += 1; }
    if (test_label_in_switch(4) != 0) { bad += 1; }
    if (test_label_in_switch(5) != 0) { bad += 1; }
    if (test_label_in_switch(6) != 6) { bad += 1; }
    if (test_label_in_switch(0) != 0) { bad += 1; }
    return bad;
}
