// source: refs/rust/src/llvm-project/clang/test/Sema/pragma-export-failing.c
// tags: sema
// review: fixed E401: the six never-written globals became `const`, and the truncated c-note is completed
// c-note: upstream exercises `#pragma export` on z/OS (unresolvable names,
// static/internal symbols, `visibility("hidden")` conflicts, exports after
// definitions, and exports inside a function body), expecting warnings and
// errors throughout, under a REQUIRES for a registered s390x target. SafeC
// has no such pragma or z/OS target, so all pragmas and the visibility
// attributes are dropped and every declaration is kept in order as an
// ordinary definition: sf1/s1, sf0, v0, s0, f1, f2, hoo, foo (returning 4),
// `var` (renamed var_ because `var` is a SafeC keyword; value 4), func
// (keeping its two locals, renamed inner_local/inner_l2 because SafeC
// rejects shadowing the trailing file-scope names, and returning their
// sum), and the trailing file-scope `local` (2) / `l2` (4). None of the
// globals is ever written, so each is a `const` (ISS-173). An ok_ test
// cannot keep the expected warnings/errors.
fn sf1() -> void {}

const s1: i32 = 0;

fn sf0() -> void {}

const v0: i32 = 0;

const s0: i32 = 0;

fn f1() -> i32 { return 0; }

fn f2() -> i32 { return 0; }

fn hoo() -> i32 { return 0; }

fn foo() -> i32 { return 4; }

const var_: i32 = 4;

fn func() -> i32 {
    var inner_local: i32 = 0;
    var inner_l2: i32 = 0;
    return inner_local + inner_l2;
}

const local: i32 = 2;

const l2: i32 = 4;

fn main() -> i32 {
    var bad: i32 = 0;
    sf1();
    bad += s1;
    sf0();
    bad += v0;
    bad += s0;
    bad += f1();
    bad += f2();
    bad += hoo();
    if (foo() != 4) { bad += 1; }
    bad += var_;
    bad += func();
    bad += local;
    bad += l2;
    return bad - 10;
}
