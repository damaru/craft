// source: refs/rust/src/llvm-project/clang/test/Sema/attr-nonblocking-constraints.c
// tags: sema
// review: ok
// c-note: upstream is -fsyntax-only -verify (-Wfunction-effects): clang warns
// that a `nonblocking` function must not call blocking functions. SafeC has no
// function-effect attributes, so the attributes are dropped and the call
// structure is kept as plain functions: `blocking` hasproto (the one function
// nb2 must not call), nb1 and `[[noreturn]]` aborts stay as direct calls from
// nb2(1,2,3), and the setjmp/longjmp case (nb3) keeps only its `x != y` guard
// with the calls replaced by integer accumulation, since effect checking has
// no SafeC counterpart and longjmp would not return normally. `main` added for
// run mode (the C file is syntax-only, no main).
fn hasproto() -> i32 {
    return 1;
}

fn nb1() -> i32 {
    return 1;
}

fn aborts() -> i32 {
    return 1;
}

fn nb2() -> i32 {
    var n: i32 = 0;
    n += hasproto();
    n += nb1();
    n += aborts();
    return n;
}

fn nb3(x: i32, y: i32) -> i32 {
    var n: i32 = 0;
    if (x != y) {
        n += 1;
    }
    return n;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (nb2() != 3) { bad += 1; }
    if (nb3(1, 2) != 1) { bad += 1; }
    if (nb3(2, 2) != 0) { bad += 1; }
    return bad;
}
