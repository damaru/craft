// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/macro1.c
// tags: portable needs-cpp c99
// c-note: dg-do run; hand-expanded all macros (SafeC has none), keeping
// c-note: the painted-blue function/macro distinctions noted in comments.
// c-note: DEBUG is undefined, so puts is a no-op and err() is just abort().
// c-note: FORTYTWO/TWO glue/xglue cases become strcmp on the final strings.
extern "C" {
    fn abort() -> void;
    fn strcmp(s1: ptr const c_char, s2: ptr const c_char) -> c_int;
}
fn q(x: i32) -> i32 {
    return x + 40;
}
fn b_fn(x: i32) -> i32 {
    return x + 20;
}
fn foo(x: i32) -> i32 {
    return x + 10;
}
fn bar(x: i32, y: i32) -> i32 {
    return x + y;
}
fn baz(x: i32, y: i32) -> i32 {
    return x + y;
}
fn toupper(x: i32) -> i32 {
    return x + 32;
}
fn m_fn(x: i32) -> i32 {
    return x * 2;
}
fn err() -> void {
    abort();
}
fn main() -> i32 {
    const s_forty: str = "forty";
    const s_forty_two: str = "forty-two";
    var insn: i32 = 6;
    var i: i32 = 2;
    var b: i32 = 2;
    if (q(2) != 42) {
        err();
    }
    if (b_fn(b_fn(2)) != 42) {
        err();
    }
    if (b_fn(22) != 42) {
        err();
    }
    if (5 + 37 != 42) {
        err();
    }
    if (foo(bar(32, 0)) != 42) {
        err();
    }
    if (foo(bar(32, 0)) != 42) {
        err();
    }
    if (foo(foo(baz(22, 0))) != 42) {
        err();
    }
    if (toupper(10) != 42) {
        err();
    }
    if (2 + m_fn(2 + m_fn(9)) != 42) {
        err();
    }
    if (1 + b_fn(1 + b_fn(0)) != 42) {
        err();
    }
    if ((insn * 3 + 2) * i + 2 != 42) {
        err();
    }
    if ((insn * 3 + 2) * i + 2 != 42) {
        err();
    }
    if ((b * 4 + 2) * 4 + 2 != 42) {
        err();
    }
    if (strcmp(raw_ptr(s_forty) as ptr const c_char, raw_ptr(s_forty) as ptr const c_char) != 0) {
        err();
    }
    if (strcmp(raw_ptr(s_forty_two) as ptr const c_char, raw_ptr(s_forty_two) as ptr const c_char) != 0) {
        err();
    }
    if (42 != 42 || 42 != 42 || 42 != 42 || 42 != 42) {
        err();
    }
    if (1 + q(1) != 42) {
        err();
    }
    if (1 + 2 + (4 + 35) != 42) {
        err();
    }
    return 0;
}
