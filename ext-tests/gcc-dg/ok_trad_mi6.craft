// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/trad/mi6.c
// tags: portable needs-cpp c99
// c-note: dg-do compile; test only checks that headers whose guards come (partly) from macros are not wrongly MI-optimized. Hand-expanded: the first inclusions of mi6a-e.h do nothing (VAR undefined); after guard is defined and NOT/NOT_DEFINED/EMPTYL/EMPTYR/DEFINED are redefined so every conditional is true (1 || negated-defined), VAR (five) is incremented once per header, five times total. abort declared as a hand-written extern; the check is kept as an if instead of a call on the failure path only.
// c-note: abort returns diverging extern; called on the five!=5 path.
extern "C" {
    fn abort() -> void;
}
fn main() -> i32 {
    var five: c_uint = 0;
    five += 1;
    five += 1;
    five += 1;
    five += 1;
    five += 1;
    if (five != 5) {
        abort();
    }
    return 0;
}
