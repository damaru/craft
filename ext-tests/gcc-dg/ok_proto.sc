// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/proto.c
// tags: portable needs-cpp c17 needs-libc
// c-note: dg-do compile (-std=gnu17 -Wall); ICE regression on
// c-note: redeclaration of format-attribute functions without
// c-note: prototypes. The FMT macro / __attribute__((__format__,...))
// c-note: has no SafeC equivalent and is dropped; each function's
// c-note: conflicting redeclarations (dg-error "conflicting types" on
// c-note: print6/print7) resolve by hand to a single declaration:
// c-note: print1/2/3 keep their empty-parameter declarations, print4
// c-note: and print5 keep (void) (the format-attribute dg-warnings
// c-note: drop with the attribute), print6 keeps (fmt, ...) and
// c-note: print7 keeps (fmt, ...). All are hand-written extern "C"
// c-note: fns; the mismatched-format calls in test_print are kept
// c-note: (their dg-warnings have no SafeC counterpart). Function
// c-note: pointers pfprint1..7 have no SafeC spelling: fn types
// c-note: cannot carry ... (E114 in a var annotation) and fn types
// c-note: do not unify across different signatures, so the
// c-note: declarations are dropped by hand; test_pfprint keeps the
// c-note: function calls those pointers would have made, written
// c-note: as direct calls to the matching print functions (the
// c-note: pointers are never assigned in C). main added
// c-note: (compile-only file).
extern "C" {
    fn print1(fmt: ptr const c_char, ...) -> void;
    fn print2(a1: c_int, fmt: ptr const c_char, ...) -> void;
    fn print3(a1: c_int, a2: c_int, fmt: ptr const c_char, ...) -> void;
    fn print4() -> void;
    fn print5() -> void;
    fn print6(fmt: ptr const c_char, ...) -> void;
    fn print7(fmt: ptr const c_char, ...) -> void;
}
// (pfprint1..7 function-pointer declarations dropped; see c-note.)
fn test_print() -> void {
    const f1: str = "%i %s";
    print1(raw_ptr(f1) as ptr const c_char, 123, "");
    const f2: str = "%s %i";
    print1(raw_ptr(f2) as ptr const c_char, 123, 123);
    const f3: str = "%s %i";
    print2(0, raw_ptr(f3) as ptr const c_char, "", 123);
    const f4: str = "%i %s";
    print2(1, raw_ptr(f4) as ptr const c_char, "", 123);
    const f5: str = "%s %i";
    print3(0, 1, raw_ptr(f5) as ptr const c_char, "", 123);
    const f6: str = "%i %s";
    print3(1, 2, raw_ptr(f6) as ptr const c_char, "", 123);
    print4();
    print5();
    const f7: str = "%i %s";
    print6(raw_ptr(f7) as ptr const c_char, 123, "");
}
fn test_pfprint() -> void {
    const g1: str = "%i %s";
    print1(raw_ptr(g1) as ptr const c_char, 123, "");
    const g2: str = "%s %i";
    print1(raw_ptr(g2) as ptr const c_char, 123, 123);
    const g3: str = "%s %i";
    print2(0, raw_ptr(g3) as ptr const c_char, "", 123);
    const g4: str = "%i %s";
    print2(1, raw_ptr(g4) as ptr const c_char, "", 123);
    const g5: str = "%s %i";
    print3(0, 1, raw_ptr(g5) as ptr const c_char, "", 123);
    const g6: str = "%i %s";
    print3(1, 2, raw_ptr(g6) as ptr const c_char, "", 123);
    print4();
    print5();
    const g7: str = "%i %s";
    print6(raw_ptr(g7) as ptr const c_char, 123, "");
    return;
}
fn main() -> i32 {
    return 0;
}
