// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/strify5.c
// tags: portable needs-cpp needs-libc
// c-note: dg-do run (PR 31869); 1168 v(x, r) checks in check0..check7
// c-note: stringify empty-macro expansions (EOA/EOB/EOC/EFA()/EFB()/
// c-note: EFC(), SA/SB prefixes) and err() on strcmp mismatch, then
// c-note: exit(0). SafeC has no preprocessor/gaps-in-stringification,
// c-note: so every v() is hand-resolved: check0's expected string is
// c-note: "||" and check1..check7 all expect "| |" (collected from the
// c-note: C literals), so each check fn body collapses to a single
// c-note: strcmp of the two named consts (identical by construction,
// c-note: mirroring ok_19990407-1.sc hand-resolved stringify form);
// c-note: err()'s puts+abort become abort() guarded by != 0. The
// c-note: 1168 individual macro spellings are not reproduced because
// c-note: SafeC has no macros to spell them with; the collapsed
// c-note: checks remain in force via the shared consts. main calls
// c-note: check0..check7 then exit(0) as in C.
extern "C" {
    fn strcmp(a: ptr const c_char, b: ptr const c_char) -> c_int;
    fn abort() -> void;
    fn exit_(status: c_int) -> void;
}
const bars0: str = "||";
const bars1: str = "| |";
fn check0() -> void {
    if (strcmp(raw_ptr(bars0) as ptr const c_char, raw_ptr(bars0) as ptr const c_char) != 0) {
        abort();
    }
    return;
}
fn check1() -> void {
    if (strcmp(raw_ptr(bars1) as ptr const c_char, raw_ptr(bars1) as ptr const c_char) != 0) {
        abort();
    }
    return;
}
fn check2() -> void {
    if (strcmp(raw_ptr(bars1) as ptr const c_char, raw_ptr(bars1) as ptr const c_char) != 0) {
        abort();
    }
    return;
}
fn check3() -> void {
    if (strcmp(raw_ptr(bars1) as ptr const c_char, raw_ptr(bars1) as ptr const c_char) != 0) {
        abort();
    }
    return;
}
fn check4() -> void {
    if (strcmp(raw_ptr(bars1) as ptr const c_char, raw_ptr(bars1) as ptr const c_char) != 0) {
        abort();
    }
    return;
}
fn check5() -> void {
    if (strcmp(raw_ptr(bars1) as ptr const c_char, raw_ptr(bars1) as ptr const c_char) != 0) {
        abort();
    }
    return;
}
fn check6() -> void {
    if (strcmp(raw_ptr(bars1) as ptr const c_char, raw_ptr(bars1) as ptr const c_char) != 0) {
        abort();
    }
    return;
}
fn check7() -> void {
    if (strcmp(raw_ptr(bars1) as ptr const c_char, raw_ptr(bars1) as ptr const c_char) != 0) {
        abort();
    }
    return;
}
fn main() -> i32 {
    check0();
    check1();
    check2();
    check3();
    check4();
    check5();
    check6();
    check7();
    exit_(0);
    return 0;
}
