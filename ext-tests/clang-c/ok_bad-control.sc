// source: refs/rust/src/llvm-project/clang/test/Parser/bad-control.c
// tags: parser
// review: ok
// c-note: upstream expects errors for break/continue outside a loop or
// switch: foo's bare break, foo2's bare continue, pr8880_9's break inside
// a GNU statement expression used as the switch controlling expression,
// and pr8880_24/25's break/continue inside a statement expression in a
// for-init. ok_ must be well formed, so each illegal control statement
// is placed inside a real loop where it is legal, keeping the shape:
// foo gets a go!=0 loop around its break (boolean true does not lower),
// foo2 a loop around its continue, pr8880_9's statement expression
// becomes an if-break inside a loop feeding a match (its switch), and
// pr8880_24/25's statement
// expressions become loops containing the break/continue. Parameter
// assignment (first = 0) is E003 in SafeC, so pr8880_9 works on a local
// copy. main is added (C test has none).
fn foo() -> i32 {
    var i: i32 = 0;
    var go: i32 = 1;
    while (go != 0) {
        i += 1;
        break;
    }
    return i;
}

fn foo2() -> i32 {
    var i: i32 = 0;
    while (i < 1) {
        i += 1;
        continue;
    }
    return i;
}

fn pr8880_9(first: i32) -> i32 {
    var f: i32 = first;
    var v: i32 = 1;
    var go: i32 = 1;
    while (go != 0) {
        if (f != 0) {
            f = 0;
            break;
        }
        v = 1;
        break;
    }
    match (v) {
        2 => { return 2; }
        default => { return 0; }
    }
}

fn pr8880_24() -> i32 {
    var i: i32 = 0;
    var go: i32 = 1;
    while (go != 0) {
        i += 1;
        break;
    }
    return i;
}

fn pr8880_25() -> i32 {
    var i: i32 = 0;
    while (i < 1) {
        i += 1;
        continue;
    }
    return i;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (foo() != 1) { bad += 1; }
    if (foo2() != 1) { bad += 1; }
    if (pr8880_9(1) != 0) { bad += 1; }
    if (pr8880_9(0) != 0) { bad += 1; }
    if (pr8880_24() != 1) { bad += 1; }
    if (pr8880_25() != 1) { bad += 1; }
    return bad;
}
